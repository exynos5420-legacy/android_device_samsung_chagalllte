/*
 * The KitKat HAL1 camera module (camera.universal5420 blob) for the GB
 * libcamera wrapper; see camera_shim.h.
 *
 * Preview: the HAL draws into a preview_stream_ops window. The buffers are
 * ION allocations in the Exynos gralloc handle layout (fd per plane, plane
 * addresses in the handle) because the HAL queues them to V4L2 as dmabuf and
 * locks them through gralloc (GB's gralloc hands the stored addresses out,
 * BOARD_GRALLOC_EXYNOS_CAMERA_HANDLES). Every enqueued frame is copied as
 * compact NV21 into the GB preview heap, which CameraService shows.
 */

#define LOG_TAG "CameraShim"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include <cutils/log.h>
#include <cutils/native_handle.h>
#include <hardware/hardware.h>
#include <hardware/camera.h>

#include "ion.h"            /* libion_exynos */
#include "camera_shim.h"

#define MAX_BUFS            16
#define EXYNOS_HANDLE_MAGIC 0x3141592
#define PRIV_FLAGS_USES_ION 0x20
#define ALIGN(x, a)         (((x) + (a) - 1) & ~((a) - 1))

enum { BUF_UNUSED, BUF_FREE, BUF_DEQUEUED };

struct cam_buf {
    native_handle_t *nh;        /* Exynos-layout handle: 3 fds, 15 ints */
    buffer_handle_t handle;     /* what dequeue_buffer hands out */
    int fd[2];
    void *base[2];
    size_t size[2];
    int state;
};

struct cam_shim {
    struct preview_stream_ops ops;  /* first: window -> cam_shim */
    camera_module_t *module;
    camera_device_t *dev;
    cam_shim_callbacks cb;

    pthread_mutex_t lock;
    int ion_client;
    struct cam_buf bufs[MAX_BUFS];
    int buf_count;
    int width, height, format;
    int stride, vstride, cvstride;

    /* GB preview heap */
    uint8_t *heap;
    int heap_w, heap_h;
    unsigned int heap_count, heap_next;

    /* cached copy of the current (uncached) preview buffer */
    uint8_t *scratch;
    size_t scratch_size;
};

static camera_module_t *get_module(void)
{
    static camera_module_t *module;
    if (!module && hw_get_module(CAMERA_HARDWARE_MODULE_ID,
                                 (const hw_module_t **) &module) < 0) {
        LOGE("no camera module");
        module = NULL;
    }
    return module;
}

int cam_shim_number_of_cameras(void)
{
    camera_module_t *m = get_module();
    return m ? m->get_number_of_cameras() : 0;
}

int cam_shim_camera_info(int id, int *facing, int *orientation)
{
    camera_module_t *m = get_module();
    /* KitKat's camera_info is larger than ICS's (device_version,
     * static_camera_characteristics): give the blob room for it */
    union {
        struct camera_info info;
        uint32_t pad[32];
    } u;
    memset(&u, 0, sizeof(u));
    if (!m || m->get_camera_info(id, &u.info) != 0)
        return -1;
    *facing = u.info.facing;
    *orientation = u.info.orientation;
    return 0;
}

/* ---- HAL callbacks ---- */

static void notify_cb(int32_t msg, int32_t ext1, int32_t ext2, void *user)
{
    cam_shim *s = user;
    if (s->cb.notify)
        s->cb.notify(msg, ext1, ext2, s->cb.user);
}

static void data_cb(int32_t msg, const camera_memory_t *mem, unsigned int index,
                    camera_frame_metadata_t *metadata, void *user)
{
    cam_shim *s = user;
    (void) metadata;
    if (s->cb.data)
        s->cb.data(msg, (const cam_memory_t *) mem, index, s->cb.user);
}

static void data_ts_cb(int64_t ts, int32_t msg, const camera_memory_t *mem,
                       unsigned int index, void *user)
{
    cam_shim *s = user;
    if (s->cb.data_timestamp)
        s->cb.data_timestamp(ts, msg, (const cam_memory_t *) mem, index, s->cb.user);
}

/* the Samsung HAL passes an int* (heap fd out) as get_memory's "user" */
static cam_shim_callbacks *g_cb;

