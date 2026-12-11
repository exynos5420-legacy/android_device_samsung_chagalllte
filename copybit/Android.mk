LOCAL_PATH := $(call my-dir)

# copybit on the Exynos 5420 FIMG2D blitter, used by libagl
# (TARGET_LIBAGL_USE_GRALLOC_COPYBITS) for SurfaceFlinger composition
include $(CLEAR_VARS)
LOCAL_MODULE := copybit.$(TARGET_BOARD_PLATFORM)
LOCAL_MODULE_PATH := $(TARGET_OUT_SHARED_LIBRARIES)/hw
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := copybit.c
LOCAL_SHARED_LIBRARIES := liblog libcutils
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
