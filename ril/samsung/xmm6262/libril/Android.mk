# Copyright 2006 The Android Open Source Project

ifeq ($(BOARD_PROVIDES_LIBRIL),true)

LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)

LOCAL_SRC_FILES:= \
    ril.cpp \
    ril_event.cpp

LOCAL_SHARED_LIBRARIES := \
    liblog \
    libutils \
    libbinder \
    libcutils \
    libhardware_legacy \
    librilutils

LOCAL_CFLAGS :=

ifeq ($(BOARD_MODEM_TYPE),xmm7260)
LOCAL_CFLAGS += -DMODEM_TYPE_XMM7260
endif

# device ril.h with the Samsung struct extensions (CM11 used
# TARGET_SPECIFIC_HEADER_PATH, which would apply to every module on ICS)
ifneq ($(BOARD_RIL_HEADER_PATH),)
LOCAL_C_INCLUDES := $(BOARD_RIL_HEADER_PATH) $(LOCAL_C_INCLUDES)
endif

LOCAL_MODULE:= libril

LOCAL_LDLIBS += -lpthread

LOCAL_MODULE_TAGS := optional
LOCAL_C_INCLUDES += device/samsung/chagalllte/include
LOCAL_CFLAGS += -include device/samsung/chagalllte/include/ril_log_compat.h
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)


# For RdoServD which needs a static library
# =========================================
ifneq ($(ANDROID_BIONIC_TRANSITION),)
include $(CLEAR_VARS)

LOCAL_SRC_FILES:= \
    ril.cpp

LOCAL_STATIC_LIBRARIES := \
    libutils_static \
    libcutils \
    librilutils_static

LOCAL_CFLAGS :=

LOCAL_MODULE:= libril_static

LOCAL_LDLIBS += -lpthread

LOCAL_MODULE_TAGS := optional
LOCAL_C_INCLUDES += device/samsung/chagalllte/include
LOCAL_CFLAGS += -include device/samsung/chagalllte/include/ril_log_compat.h
LOCAL_PRELINK_MODULE := false
include $(BUILD_STATIC_LIBRARY)
endif # ANDROID_BIONIC_TRANSITION
endif # BOARD_PROVIDES_LIBRIL
