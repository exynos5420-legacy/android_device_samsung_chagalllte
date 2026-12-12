/*
 * libcamera for Gingerbread on top of the KitKat HAL1 camera module
 * (chagalllte, Exynos 5420): GB's CameraService takes a C++
 * CameraHardwareInterface; camera_shim.c drives the HAL.
 *
 * - preview frames reach GB through an NV21 preview heap (GB's CameraService
 *   registers it with the surface and posts CAMERA_MSG_PREVIEW_FRAME
 *   buffers); the shim fills it from the HAL's preview window
 * - HAL memory (pictures, recording) comes from get_memory: ION-backed with
 *   the fd handed back through the HAL's int* (Samsung HAL convention), so
 *   it can be queued to V4L2 as dmabuf; wrapped as IMemory for GB
 */

#define LOG_TAG "CameraHardwareHAL"

#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#include <utils/Log.h>
#include <utils/threads.h>
#include <utils/Vector.h>
#include <binder/MemoryBase.h>
#include <binder/MemoryHeapBase.h>
#include <camera/Camera.h>
#include <camera/CameraHardwareInterface.h>
#include <camera/CameraParameters.h>

#include "ion.h"            /* libion_exynos */
#include "camera_shim.h"

namespace android {

/* ---- HAL memory (get_memory) ---- */

struct CamMemory {
    cam_memory_t mem;               /* first: what the HAL sees */
    sp<MemoryHeapBase> heap;
    Vector< sp<MemoryBase> > buffers;
    size_t bufSize;
};

static void cam_memory_release(cam_memory_t *mem)
{
    CamMemory *m = (CamMemory *) mem->handle;
    delete m;
}

static int ionAllocFd(size_t size)
{
    int client = ion_client_create();
    if (client < 0)
        return -1;
    int fd = ion_alloc(client, size, 0, ION_HEAP_SYSTEM_MASK, 0);
    ion_client_destroy(client);
    return fd;
}

static cam_memory_t *get_memory(int fd, size_t size, unsigned int num, int *heapFd)
{
    CamMemory *m = new CamMemory;
    size_t total = size * num;

    if (fd >= 0) {
        m->heap = new MemoryHeapBase(fd, total);
    } else if (heapFd != NULL) {
        int ionFd = ionAllocFd((total + 4095) & ~4095);
        if (ionFd < 0) {
            LOGE("get_memory: ION allocation of %u bytes failed", total);
            delete m;
            return NULL;
        }
        m->heap = new MemoryHeapBase(ionFd, total);
        close(ionFd);           /* the heap keeps its own dup */
    } else {
        m->heap = new MemoryHeapBase(total);
    }
    if (m->heap->getHeapID() < 0 || m->heap->base() == MAP_FAILED) {
        LOGE("get_memory: mapping %u bytes failed", total);
        delete m;
        return NULL;
    }
    if (heapFd != NULL)
        *heapFd = m->heap->getHeapID();

    m->bufSize = size;
    for (unsigned int i = 0; i < num; i++)
        m->buffers.add(new MemoryBase(m->heap, i * size, size));
    m->mem.data = m->heap->base();
    m->mem.size = total;
    m->mem.handle = m;
    m->mem.release = cam_memory_release;
    return &m->mem;
}

static sp<IMemory> memoryFor(const cam_memory_t *mem, unsigned int index)
{
    if (!mem || !mem->handle)
        return NULL;
    CamMemory *m = (CamMemory *) mem->handle;
    if (index >= m->buffers.size())
        return NULL;
    return m->buffers[index];
}

/* ---- the interface ---- */

class CameraHardwareHAL : public CameraHardwareInterface {
public:
    static const unsigned int kPreviewSlots = 4;

    CameraHardwareHAL(int id)
        : mShim(NULL), mNotifyCb(NULL), mDataCb(NULL), mDataCbTs(NULL),
          mUser(NULL), mPreviewFrameMsg(false), mPictureTaken(false),
          mPreviewW(0), mPreviewH(0)
    {
        cam_shim_callbacks cb;
        cb.notify = notify;
        cb.data = data;
        cb.data_timestamp = dataTimestamp;
        cb.get_memory = get_memory;
        cb.preview_frame = previewFrame;
        cb.user = this;
        mShim = cam_shim_open(id, &cb);
    }

    virtual ~CameraHardwareHAL() { release(); }

