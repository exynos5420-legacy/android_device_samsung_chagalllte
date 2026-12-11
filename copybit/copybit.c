/*
 * copybit HAL for Exynos 5420 on Gingerbread, on the FIMG2D (G2D 4.x) blitter.
 *
 * GB has no hardware composer: SurfaceFlinger composes through libagl in
 * software. With TARGET_LIBAGL_USE_GRALLOC_COPYBITS, libagl hands texture
 * draws of gralloc buffers to this module instead. The kernel's fimg2d driver
 * takes plain user virtual addresses (ADDR_USER: it pins the pages and maps
 * them through the SysMMU), so the locked CPU addresses libagl passes in
 * copybit_image_t.base can be used as they are.
 *
 * Anything we can't express returns -EINVAL; libagl then draws in software.
 */

#define LOG_TAG "copybit_g2d"

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/ioctl.h>

#include <cutils/log.h>
#include <hardware/hardware.h>
#include <hardware/copybit.h>

#include "fimg2d.h"
#include <cutils/native_handle.h>

/* GB gralloc's private_handle_t (hardware/libhardware/modules/gralloc), whose
 * header doesn't compile as C */
struct private_handle_t {
    native_handle_t nativeHandle;
    int fd;
    int magic;
    int flags;
    int size;
    int offset;
    int base;
    int pid;
};

#define G2D_DEV "/dev/fimg2d"

struct g2d_context {
    struct copybit_device_t device;
    int fd;
    uint8_t alpha;
    int transform;
    bool dither;
};

/* Android's 32-bit formats are byte orders; G2D describes the 32-bit word */
static int g2d_format(int format, enum color_format *cf, enum pixel_order *order,
                      int *bpp)
{
    switch (format) {
    case COPYBIT_FORMAT_RGBA_8888:  /* bytes R,G,B,A = word 0xAABBGGRR */
        *cf = CF_ARGB_8888; *order = AX_BGR; *bpp = 4; return 0;
    case COPYBIT_FORMAT_RGBX_8888:
        *cf = CF_XRGB_8888; *order = AX_BGR; *bpp = 4; return 0;
    case COPYBIT_FORMAT_BGRA_8888:  /* bytes B,G,R,A = word 0xAARRGGBB */
        *cf = CF_ARGB_8888; *order = AX_RGB; *bpp = 4; return 0;
    case COPYBIT_FORMAT_RGB_565:
        *cf = CF_RGB_565; *order = AX_RGB; *bpp = 2; return 0;
    default:
        return -EINVAL;
    }
}

static bool has_alpha(int format)
{
    return format == COPYBIT_FORMAT_RGBA_8888 || format == COPYBIT_FORMAT_BGRA_8888;
}

static int set_parameter(struct copybit_device_t *dev, int name, int value)
{
    struct g2d_context *ctx = (struct g2d_context *) dev;

    switch (name) {
    case COPYBIT_ROTATION_DEG:
        switch (value) {
        case 0:   ctx->transform = 0; break;
        case 90:  ctx->transform = COPYBIT_TRANSFORM_ROT_90; break;
        case 180: ctx->transform = COPYBIT_TRANSFORM_ROT_180; break;
        case 270: ctx->transform = COPYBIT_TRANSFORM_ROT_270; break;
        default:  return -EINVAL;
        }
        return 0;
    case COPYBIT_PLANE_ALPHA:
        if (value < 0) value = 0;
        if (value > 255) value = 255;
        ctx->alpha = (uint8_t) value;
        return 0;
    case COPYBIT_DITHER:
        ctx->dither = (value == COPYBIT_ENABLE);
        return 0;
    case COPYBIT_TRANSFORM:
        ctx->transform = value;
        return 0;
    case COPYBIT_BLUR:
        return 0;
    default:
        return -EINVAL;
    }
}

static int get(struct copybit_device_t *dev, int name)
{
    switch (name) {
    case COPYBIT_MINIFICATION_LIMIT:
        return 16;
    case COPYBIT_MAGNIFICATION_LIMIT:
        return 16;
    case COPYBIT_SCALING_FRAC_BITS:
        return 32;
    case COPYBIT_ROTATION_STEP_DEG:
        return 90;
    default:
        return -EINVAL;
    }
}

