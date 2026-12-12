LOCAL_PATH := $(call my-dir)

# fptest: shell driver for the fingerprint HAL (debug)
include $(CLEAR_VARS)
LOCAL_MODULE := fptest
LOCAL_MODULE_TAGS := eng
LOCAL_SRC_FILES := fptest.c
LOCAL_SHARED_LIBRARIES := libhardware libcutils
include $(BUILD_EXECUTABLE)
