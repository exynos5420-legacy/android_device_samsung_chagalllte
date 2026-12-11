# Audio for GB: the CM9 port's tinyalsa audio HAL (audio.primary) with the
# ICS/KK libraries it needs, plus libaudio, GB's AudioHardwareInterface on
# top of the HAL. Everything is vendored here so no GB repo changes.
CHAGALLLTE_AUDIO := $(call my-dir)
CHAGALLLTE_AUDIO_INCLUDES := \
    $(CHAGALLLTE_AUDIO)/include \
    $(CHAGALLLTE_AUDIO)/tinyalsa/include \
    $(CHAGALLLTE_AUDIO)/audio_utils/include \
    $(CHAGALLLTE_AUDIO)/audio_route/include \
    $(CHAGALLLTE_AUDIO)/speexresampler/include

ifeq ($(CHAGALLLTE_GB_AUDIO),true)
CHAGALLLTE_AUDIO_CFLAGS := -include $(CHAGALLLTE_AUDIO)/include/alog_compat.h
include $(call all-makefiles-under,$(CHAGALLLTE_AUDIO))
endif