    bool ok() const { return mShim != NULL; }

    virtual sp<IMemoryHeap> getPreviewHeap() const { return mPreviewHeap; }
    virtual sp<IMemoryHeap> getRawHeap() const { return NULL; }

    virtual void setCallbacks(notify_callback notify_cb, data_callback data_cb,
                              data_callback_timestamp data_cb_timestamp, void *user)
    {
        Mutex::Autolock _l(mLock);
        mNotifyCb = notify_cb;
        mDataCb = data_cb;
        mDataCbTs = data_cb_timestamp;
        mUser = user;
    }

    /* GB enables PREVIEW_FRAME to get display frames: we deliver those from
     * the preview window, the HAL's own preview callbacks stay off */
    virtual void enableMsgType(int32_t msgType) {
        if (msgType & CAMERA_MSG_PREVIEW_FRAME)
            mPreviewFrameMsg = true;
        msgType &= ~CAMERA_MSG_PREVIEW_FRAME;
        if (msgType)
            cam_shim_enable_msg(mShim, msgType);
    }
    virtual void disableMsgType(int32_t msgType) {
        if (msgType & CAMERA_MSG_PREVIEW_FRAME)
            mPreviewFrameMsg = false;
        msgType &= ~CAMERA_MSG_PREVIEW_FRAME;
        if (msgType)
            cam_shim_disable_msg(mShim, msgType);
    }
    virtual bool msgTypeEnabled(int32_t msgType) {
        if (msgType == CAMERA_MSG_PREVIEW_FRAME)
            return mPreviewFrameMsg;
        return cam_shim_msg_enabled(mShim, msgType);
    }

    virtual status_t startPreview() {
        if (mPictureTaken) {
            /* HAL1 (GB) semantics: takePicture() ended the preview. The
             * KitKat HAL may still run its own, so restart it cleanly. */
            mPictureTaken = false;
            if (cam_shim_preview_enabled(mShim))
                cam_shim_stop_preview(mShim);
        }
        CameraParameters params = getParameters();
        int w, h;
        params.getPreviewSize(&w, &h);
        if (w <= 0 || h <= 0)
            return BAD_VALUE;
        if (w != mPreviewW || h != mPreviewH || mPreviewHeap == 0) {
            size_t frame = w * h * 2;     /* RGB565 */
            mPreviewHeap = new MemoryHeapBase(frame * kPreviewSlots);
            mPreviewBuffers.clear();
            for (unsigned int i = 0; i < kPreviewSlots; i++)
                mPreviewBuffers.add(new MemoryBase(mPreviewHeap, i * frame, frame));
            mPreviewW = w;
            mPreviewH = h;
        }
        cam_shim_set_preview_heap(mShim, mPreviewHeap->base(), w, h, kPreviewSlots);
        return cam_shim_start_preview(mShim) == 0 ? NO_ERROR : UNKNOWN_ERROR;
    }

    virtual bool useOverlay() { return false; }
    virtual status_t setOverlay(const sp<Overlay> &overlay) { return BAD_VALUE; }

    virtual void stopPreview() {
        mPictureTaken = false;
        cam_shim_stop_preview(mShim);
    }
    /* After takePicture() GB expects the preview to be off: CameraService
     * refuses setDisplayOrientation() while it runs, and the camera app
     * restarts the preview without stopping it first. */
    virtual bool previewEnabled() {
        return !mPictureTaken && cam_shim_preview_enabled(mShim);
    }

    virtual status_t startRecording() {
        return cam_shim_start_recording(mShim) == 0 ? NO_ERROR : UNKNOWN_ERROR;
    }
    virtual void stopRecording() { cam_shim_stop_recording(mShim); }
    virtual bool recordingEnabled() { return cam_shim_recording_enabled(mShim); }
    virtual void releaseRecordingFrame(const sp<IMemory>& mem) {
        if (mem != 0)
            cam_shim_release_recording_frame(mShim, mem->pointer());
    }

#ifdef CAF_CAMERA_GB_REL
    virtual void encodeData() { }
#endif
#if defined(QCOM_HARDWARE) || defined(CAF_CAMERA_GB_REL)
    virtual status_t getBufferInfo(sp<IMemory>& Frame, size_t *alignedSize) {
        return INVALID_OPERATION;
    }
#endif

