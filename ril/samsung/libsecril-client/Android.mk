# Copyright 2006 The Android Open Source Project

LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE_TAGS := optional

LOCAL_SRC_FILES:= \
    secril-client.cpp

LOCAL_SHARED_LIBRARIES := \
    libutils \
    libbinder \
    libcutils \
    libhardware_legacy

LOCAL_CFLAGS := 

ifeq ($(BOARD_MODEM_TYPE),xmm7260)
LOCAL_CFLAGS += -DMODEM_TYPE_XMM7260
endif

# device ril.h with the Samsung struct extensions (CM11 used
# TARGET_SPECIFIC_HEADER_PATH, which would apply to every module on ICS)
ifneq ($(BOARD_RIL_HEADER_PATH),)
LOCAL_C_INCLUDES := $(BOARD_RIL_HEADER_PATH) $(LOCAL_C_INCLUDES)
endif

LOCAL_MODULE:= libsecril-client
LOCAL_PRELINK_MODULE := false
LOCAL_LDLIBS += -lpthread

LOCAL_C_INCLUDES += device/samsung/chagalllte/include
LOCAL_CFLAGS += -include device/samsung/chagalllte/include/ril_log_compat.h
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)
