LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)
LOCAL_SRC_FILES := resample.c
LOCAL_MODULE:= libspeexresampler
LOCAL_MODULE_TAGS := optional
LOCAL_CFLAGS += -DEXPORT= -DFIXED_POINT -DRESAMPLE_FORCE_FULL_SINC_TABLE
LOCAL_CFLAGS += -O3 -fstrict-aliasing -fprefetch-loop-arrays
ifeq ($(ARCH_ARM_HAVE_NEON),true)
LOCAL_CFLAGS += -D_USE_NEON
endif
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