static camera_memory_t *get_memory_cb(int fd, size_t size, unsigned int num, void *user)
{
    if (!g_cb || !g_cb->get_memory)
        return NULL;
    return (camera_memory_t *) g_cb->get_memory(fd, size, num, (int *) user);
}

/* ---- preview buffers ---- */

static void free_buf(cam_shim *s, struct cam_buf *b)
{
    int p;
    for (p = 0; p < 2; p++) {
        if (b->base[p] && b->base[p] != MAP_FAILED)
            munmap(b->base[p], b->size[p]);
        if (b->fd[p] >= 0)
            close(b->fd[p]);
        b->base[p] = NULL;
        b->fd[p] = -1;
    }
    if (b->nh)
        native_handle_delete(b->nh);
    b->nh = NULL;
    b->handle = NULL;
    b->state = BUF_UNUSED;
    (void) s;
}

static void free_bufs(cam_shim *s)
{
    int i;
    for (i = 0; i < MAX_BUFS; i++)
        if (s->bufs[i].state != BUF_UNUSED)
            free_buf(s, &s->bufs[i]);
}

static int alloc_plane(cam_shim *s, size_t size, int *fd, void **base)
{
    *fd = ion_alloc(s->ion_client, size, 0, ION_HEAP_SYSTEM_MASK, 0);
    if (*fd < 0) {
        LOGE("ion_alloc(%u) failed", size);
        return -1;
    }
    *base = ion_map(*fd, size, 0);
    if (*base == MAP_FAILED || *base == NULL) {
        LOGE("ion_map(%u) failed", size);
        close(*fd);
        *fd = -1;
        return -1;
    }
    return 0;
}

/* exynos5 gralloc's 2-plane YCrCb_420_SP layout (NV21M) */
static int alloc_buf(cam_shim *s, struct cam_buf *b)
{
    size_t luma = (size_t) s->stride * s->vstride;
    size_t chroma = (size_t) s->stride * s->cvstride;
    int *d;

    b->fd[0] = b->fd[1] = -1;
    b->base[0] = b->base[1] = NULL;
    b->size[0] = luma;
    b->size[1] = chroma;
    if (alloc_plane(s, luma, &b->fd[0], &b->base[0]) ||
        alloc_plane(s, chroma, &b->fd[1], &b->base[1])) {
        free_buf(s, b);
        return -1;
    }

    b->nh = native_handle_create(3, 15);
    if (!b->nh) {
        free_buf(s, b);
        return -1;
    }
    d = b->nh->data;
    d[0] = b->fd[0];
    d[1] = b->fd[1];
    d[2] = -1;
    d[3] = EXYNOS_HANDLE_MAGIC;
    d[4] = PRIV_FLAGS_USES_ION;
    d[5] = (int) luma;
    d[6] = 0;                       /* offset */
    d[7] = s->format;
    d[8] = s->width;
    d[9] = s->height;
    d[10] = s->stride;
    d[11] = s->vstride;
    d[12] = (int) b->base[0];
    d[13] = (int) b->base[1];
    d[14] = 0;                      /* base2 */
    d[15] = d[16] = d[17] = 0;      /* ion handles */
    b->handle = b->nh;
    b->state = BUF_FREE;
    return 0;
}

static cam_shim *window_shim(struct preview_stream_ops *w)
{
    return (cam_shim *) w;
}

static int w_set_buffer_count(struct preview_stream_ops *w, int count)
{
    cam_shim *s = window_shim(w);
    pthread_mutex_lock(&s->lock);
    free_bufs(s);
    s->buf_count = count > MAX_BUFS ? MAX_BUFS : count;
    pthread_mutex_unlock(&s->lock);
    LOGD("preview buffer count %d", count);
    return 0;
}

static int w_set_buffers_geometry(struct preview_stream_ops *w, int width,
                                  int height, int format)
{
    cam_shim *s = window_shim(w);
    pthread_mutex_lock(&s->lock);
    if (width != s->width || height != s->height || format != s->format)
        free_bufs(s);
    s->width = width;
    s->height = height;
    s->format = format;
    s->stride = ALIGN(width, 16);
    s->vstride = ALIGN(height, 32);
    s->cvstride = ALIGN(height / 2, 32);
    pthread_mutex_unlock(&s->lock);
    LOGD("preview geometry %dx%d format 0x%x", width, height, format);
    return 0;
}

