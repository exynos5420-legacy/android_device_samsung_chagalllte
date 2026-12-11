LOCAL_PATH := $(call my-dir)

# libcamera: GB CameraHardwareInterface on the KitKat HAL1 camera module
include $(CLEAR_VARS)
LOCAL_MODULE := libcamera
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := CameraHardwareHAL.cpp camera_shim.c
LOCAL_C_INCLUDES := \
    $(LOCAL_PATH)/include \
    hardware/samsung_slsi/exynos5-insignal/include
LOCAL_SHARED_LIBRARIES := liblog libcutils libutils libbinder libcamera_client \
    libhardware libion_exynos
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
