/*
 * Plain-C view of the ICS audio HAL for the GB libaudio wrapper: GB's media
 * headers and ICS's hardware/audio.h can't share a translation unit (both
 * define the effect types and AUDIO_MODE_*), so only hal_shim.c sees the HAL.
 */
#ifndef CHAGALLLTE_HAL_SHIM_H
#define CHAGALLLTE_HAL_SHIM_H

#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct shim_dev shim_dev;   /* audio_hw_device */
typedef struct shim_out shim_out;   /* audio_stream_out */
typedef struct shim_in shim_in;     /* audio_stream_in */

shim_dev *shim_open(void);
void shim_close(shim_dev *dev);
int shim_init_check(shim_dev *dev);
int shim_set_voice_volume(shim_dev *dev, float volume);
int shim_set_master_volume(shim_dev *dev, float volume);
int shim_set_mode(shim_dev *dev, int mode);
int shim_set_mic_mute(shim_dev *dev, bool state);
int shim_get_mic_mute(shim_dev *dev, bool *state);
int shim_set_parameters(shim_dev *dev, const char *kv);
char *shim_get_parameters(shim_dev *dev, const char *keys);   /* free() it */
size_t shim_get_input_buffer_size(shim_dev *dev, uint32_t rate, int format, int channels);
int shim_dump(shim_dev *dev, int fd);

int shim_open_output(shim_dev *dev, uint32_t devices, int *format,
                     uint32_t *channels, uint32_t *rate, shim_out **out);
void shim_close_output(shim_dev *dev, shim_out *out);
uint32_t shim_out_rate(shim_out *out);
size_t shim_out_buffer_size(shim_out *out);
uint32_t shim_out_channels(shim_out *out);
int shim_out_format(shim_out *out);
uint32_t shim_out_latency(shim_out *out);
int shim_out_set_volume(shim_out *out, float left, float right);
ssize_t shim_out_write(shim_out *out, const void *buffer, size_t bytes);
int shim_out_standby(shim_out *out);
int shim_out_dump(shim_out *out, int fd);
int shim_out_set_parameters(shim_out *out, const char *kv);
char *shim_out_get_parameters(shim_out *out, const char *keys);
int shim_out_render_position(shim_out *out, uint32_t *frames);

int shim_open_input(shim_dev *dev, uint32_t devices, int *format,
                    uint32_t *channels, uint32_t *rate, int acoustics, shim_in **in);
void shim_close_input(shim_dev *dev, shim_in *in);
uint32_t shim_in_rate(shim_in *in);
size_t shim_in_buffer_size(shim_in *in);
uint32_t shim_in_channels(shim_in *in);
int shim_in_format(shim_in *in);
int shim_in_set_gain(shim_in *in, float gain);
ssize_t shim_in_read(shim_in *in, void *buffer, size_t bytes);
int shim_in_standby(shim_in *in);
int shim_in_dump(shim_in *in, int fd);
int shim_in_set_parameters(shim_in *in, const char *kv);
char *shim_in_get_parameters(shim_in *in, const char *keys);
uint32_t shim_in_frames_lost(shim_in *in);

#ifdef __cplusplus
}
#endif

#endif