static int w_dequeue_buffer(struct preview_stream_ops *w, buffer_handle_t **buffer,
                            int *stride)
{
    cam_shim *s = window_shim(w);
    int i, ret = -ENOMEM;

    pthread_mutex_lock(&s->lock);
    for (i = 0; i < s->buf_count; i++) {
        struct cam_buf *b = &s->bufs[i];
        if (b->state == BUF_UNUSED && alloc_buf(s, b) != 0)
            continue;
        if (b->state == BUF_FREE) {
            b->state = BUF_DEQUEUED;
            *buffer = &b->handle;
            *stride = s->stride;
            ret = 0;
            break;
        }
    }
    pthread_mutex_unlock(&s->lock);
    if (ret)
        LOGW("dequeue_buffer: no free buffer");
    return ret;
}

static struct cam_buf *find_buf(cam_shim *s, buffer_handle_t *buffer)
{
    int i;
    for (i = 0; i < MAX_BUFS; i++)
        if (&s->bufs[i].handle == buffer)
            return &s->bufs[i];
    return NULL;
}

/*
 * Table-driven BT.601 conversion: luma scale, the chroma terms (once per
 * 2x2 block) and the clamp + 5/6/5 packing come from tables, as the
 * per-pixel multiplies and clamps cost ~40 ms a 1440x1080 frame.
 */
#define CLIP_OFF 512   /* table index offset for negative values */
static int32_t y_tab[256];
static int32_t rv_tab[256], gu_tab[256], gv_tab[256], bu_tab[256];
static uint16_t r_tab[1024 + 256], g_tab[1024 + 256], b_tab[1024 + 256];
static pthread_once_t tab_once = PTHREAD_ONCE_INIT;

static void init_tables(void)
{
    int i;
    for (i = 0; i < 256; i++) {
        y_tab[i] = (i - 16) * 1192;
        rv_tab[i] = 1634 * (i - 128);
        gv_tab[i] = -833 * (i - 128);
        gu_tab[i] = -400 * (i - 128);
        bu_tab[i] = 2066 * (i - 128);
    }
    for (i = 0; i < 1024 + 256; i++) {
        int v = i - CLIP_OFF;
        if (v < 0) v = 0; else if (v > 255) v = 255;
        r_tab[i] = (uint16_t) ((v >> 3) << 11);
        g_tab[i] = (uint16_t) ((v >> 2) << 5);
        b_tab[i] = (uint16_t) (v >> 3);
    }
}

#define PIX(yv) (r_tab[(((yv) + rv) >> 10) + CLIP_OFF] | \
                 g_tab[(((yv) + guv) >> 10) + CLIP_OFF] | \
                 b_tab[(((yv) + bu) >> 10) + CLIP_OFF])

/* NV21M (two planes, padded rows) -> RGB565 heap slot (GB's CameraService
 * registers the heap as RGB565: BOARD_CAMERA_PREVIEW_RGB565) */
