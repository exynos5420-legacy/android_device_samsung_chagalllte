/*
 * libaudiopolicy for chagalllte on GB: the stock AudioPolicyManagerBase.
 */

#define LOG_TAG "AudioPolicyManager"

#include <hardware_legacy/AudioPolicyManagerBase.h>

namespace android {

class AudioPolicyManager : public AudioPolicyManagerBase {
public:
    AudioPolicyManager(AudioPolicyClientInterface *clientInterface)
        : AudioPolicyManagerBase(clientInterface) {}
    virtual ~AudioPolicyManager() {}

protected:
    virtual bool hasBackMicrophone() const { return false; }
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
