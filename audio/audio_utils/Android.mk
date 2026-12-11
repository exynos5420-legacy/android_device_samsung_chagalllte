LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libaudioutils
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES:= resampler.c echo_reference.c
LOCAL_C_INCLUDES += $(CHAGALLLTE_AUDIO_INCLUDES)
LOCAL_CFLAGS += $(CHAGALLLTE_AUDIO_CFLAGS)
LOCAL_SHARED_LIBRARIES := libcutils libspeexresampler
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