static void copy_frame(cam_shim *s, struct cam_buf *b)
{
    int w = s->heap_w, h = s->heap_h, row, col;
    unsigned int slot;
    uint16_t *dst;

    if (!s->heap || w > s->width || h > s->height)
        return;
    pthread_once(&tab_once, init_tables);
    slot = s->heap_next;
    s->heap_next = (slot + 1) % s->heap_count;
    dst = (uint16_t *) (s->heap + (size_t) slot * w * h * 2);

    /*
     * The preview buffers are uncached ION memory: byte reads from them cost
     * a bus access each (~370 ms a 1440x1080 frame). Copy the planes into a
     * cached scratch buffer with burst reads first, then convert from there.
     */
    {
        size_t luma = (size_t) s->stride * h;
        size_t chroma = (size_t) s->stride * (h / 2);
        if (s->scratch_size < luma + chroma) {
            free(s->scratch);
            s->scratch = malloc(luma + chroma);
            s->scratch_size = s->scratch ? luma + chroma : 0;
            if (!s->scratch)
                return;
        }
        memcpy(s->scratch, b->base[0], luma);
        memcpy(s->scratch + luma, b->base[1], chroma);
    }

    for (row = 0; row < h; row += 2) {
        const uint8_t *y0 = s->scratch + row * s->stride;
        const uint8_t *y1 = y0 + s->stride;
        const uint8_t *vu = s->scratch + (size_t) s->stride * h + (row / 2) * s->stride;
        uint16_t *d0 = dst + row * w;
        uint16_t *d1 = d0 + w;
        for (col = 0; col < w; col += 2) {
            const int v = vu[col], u = vu[col + 1];   /* NV21: V first */
            const int32_t rv = rv_tab[v];
            const int32_t guv = gu_tab[u] + gv_tab[v];
            const int32_t bu = bu_tab[u];
            d0[col] = PIX(y_tab[y0[col]]);
            d0[col + 1] = PIX(y_tab[y0[col + 1]]);
            d1[col] = PIX(y_tab[y1[col]]);
            d1[col + 1] = PIX(y_tab[y1[col + 1]]);
        }
    }
    if (s->cb.preview_frame)
        s->cb.preview_frame(slot, s->cb.user);
}

static int w_enqueue_buffer(struct preview_stream_ops *w, buffer_handle_t *buffer)
{
    cam_shim *s = window_shim(w);
    struct cam_buf *b;

    pthread_mutex_lock(&s->lock);
    b = find_buf(s, buffer);
    if (b && b->state == BUF_DEQUEUED) {
        copy_frame(s, b);
        b->state = BUF_FREE;
    }
    pthread_mutex_unlock(&s->lock);
    return b ? 0 : -EINVAL;
}

static int w_cancel_buffer(struct preview_stream_ops *w, buffer_handle_t *buffer)
{
    cam_shim *s = window_shim(w);
    struct cam_buf *b;

    pthread_mutex_lock(&s->lock);
    b = find_buf(s, buffer);
    if (b && b->state == BUF_DEQUEUED)
        b->state = BUF_FREE;
    pthread_mutex_unlock(&s->lock);
    return b ? 0 : -EINVAL;
}

static int w_set_crop(struct preview_stream_ops *w, int l, int t, int r, int b)
{
    return 0;
}

static int w_set_usage(struct preview_stream_ops *w, int usage)
{
    return 0;
}

static int w_set_swap_interval(struct preview_stream_ops *w, int interval)
{
    return 0;
}

static int w_get_min_undequeued_buffer_count(const struct preview_stream_ops *w,
                                             int *count)
{
    *count = 2;
    return 0;
}

static int w_lock_buffer(struct preview_stream_ops *w, buffer_handle_t *buffer)
{
    return 0;
}

static int w_set_timestamp(struct preview_stream_ops *w, int64_t timestamp)
{
    return 0;
}

/* ---- device ---- */

cam_shim *cam_shim_open(int id, const cam_shim_callbacks *cb)
{
    camera_module_t *m = get_module();
    cam_shim *s;
    char name[8];

    if (!m)
        return NULL;
    s = calloc(1, sizeof(*s));
    if (!s)
        return NULL;
    s->cb = *cb;
    g_cb = &s->cb;
    pthread_mutex_init(&s->lock, NULL);
    s->ion_client = ion_client_create();
    if (s->ion_client < 0) {
        LOGE("ion_client_create failed");
        free(s);
        return NULL;
    }

    snprintf(name, sizeof(name), "%d", id);
    if (m->common.methods->open(&m->common, name, (hw_device_t **) &s->dev) != 0) {
        LOGE("camera %d: open failed", id);
        ion_client_destroy(s->ion_client);
        free(s);
        return NULL;
    }
    s->module = m;

    s->ops.dequeue_buffer = w_dequeue_buffer;
    s->ops.enqueue_buffer = w_enqueue_buffer;
    s->ops.cancel_buffer = w_cancel_buffer;
    s->ops.set_buffer_count = w_set_buffer_count;
    s->ops.set_buffers_geometry = w_set_buffers_geometry;
    s->ops.set_crop = w_set_crop;
    s->ops.set_usage = w_set_usage;
    s->ops.set_swap_interval = w_set_swap_interval;
    s->ops.get_min_undequeued_buffer_count = w_get_min_undequeued_buffer_count;
    s->ops.lock_buffer = w_lock_buffer;
    s->ops.set_timestamp = w_set_timestamp;

    s->dev->ops->set_callbacks(s->dev, notify_cb, data_cb, data_ts_cb,
                               get_memory_cb, s);
    return s;
}