static int g2d_rotation(int transform, enum rotation *rot)
{
    switch (transform) {
    case 0:                          *rot = ORIGIN; return 0;
    case COPYBIT_TRANSFORM_ROT_90:   *rot = ROT_90; return 0;
    case COPYBIT_TRANSFORM_ROT_180:  *rot = ROT_180; return 0;
    case COPYBIT_TRANSFORM_ROT_270:  *rot = ROT_270; return 0;
    case COPYBIT_TRANSFORM_FLIP_H:   *rot = XFLIP; return 0;
    case COPYBIT_TRANSFORM_FLIP_V:   *rot = YFLIP; return 0;
    default:                         return -EINVAL;   /* combined flips */
    }
}

/*
 * The address comes from the gralloc handle: libagl leaves copybit_image_t.base
 * uninitialised for its temporary (scaling/alpha) buffers. private_handle_t.base
 * is the buffer's mapping in this process, offset included.
 */
static int fill_image(struct fimg2d_image *img, struct copybit_image_t const *ci)
{
    const struct private_handle_t *hnd = (const struct private_handle_t *) ci->handle;
    int bpp;

    if (g2d_format(ci->format, &img->fmt, &img->order, &bpp))
        return -EINVAL;
    if (hnd == NULL || hnd->nativeHandle.version != (int) sizeof(native_handle_t) ||
            hnd->nativeHandle.numInts != 6 || hnd->nativeHandle.numFds != 1 ||
            hnd->magic != 0x3141592 || hnd->base == 0)
        return -EINVAL;
    if ((size_t) hnd->size < (size_t) ci->w * bpp * ci->h)
        return -EINVAL;
    img->width = ci->w;
    img->height = ci->h;
    img->stride = ci->w * bpp;
    img->addr.type = ADDR_USER;
    img->addr.start = (unsigned long) hnd->base;
    img->plane2.type = ADDR_NONE;
    img->plane2.start = 0;
    img->need_cacheopr = true;
    return 0;
}

/*
 * fimg2d checks the page tables of ADDR_USER images (fimg2d_check_pgd) and
 * refuses (EFAULT) pages that aren't mapped yet in this process; it doesn't
 * fault them in. Buffers written by other processes often aren't populated in
 * SurfaceFlinger's mapping, so touch one byte per page of the used rows.
 */
static void prefault(const struct fimg2d_image *img)
{
    const volatile uint8_t *p = (const volatile uint8_t *) img->addr.start;
    int y1 = img->rect.y1 < 0 ? 0 : img->rect.y1;
    int y2 = img->rect.y2 > img->height ? img->height : img->rect.y2;
    size_t first, last;

    if (y2 <= y1)
        return;
    first = (size_t) y1 * img->stride;
    last = (size_t) y2 * img->stride;
    size_t off;
    uint8_t sum = 0;

    for (off = first & ~(size_t) 4095; off < last; off += 4096)
        sum += p[off];
    if (last > first)
        sum += p[last - 1];
    (void) sum;
}

static int stretch(struct copybit_device_t *dev,
                   struct copybit_image_t const *dst,
                   struct copybit_image_t const *src,
                   struct copybit_rect_t const *dst_rect,
                   struct copybit_rect_t const *src_rect,
                   struct copybit_region_t const *region)
{
    struct g2d_context *ctx = (struct g2d_context *) dev;
    struct fimg2d_image srcimg, dstimg;
    struct fimg2d_blit blit;
    struct copybit_rect_t clip;
    enum rotation rot;
    int sw, sh, dw, dh;

    if (ctx->fd < 0)
        return -ENODEV;
    if (g2d_rotation(ctx->transform, &rot))
        return -EINVAL;

    memset(&srcimg, 0, sizeof(srcimg));
    memset(&dstimg, 0, sizeof(dstimg));
    if (fill_image(&srcimg, src) || fill_image(&dstimg, dst))
        return -EINVAL;

