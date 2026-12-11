#define LOG_TAG "AudioHardwareHAL"

#include <errno.h>
#include <cutils/log.h>
#include <hardware/hardware.h>
#include <hardware/audio.h>

#include "hal_shim.h"

#define DEV(d) ((struct audio_hw_device *) (d))
#define OUT(o) ((struct audio_stream_out *) (o))
#define IN(i)  ((struct audio_stream_in *) (i))

shim_dev *shim_open(void)
{
    const struct hw_module_t *module;
    struct audio_hw_device *dev = NULL;
    int err = hw_get_module(AUDIO_HARDWARE_MODULE_ID, &module);
    if (err) {
        LOGE("hw_get_module(audio) failed: %d", err);
        return NULL;
    }
    err = audio_hw_device_open(module, &dev);
    if (err) {
        LOGE("audio_hw_device_open failed: %d", err);
        return NULL;
    }
    return (shim_dev *) dev;
}

void shim_close(shim_dev *dev) { audio_hw_device_close(DEV(dev)); }
int shim_init_check(shim_dev *dev) { return DEV(dev)->init_check(DEV(dev)); }
int shim_set_voice_volume(shim_dev *dev, float v) { return DEV(dev)->set_voice_volume(DEV(dev), v); }
int shim_set_master_volume(shim_dev *dev, float v)
{
    return DEV(dev)->set_master_volume ? DEV(dev)->set_master_volume(DEV(dev), v) : -ENOSYS;
}
int shim_set_mode(shim_dev *dev, int mode) { return DEV(dev)->set_mode(DEV(dev), mode); }
int shim_set_mic_mute(shim_dev *dev, bool s) { return DEV(dev)->set_mic_mute(DEV(dev), s); }
int shim_get_mic_mute(shim_dev *dev, bool *s) { return DEV(dev)->get_mic_mute(DEV(dev), s); }
int shim_set_parameters(shim_dev *dev, const char *kv) { return DEV(dev)->set_parameters(DEV(dev), kv); }
char *shim_get_parameters(shim_dev *dev, const char *k) { return DEV(dev)->get_parameters(DEV(dev), k); }
size_t shim_get_input_buffer_size(shim_dev *dev, uint32_t rate, int format, int channels)
{
    return DEV(dev)->get_input_buffer_size(DEV(dev), rate, format, channels);
}
int shim_dump(shim_dev *dev, int fd) { return DEV(dev)->dump(DEV(dev), fd); }

int shim_open_output(shim_dev *dev, uint32_t devices, int *format,
                     uint32_t *channels, uint32_t *rate, shim_out **out)
{
    struct audio_stream_out *o = NULL;
    int err = DEV(dev)->open_output_stream(DEV(dev), devices, format, channels, rate, &o);
    *out = (shim_out *) o;
    return err;
}
void shim_close_output(shim_dev *dev, shim_out *out) { DEV(dev)->close_output_stream(DEV(dev), OUT(out)); }
uint32_t shim_out_rate(shim_out *o) { return OUT(o)->common.get_sample_rate(&OUT(o)->common); }
size_t shim_out_buffer_size(shim_out *o) { return OUT(o)->common.get_buffer_size(&OUT(o)->common); }
uint32_t shim_out_channels(shim_out *o) { return OUT(o)->common.get_channels(&OUT(o)->common); }
int shim_out_format(shim_out *o) { return OUT(o)->common.get_format(&OUT(o)->common); }
uint32_t shim_out_latency(shim_out *o) { return OUT(o)->get_latency(OUT(o)); }
int shim_out_set_volume(shim_out *o, float l, float r) { return OUT(o)->set_volume(OUT(o), l, r); }
ssize_t shim_out_write(shim_out *o, const void *b, size_t n) { return OUT(o)->write(OUT(o), b, n); }
int shim_out_standby(shim_out *o) { return OUT(o)->common.standby(&OUT(o)->common); }
int shim_out_dump(shim_out *o, int fd) { return OUT(o)->common.dump(&OUT(o)->common, fd); }
int shim_out_set_parameters(shim_out *o, const char *kv) { return OUT(o)->common.set_parameters(&OUT(o)->common, kv); }
char *shim_out_get_parameters(shim_out *o, const char *k) { return OUT(o)->common.get_parameters(&OUT(o)->common, k); }
int shim_out_render_position(shim_out *o, uint32_t *f) { return OUT(o)->get_render_position(OUT(o), f); }

int shim_open_input(shim_dev *dev, uint32_t devices, int *format,
                    uint32_t *channels, uint32_t *rate, int acoustics, shim_in **in)
{
    struct audio_stream_in *i = NULL;
    int err = DEV(dev)->open_input_stream(DEV(dev), devices, format, channels, rate,
                                          (audio_in_acoustics_t) acoustics, &i);
    *in = (shim_in *) i;
    return err;
}
void shim_close_input(shim_dev *dev, shim_in *in) { DEV(dev)->close_input_stream(DEV(dev), IN(in)); }
uint32_t shim_in_rate(shim_in *i) { return IN(i)->common.get_sample_rate(&IN(i)->common); }
size_t shim_in_buffer_size(shim_in *i) { return IN(i)->common.get_buffer_size(&IN(i)->common); }
uint32_t shim_in_channels(shim_in *i) { return IN(i)->common.get_channels(&IN(i)->common); }
int shim_in_format(shim_in *i) { return IN(i)->common.get_format(&IN(i)->common); }
int shim_in_set_gain(shim_in *i, float g) { return IN(i)->set_gain(IN(i), g); }
ssize_t shim_in_read(shim_in *i, void *b, size_t n) { return IN(i)->read(IN(i), b, n); }
int shim_in_standby(shim_in *i) { return IN(i)->common.standby(&IN(i)->common); }
int shim_in_dump(shim_in *i, int fd) { return IN(i)->common.dump(&IN(i)->common, fd); }
int shim_in_set_parameters(shim_in *i, const char *kv) { return IN(i)->common.set_parameters(&IN(i)->common, kv); }
char *shim_in_get_parameters(shim_in *i, const char *k) { return IN(i)->common.get_parameters(&IN(i)->common, k); }
uint32_t shim_in_frames_lost(shim_in *i) { return IN(i)->get_input_frames_lost(IN(i)); }
