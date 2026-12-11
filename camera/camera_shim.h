/*
 * Plain-C view of the KitKat (HAL1) camera module for the GB libcamera
 * wrapper. GB's camera headers and ICS's hardware/camera.h can't share a
 * translation unit (both define CAMERA_MSG_* etc.), so only camera_shim.c
 * sees the HAL.
 */
#ifndef CHAGALLLTE_CAMERA_SHIM_H
#define CHAGALLLTE_CAMERA_SHIM_H

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* layout of the HAL's camera_memory_t */
typedef struct cam_memory {
    void *data;
    size_t size;
    void *handle;
    void (*release)(struct cam_memory *mem);
} cam_memory_t;

typedef struct cam_shim cam_shim;

/* callbacks into the C++ side */
typedef struct cam_shim_callbacks {
    void (*notify)(int32_t msg, int32_t ext1, int32_t ext2, void *user);
    void (*data)(int32_t msg, const cam_memory_t *mem, unsigned int index, void *user);
    void (*data_timestamp)(int64_t ts, int32_t msg, const cam_memory_t *mem,
                           unsigned int index, void *user);
    /* HAL get_memory: heapFd != NULL asks for an ION buffer and its fd */
    cam_memory_t *(*get_memory)(int fd, size_t size, unsigned int num, int *heapFd);
    /* a preview frame was copied (NV21, compact) into preview heap slot */
    void (*preview_frame)(unsigned int slot, void *user);
    void *user;
} cam_shim_callbacks;

int cam_shim_number_of_cameras(void);
int cam_shim_camera_info(int id, int *facing, int *orientation);

cam_shim *cam_shim_open(int id, const cam_shim_callbacks *cb);
void cam_shim_close(cam_shim *s);

/* where enqueued preview frames go: count RGB565 slots of w*h*2 bytes */
void cam_shim_set_preview_heap(cam_shim *s, void *base, int w, int h, unsigned int count);
int cam_shim_start_preview(cam_shim *s);
void cam_shim_stop_preview(cam_shim *s);
int cam_shim_preview_enabled(cam_shim *s);

void cam_shim_enable_msg(cam_shim *s, int32_t msg);
void cam_shim_disable_msg(cam_shim *s, int32_t msg);
int cam_shim_msg_enabled(cam_shim *s, int32_t msg);

int cam_shim_start_recording(cam_shim *s);
void cam_shim_stop_recording(cam_shim *s);
int cam_shim_recording_enabled(cam_shim *s);
void cam_shim_release_recording_frame(cam_shim *s, const void *opaque);

int cam_shim_auto_focus(cam_shim *s);
int cam_shim_cancel_auto_focus(cam_shim *s);
int cam_shim_take_picture(cam_shim *s);
int cam_shim_cancel_picture(cam_shim *s);
int cam_shim_set_parameters(cam_shim *s, const char *params);
char *cam_shim_get_parameters(cam_shim *s);   /* free() it */
int cam_shim_send_command(cam_shim *s, int32_t cmd, int32_t a1, int32_t a2);
int cam_shim_dump(cam_shim *s, int fd);

#ifdef __cplusplus
}
#endif

#endif