    sw = src_rect->r - src_rect->l;
    sh = src_rect->b - src_rect->t;
    dw = dst_rect->r - dst_rect->l;
    dh = dst_rect->b - dst_rect->t;
    if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0)
        return -EINVAL;

    srcimg.rect.x1 = src_rect->l;
    srcimg.rect.y1 = src_rect->t;
    srcimg.rect.x2 = src_rect->r;
    srcimg.rect.y2 = src_rect->b;
    dstimg.rect.x1 = dst_rect->l;
    dstimg.rect.y1 = dst_rect->t;
    dstimg.rect.x2 = dst_rect->r;
    dstimg.rect.y2 = dst_rect->b;

    /*
     * fimg2d DMA-checks whole rects, so a layer hanging off the screen (e.g.
     * the wallpaper below the status bar) is rejected: crop the destination
     * to the image and the source by the same proportion. Only unrotated
     * blits; rotated ones go back to software.
     */
    if (dstimg.rect.x1 < 0 || dstimg.rect.y1 < 0 ||
            dstimg.rect.x2 > (int) dst->w || dstimg.rect.y2 > (int) dst->h) {
        int cx1, cy1, cx2, cy2;
        if (rot != ORIGIN)
            return -EINVAL;
        cx1 = dstimg.rect.x1 < 0 ? 0 : dstimg.rect.x1;
        cy1 = dstimg.rect.y1 < 0 ? 0 : dstimg.rect.y1;
        cx2 = dstimg.rect.x2 > (int) dst->w ? (int) dst->w : dstimg.rect.x2;
        cy2 = dstimg.rect.y2 > (int) dst->h ? (int) dst->h : dstimg.rect.y2;
        if (cx1 >= cx2 || cy1 >= cy2)
            return 0;   /* entirely off screen: nothing to draw */
        srcimg.rect.x1 = src_rect->l + (int) ((long long) (cx1 - dst_rect->l) * sw / dw);
        srcimg.rect.y1 = src_rect->t + (int) ((long long) (cy1 - dst_rect->t) * sh / dh);
        srcimg.rect.x2 = src_rect->l + (int) ((long long) (cx2 - dst_rect->l) * sw / dw);
        srcimg.rect.y2 = src_rect->t + (int) ((long long) (cy2 - dst_rect->t) * sh / dh);
        if (srcimg.rect.x1 >= srcimg.rect.x2 || srcimg.rect.y1 >= srcimg.rect.y2)
            return -EINVAL;
        dstimg.rect.x1 = cx1;
        dstimg.rect.y1 = cy1;
        dstimg.rect.x2 = cx2;
        dstimg.rect.y2 = cy2;
        sw = srcimg.rect.x2 - srcimg.rect.x1;
        sh = srcimg.rect.y2 - srcimg.rect.y1;
        dw = cx2 - cx1;
        dh = cy2 - cy1;
    }
    if (srcimg.rect.x1 < 0 || srcimg.rect.y1 < 0 ||
            srcimg.rect.x2 > (int) src->w || srcimg.rect.y2 > (int) src->h)
        return -EINVAL;

    memset(&blit, 0, sizeof(blit));
    blit.op = (has_alpha(src->format) || ctx->alpha != 0xff)
            ? BLIT_OP_SRC_OVER : BLIT_OP_SRC;
    blit.param.g_alpha = ctx->alpha;
    blit.param.premult = PREMULTIPLIED;
    blit.param.dither = ctx->dither;
    blit.param.rotate = rot;
    /* the source extent as it lands on the destination (90/270 swap axes) */
    if (rot == ROT_90 || rot == ROT_270) {
        int t = dw; dw = dh; dh = t;
    }
    if (sw != dw || sh != dh) {
        blit.param.scaling.mode = SCALING_BILINEAR;
        blit.param.scaling.src_w = sw;
        blit.param.scaling.src_h = sh;
        blit.param.scaling.dst_w = dw;
        blit.param.scaling.dst_h = dh;
    } else {
        blit.param.scaling.mode = NO_SCALING;
    }
    blit.param.repeat.mode = NO_REPEAT;
    blit.param.bluscr.mode = OPAQUE;
    blit.src = &srcimg;
    blit.dst = &dstimg;
    blit.sync = BLIT_SYNC;

    prefault(&srcimg);
    prefault(&dstimg);

    while (region->next(region, &clip)) {
        /* clip to the destination rect and image */
        int x1 = clip.l > dstimg.rect.x1 ? clip.l : dstimg.rect.x1;
        int y1 = clip.t > dstimg.rect.y1 ? clip.t : dstimg.rect.y1;
        int x2 = clip.r < dstimg.rect.x2 ? clip.r : dstimg.rect.x2;
        int y2 = clip.b < dstimg.rect.y2 ? clip.b : dstimg.rect.y2;
        if (x1 < 0) x1 = 0;
        if (y1 < 0) y1 = 0;
        if (x2 > (int) dst->w) x2 = dst->w;
        if (y2 > (int) dst->h) y2 = dst->h;
        if (x1 >= x2 || y1 >= y2)
            continue;

        blit.param.clipping.enable = true;
        blit.param.clipping.x1 = x1;
        blit.param.clipping.y1 = y1;
        blit.param.clipping.x2 = x2;
        blit.param.clipping.y2 = y2;

        if (ioctl(ctx->fd, FIMG2D_BITBLT_BLIT, &blit) < 0) {
            LOGE("blit failed: %s (src %dx%d fmt %d rect %d,%d-%d,%d, "
                 "dst %dx%d fmt %d rect %d,%d-%d,%d clip %d,%d-%d,%d)",
                 strerror(errno), src->w, src->h, src->format,
                 srcimg.rect.x1, srcimg.rect.y1, srcimg.rect.x2, srcimg.rect.y2,
                 dst->w, dst->h, dst->format,
                 dstimg.rect.x1, dstimg.rect.y1, dstimg.rect.x2, dstimg.rect.y2,
                 x1, y1, x2, y2);
            return -errno;
        }
    }
    return 0;
}

