LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)
LOCAL_C_INCLUDES += $(CHAGALLLTE_AUDIO_INCLUDES) external/expat/lib
LOCAL_CFLAGS += $(CHAGALLLTE_AUDIO_CFLAGS)
LOCAL_SRC_FILES:= audio_route.c
LOCAL_MODULE := libaudioroute
LOCAL_SHARED_LIBRARIES:= liblog libcutils libutils libexpat libtinyalsa
LOCAL_MODULE_TAGS := optional
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
