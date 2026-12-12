LOCAL_PATH := $(call my-dir)

# IrTest: sends the Samsung TV power code through ConsumerIrManager and the
# Samsung IrdaManager (debug app, build with "make IrTest")
include $(CLEAR_VARS)
LOCAL_MODULE_TAGS := optional
LOCAL_PACKAGE_NAME := IrTest
LOCAL_SRC_FILES := $(call all-java-files-under, src)
LOCAL_CERTIFICATE := platform
include $(BUILD_PACKAGE)