static int blit(struct copybit_device_t *dev,
                struct copybit_image_t const *dst,
                struct copybit_image_t const *src,
                struct copybit_region_t const *region)
{
    struct copybit_rect_t dr = { 0, 0, dst->w, dst->h };
    struct copybit_rect_t sr = { 0, 0, src->w, src->h };
    return stretch(dev, dst, src, &dr, &sr, region);
}

static int close_copybit(struct hw_device_t *dev)
{
    struct g2d_context *ctx = (struct g2d_context *) dev;
    if (ctx) {
        if (ctx->fd >= 0)
            close(ctx->fd);
        free(ctx);
    }
    return 0;
}

static int open_copybit(const struct hw_module_t *module, const char *name,
                        struct hw_device_t **device)
{
    struct g2d_context *ctx;

    if (strcmp(name, COPYBIT_HARDWARE_COPYBIT0))
        return -EINVAL;

    ctx = calloc(1, sizeof(*ctx));
    if (!ctx)
        return -ENOMEM;

    ctx->fd = open(G2D_DEV, O_RDWR);
    if (ctx->fd < 0) {
        LOGE("open %s: %s", G2D_DEV, strerror(errno));
        free(ctx);
        return -errno;
    }
    ctx->alpha = 0xff;

    ctx->device.common.tag = HARDWARE_DEVICE_TAG;
    ctx->device.common.version = 1;
    ctx->device.common.module = (struct hw_module_t *) module;
    ctx->device.common.close = close_copybit;
    ctx->device.set_parameter = set_parameter;
    ctx->device.get = get;
    ctx->device.blit = blit;
    ctx->device.stretch = stretch;

    *device = &ctx->device.common;
    return 0;
}

static struct hw_module_methods_t copybit_module_methods = {
    .open = open_copybit,
};

struct copybit_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .version_major = 1,
        .version_minor = 0,
        .id = COPYBIT_HARDWARE_MODULE_ID,
        .name = "Exynos 5420 FIMG2D copybit",
        .author = "chagalllte GB port",
        .methods = &copybit_module_methods,
    },
};
