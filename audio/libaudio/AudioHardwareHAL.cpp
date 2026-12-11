/*
 * libaudio for Gingerbread on top of an ICS audio HAL module.
 *
 * GB's AudioFlinger takes a C++ AudioHardwareInterface from libaudio
 * (createAudioHardware()); the chagalllte audio code is the CM9 port's
 * tinyalsa HAL (audio.universal5420). This forwards one to the other through
 * hal_shim.c, the only file that sees the ICS HAL headers.
 *
 * Output channel masks differ (GB: FRONT_LEFT = 0x4, ICS: 0x1, so
 * GB = ICS << 2); input masks, device bits, formats and modes match.
 */

#define LOG_TAG "AudioHardwareHAL"

#include <errno.h>
#include <stdlib.h>

#include <utils/Log.h>
#include <utils/String8.h>
#include <utils/CallStack.h>
#include <hardware_legacy/AudioHardwareInterface.h>

#include "hal_shim.h"

namespace android {

static inline uint32_t outChannelsToHal(uint32_t gb) { return gb >> 2; }
static inline uint32_t outChannelsFromHal(uint32_t hal) { return hal << 2; }

static String8 takeString(char *s)
{
    String8 r(s ? s : "");
    free(s);
    return r;
}

class AudioStreamOutHAL : public AudioStreamOut {
public:
    AudioStreamOutHAL(shim_dev *dev, shim_out *out) : mDev(dev), mOut(out) {}
    virtual ~AudioStreamOutHAL() { shim_close_output(mDev, mOut); }

    virtual uint32_t sampleRate() const { return shim_out_rate(mOut); }
    virtual size_t bufferSize() const { return shim_out_buffer_size(mOut); }
    virtual uint32_t channels() const { return outChannelsFromHal(shim_out_channels(mOut)); }
    virtual int format() const { return shim_out_format(mOut); }
    virtual uint32_t latency() const { return shim_out_latency(mOut); }
    virtual status_t setVolume(float left, float right) {
        return shim_out_set_volume(mOut, left, right);
    }
    virtual ssize_t write(const void *buffer, size_t bytes) {
        return shim_out_write(mOut, buffer, bytes);
    }
    virtual status_t standby() { return shim_out_standby(mOut); }
    virtual status_t dump(int fd, const Vector<String16>& args) { return shim_out_dump(mOut, fd); }
    virtual status_t setParameters(const String8& kv) {
        return shim_out_set_parameters(mOut, kv.string());
    }
    virtual String8 getParameters(const String8& keys) {
        return takeString(shim_out_get_parameters(mOut, keys.string()));
    }
    virtual status_t getRenderPosition(uint32_t *dspFrames) {
        return shim_out_render_position(mOut, dspFrames);
    }

private:
    shim_dev *mDev;
    shim_out *mOut;
};

class AudioStreamInHAL : public AudioStreamIn {
public:
    AudioStreamInHAL(shim_dev *dev, shim_in *in) : mDev(dev), mIn(in) {}
    virtual ~AudioStreamInHAL() { shim_close_input(mDev, mIn); }

    virtual uint32_t sampleRate() const { return shim_in_rate(mIn); }
    virtual size_t bufferSize() const { return shim_in_buffer_size(mIn); }
    virtual uint32_t channels() const { return shim_in_channels(mIn); }
    virtual int format() const { return shim_in_format(mIn); }
    virtual status_t setGain(float gain) { return shim_in_set_gain(mIn, gain); }
    virtual ssize_t read(void *buffer, ssize_t bytes) { return shim_in_read(mIn, buffer, bytes); }
    virtual status_t dump(int fd, const Vector<String16>& args) { return shim_in_dump(mIn, fd); }
    virtual status_t standby() { return shim_in_standby(mIn); }
    virtual status_t setParameters(const String8& kv) {
        return shim_in_set_parameters(mIn, kv.string());
    }
    virtual String8 getParameters(const String8& keys) {
        return takeString(shim_in_get_parameters(mIn, keys.string()));
    }
    virtual unsigned int getInputFramesLost() const { return shim_in_frames_lost(mIn); }

private:
    shim_dev *mDev;
    shim_in *mIn;
};

class AudioHardwareHAL : public AudioHardwareInterface {
public:
    AudioHardwareHAL() : mDev(shim_open()) {}
    virtual ~AudioHardwareHAL() { if (mDev) shim_close(mDev); }

