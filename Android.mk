LOCAL_PATH := $(call my-dir)
ifeq ($(TARGET_DEVICE),chagalllte)
include $(call all-makefiles-under,$(LOCAL_PATH))
endif