void cam_shim_close(cam_shim *s)
{
    if (!s)
        return;
    if (s->dev) {
        s->dev->ops->stop_preview(s->dev);
        s->dev->ops->release(s->dev);
        s->dev->common.close(&s->dev->common);
    }
    pthread_mutex_lock(&s->lock);
    free_bufs(s);
    pthread_mutex_unlock(&s->lock);
    ion_client_destroy(s->ion_client);
    free(s->scratch);
    if (g_cb == &s->cb)
        g_cb = NULL;
    free(s);
}

void cam_shim_set_preview_heap(cam_shim *s, void *base, int w, int h, unsigned int count)
{
    pthread_mutex_lock(&s->lock);
    s->heap = base;
    s->heap_w = w;
    s->heap_h = h;
    s->heap_count = count ? count : 1;
    s->heap_next = 0;
    pthread_mutex_unlock(&s->lock);
}

int cam_shim_start_preview(cam_shim *s)
{
    int err = s->dev->ops->set_preview_window(s->dev, &s->ops);
    if (err) {
        LOGE("set_preview_window failed: %d", err);
        return err;
    }
    return s->dev->ops->start_preview(s->dev);
}

void cam_shim_stop_preview(cam_shim *s)
{
    s->dev->ops->stop_preview(s->dev);
}

int cam_shim_preview_enabled(cam_shim *s)
{
    return s->dev->ops->preview_enabled(s->dev);
}

void cam_shim_enable_msg(cam_shim *s, int32_t msg)
{
    s->dev->ops->enable_msg_type(s->dev, msg);
}

void cam_shim_disable_msg(cam_shim *s, int32_t msg)
{
    s->dev->ops->disable_msg_type(s->dev, msg);
}

int cam_shim_msg_enabled(cam_shim *s, int32_t msg)
{
    return s->dev->ops->msg_type_enabled(s->dev, msg);
}

int cam_shim_start_recording(cam_shim *s)
{
    return s->dev->ops->start_recording(s->dev);
}

void cam_shim_stop_recording(cam_shim *s)
{
    s->dev->ops->stop_recording(s->dev);
}

int cam_shim_recording_enabled(cam_shim *s)
{
    return s->dev->ops->recording_enabled(s->dev);
}

void cam_shim_release_recording_frame(cam_shim *s, const void *opaque)
{
    s->dev->ops->release_recording_frame(s->dev, opaque);
}

int cam_shim_auto_focus(cam_shim *s)
{
    return s->dev->ops->auto_focus(s->dev);
}

int cam_shim_cancel_auto_focus(cam_shim *s)
{
    return s->dev->ops->cancel_auto_focus(s->dev);
}

int cam_shim_take_picture(cam_shim *s)
{
    return s->dev->ops->take_picture(s->dev);
}

int cam_shim_cancel_picture(cam_shim *s)
{
    return s->dev->ops->cancel_picture(s->dev);
}

int cam_shim_set_parameters(cam_shim *s, const char *params)
{
    return s->dev->ops->set_parameters(s->dev, params);
}

char *cam_shim_get_parameters(cam_shim *s)
{
    char *p = s->dev->ops->get_parameters(s->dev);
    char *copy = p ? strdup(p) : NULL;
    if (p) {
        if (s->dev->ops->put_parameters)
            s->dev->ops->put_parameters(s->dev, p);
        else
            free(p);
    }
    return copy;
}

int cam_shim_send_command(cam_shim *s, int32_t cmd, int32_t a1, int32_t a2)
{
    return s->dev->ops->send_command(s->dev, cmd, a1, a2);
}

int cam_shim_dump(cam_shim *s, int fd)
{
    return s->dev->ops->dump(s->dev, fd);
}
