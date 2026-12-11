LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libaudio
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := AudioHardwareHAL.cpp hal_shim.c
LOCAL_C_INCLUDES += $(CHAGALLLTE_AUDIO_INCLUDES)
LOCAL_CFLAGS += $(CHAGALLLTE_AUDIO_CFLAGS)
LOCAL_SHARED_LIBRARIES := libcutils libutils libhardware libmedia
# AudioHardwareInterface::create() and the stream base classes: AudioFlinger
# expects them from the device libaudio when generic audio is off
LOCAL_STATIC_LIBRARIES := libaudiointerface
ifeq ($(BOARD_HAVE_BLUETOOTH),true)
LOCAL_SHARED_LIBRARIES += liba2dp
endif
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libaudiopolicy
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := AudioPolicyManager.cpp
LOCAL_SHARED_LIBRARIES := libcutils libutils libmedia
LOCAL_STATIC_LIBRARIES := libaudiopolicybase
ifeq ($(BOARD_HAVE_BLUETOOTH),true)
LOCAL_CFLAGS += -DWITH_A2DP
endif
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