    virtual status_t initCheck() { return mDev ? shim_init_check(mDev) : NO_INIT; }
    virtual status_t setVoiceVolume(float v) { return shim_set_voice_volume(mDev, v); }
    virtual status_t setMasterVolume(float v) {
        /* no HAL master volume: AudioFlinger then applies it in its mixer */
        return shim_set_master_volume(mDev, v) ? INVALID_OPERATION : NO_ERROR;
    }
    virtual status_t setMode(int mode) { return shim_set_mode(mDev, mode); }
    virtual status_t setMicMute(bool state) { return shim_set_mic_mute(mDev, state); }
    virtual status_t getMicMute(bool *state) { return shim_get_mic_mute(mDev, state); }
    virtual status_t setParameters(const String8& kv) {
        return shim_set_parameters(mDev, kv.string());
    }
    virtual String8 getParameters(const String8& keys) {
        return takeString(shim_get_parameters(mDev, keys.string()));
    }
    virtual size_t getInputBufferSize(uint32_t sampleRate, int format, int channelCount) {
        return shim_get_input_buffer_size(mDev, sampleRate, format, channelCount);
    }

    virtual AudioStreamOut *openOutputStream(uint32_t devices, int *format,
            uint32_t *channels, uint32_t *sampleRate, status_t *status) {
        int fmt = format ? *format : 0;
        uint32_t ch = channels ? outChannelsToHal(*channels) : 0;
        uint32_t rate = sampleRate ? *sampleRate : 0;
        shim_out *out = NULL;

        int err = shim_open_output(mDev, devices, &fmt, &ch, &rate, &out);
        if (err || !out) {
            if (status) *status = err;
            LOGE("open_output_stream(devices 0x%x, fmt %d, ch 0x%x, rate %u) failed: %d",
                 devices, format ? *format : -1, channels ? *channels : 0,
                 sampleRate ? *sampleRate : 0, err);
            CallStack cs;
            cs.update();
            cs.dump("open_output_stream failed: ");
            return NULL;
        }
        /* report what the stream really is: the HAL may leave the requested
         * values (e.g. 0 or mono) in place, and AudioFlinger makes anything
         * but 16-bit stereo a direct output that rejects ordinary tracks */
        if (format) *format = shim_out_format(out);
        if (channels) *channels = outChannelsFromHal(shim_out_channels(out));
        if (sampleRate) *sampleRate = shim_out_rate(out);
        if (status) *status = NO_ERROR;
        return new AudioStreamOutHAL(mDev, out);
    }
    virtual void closeOutputStream(AudioStreamOut *out) { delete out; }

    virtual AudioStreamIn *openInputStream(uint32_t devices, int *format,
            uint32_t *channels, uint32_t *sampleRate, status_t *status,
            AudioSystem::audio_in_acoustics acoustics) {
        int fmt = format ? *format : 0;
        uint32_t ch = channels ? *channels : 0;
        uint32_t rate = sampleRate ? *sampleRate : 0;
        shim_in *in = NULL;

        int err = shim_open_input(mDev, devices, &fmt, &ch, &rate, (int) acoustics, &in);
        if (format) *format = fmt;
        if (channels) *channels = ch;
        if (sampleRate) *sampleRate = rate;
        if (status) *status = err;
        if (err || !in) {
            LOGE("open_input_stream(devices 0x%x) failed: %d", devices, err);
            return NULL;
        }
        return new AudioStreamInHAL(mDev, in);
    }
    virtual void closeInputStream(AudioStreamIn *in) { delete in; }

    virtual status_t dumpState(int fd, const Vector<String16>& args) { return shim_dump(mDev, fd); }

protected:
    virtual status_t dump(int fd, const Vector<String16>& args) { return shim_dump(mDev, fd); }

private:
    shim_dev *mDev;
};

extern "C" AudioHardwareInterface *createAudioHardware(void)
{
    return new AudioHardwareHAL();
}

}; // namespace android
