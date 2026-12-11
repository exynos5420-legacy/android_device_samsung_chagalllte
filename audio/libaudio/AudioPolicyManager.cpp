/*
 * libaudiopolicy for chagalllte on GB: the stock AudioPolicyManagerBase.
 */

#define LOG_TAG "AudioPolicyManager"

#include <utils/Log.h>
#include <hardware_legacy/AudioPolicyManagerBase.h>

namespace android {

class AudioPolicyManager : public AudioPolicyManagerBase {
public:
    AudioPolicyManager(AudioPolicyClientInterface *clientInterface)
        : AudioPolicyManagerBase(clientInterface) {}
    virtual ~AudioPolicyManager() {}

protected:
    virtual bool hasBackMicrophone() const { return false; }

    /* The HAL drives a single PCM output: never ask it for a direct PCM one
     * (only non-PCM formats would need that, and it has none) */
    virtual bool needsDirectOuput(AudioSystem::stream_type stream,
                                  uint32_t samplingRate, uint32_t format,
                                  uint32_t channels, AudioSystem::output_flags flags,
                                  uint32_t device) {
        bool direct = format != 0 && !AudioSystem::isLinearPCM(format);
        LOGV("needsDirectOuput(stream %d, rate %u, format %u, ch 0x%x, flags 0x%x, dev 0x%x) = %d",
             stream, samplingRate, format, channels, flags, device, direct);
        return direct;
    }
#ifdef WITH_A2DP
    virtual bool a2dpUsedForSonification() const { return true; }
#endif
};

extern "C" AudioPolicyInterface *createAudioPolicyManager(AudioPolicyClientInterface *clientInterface)
{
    return new AudioPolicyManager(clientInterface);
}

extern "C" void destroyAudioPolicyManager(AudioPolicyInterface *interface)
{
    delete interface;
}

}; // namespace android