    virtual status_t autoFocus() {
        return cam_shim_auto_focus(mShim) == 0 ? NO_ERROR : UNKNOWN_ERROR;
    }
    virtual status_t cancelAutoFocus() {
        return cam_shim_cancel_auto_focus(mShim) == 0 ? NO_ERROR : UNKNOWN_ERROR;
    }
    virtual status_t takePicture() {
        if (cam_shim_take_picture(mShim) != 0)
            return UNKNOWN_ERROR;
        mPictureTaken = true;
        return NO_ERROR;
    }
    virtual status_t cancelPicture() {
        return cam_shim_cancel_picture(mShim) == 0 ? NO_ERROR : UNKNOWN_ERROR;
    }

    virtual status_t setParameters(const CameraParameters& params) {
        String8 flat = params.flatten();
        return cam_shim_set_parameters(mShim, flat.string()) == 0 ? NO_ERROR : BAD_VALUE;
    }
    virtual CameraParameters getParameters() const {
        CameraParameters params;
        char *p = cam_shim_get_parameters(mShim);
        if (p) {
            params.unflatten(String8(p));
            free(p);
        }
        return params;
    }

    virtual status_t sendCommand(int32_t cmd, int32_t arg1, int32_t arg2) {
        return cam_shim_send_command(mShim, cmd, arg1, arg2) == 0 ? NO_ERROR : BAD_VALUE;
    }

    virtual void release() {
        if (mShim) {
            cam_shim_close(mShim);
            mShim = NULL;
        }
        mPreviewBuffers.clear();
        mPreviewHeap.clear();
    }

    virtual status_t dump(int fd, const Vector<String16>& args) const {
        return cam_shim_dump(mShim, fd);
    }

private:
    static void notify(int32_t msg, int32_t ext1, int32_t ext2, void *user) {
        CameraHardwareHAL *self = (CameraHardwareHAL *) user;
        if (self->mNotifyCb)
            self->mNotifyCb(msg, ext1, ext2, self->mUser);
    }

    static void data(int32_t msg, const cam_memory_t *mem, unsigned int index, void *user) {
        CameraHardwareHAL *self = (CameraHardwareHAL *) user;
        if (msg & CAMERA_MSG_PREVIEW_FRAME)
            return;     /* display frames come from the preview window */
        sp<IMemory> m = memoryFor(mem, index);
        if (self->mDataCb && m != 0)
            self->mDataCb(msg, m, self->mUser);
    }

    static void dataTimestamp(int64_t ts, int32_t msg, const cam_memory_t *mem,
                              unsigned int index, void *user) {
        CameraHardwareHAL *self = (CameraHardwareHAL *) user;
        sp<IMemory> m = memoryFor(mem, index);
        if (self->mDataCbTs && m != 0)
            self->mDataCbTs(ts, msg, m, self->mUser);
    }

    static void previewFrame(unsigned int slot, void *user) {
        CameraHardwareHAL *self = (CameraHardwareHAL *) user;
        if (self->mPreviewFrameMsg && self->mDataCb && slot < self->mPreviewBuffers.size())
            self->mDataCb(CAMERA_MSG_PREVIEW_FRAME, self->mPreviewBuffers[slot], self->mUser);
    }

    Mutex mLock;
    cam_shim *mShim;
    notify_callback mNotifyCb;
    data_callback mDataCb;
    data_callback_timestamp mDataCbTs;
    void *mUser;
    volatile bool mPreviewFrameMsg;
    bool mPictureTaken;     /* preview counts as stopped until restarted */
    int mPreviewW, mPreviewH;
    sp<MemoryHeapBase> mPreviewHeap;
    Vector< sp<MemoryBase> > mPreviewBuffers;
};

extern "C" int HAL_getNumberOfCameras()
{
    return cam_shim_number_of_cameras();
}

extern "C" void HAL_getCameraInfo(int cameraId, struct CameraInfo *cameraInfo)
{
    int facing = 0, orientation = 0;
    if (cam_shim_camera_info(cameraId, &facing, &orientation) == 0) {
        cameraInfo->facing = facing;
        cameraInfo->orientation = orientation;
    }
}

extern "C" sp<CameraHardwareInterface> HAL_openCameraHardware(int cameraId)
{
    CameraHardwareHAL *hal = new CameraHardwareHAL(cameraId);
    if (!hal->ok()) {
        delete hal;
        return NULL;
    }
    return hal;
}

}; // namespace android
