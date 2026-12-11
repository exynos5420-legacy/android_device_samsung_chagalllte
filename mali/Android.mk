# KitKat Mali GLES blob on ICS: KitKat-layout android::Region (libuk) and
# the blob with its libui.so dependency renamed to libuk.so.
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libuk
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := kk_region.cpp
LOCAL_SHARED_LIBRARIES := libutils
LOCAL_PRELINK_MODULE := false
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := libGLES_mali
LOCAL_MODULE_TAGS := optional
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_SUFFIX := .so
LOCAL_MODULE_PATH := $(TARGET_OUT)/vendor/lib/egl
LOCAL_REQUIRED_MODULES := libuk
include $(BUILD_SYSTEM)/base_rules.mk

MALI_BLOB := vendor/samsung/chagalllte/proprietary/vendor/lib/egl/libGLES_mali.so
$(LOCAL_BUILT_MODULE): PRIVATE_SCRIPT := $(LOCAL_PATH)/patch_needed.py
$(LOCAL_BUILT_MODULE): $(MALI_BLOB) $(LOCAL_PATH)/patch_needed.py
	@echo "Patch Mali blob: $@"
	$(hide) mkdir -p $(dir $@)
	$(hide) python $(PRIVATE_SCRIPT) $< $@ libui.so libuk.so
