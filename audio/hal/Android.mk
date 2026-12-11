LOCAL_PATH := $(call my-dir)

# Audio HAL (from the CM9 port), loaded by libaudio below
include $(CLEAR_VARS)
LOCAL_MODULE := audio.universal5420
LOCAL_MODULE_PATH := $(TARGET_OUT_SHARED_LIBRARIES)/hw
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := audio_hw.c ril_interface.c str_parms.c
LOCAL_C_INCLUDES += $(CHAGALLLTE_AUDIO_INCLUDES)
LOCAL_CFLAGS += $(CHAGALLLTE_AUDIO_CFLAGS)
LOCAL_SHARED_LIBRARIES := liblog libcutils libtinyalsa libaudioutils libdl \
	libaudience_voicefx libaudioroute
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)

# Audience voice preprocessing library
include $(CLEAR_VARS)
LOCAL_MODULE := libaudience_voicefx
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES:= eS325VoiceProcessing.cpp
LOCAL_C_INCLUDES += $(CHAGALLLTE_AUDIO_INCLUDES)
LOCAL_CFLAGS += $(CHAGALLLTE_AUDIO_CFLAGS)
LOCAL_SHARED_LIBRARIES := liblog libutils
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)

# Mixer configuration
include $(CLEAR_VARS)
LOCAL_MODULE := mixer_paths.xml
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := ETC
LOCAL_SRC_FILES := mixer_paths.xml
LOCAL_MODULE_PATH := $(TARGET_OUT_ETC)
include $(BUILD_PREBUILT)
