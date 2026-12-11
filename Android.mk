LOCAL_PATH := $(call my-dir)
ifeq ($(TARGET_DEVICE),chagalllte)
include $(call all-makefiles-under,$(LOCAL_PATH))
endif

# Kernel headers of the GB kernel (make headers_install, plus the sanitized
# ion.h) where the Exynos libraries look for them
ifeq ($(TARGET_DEVICE),chagalllte)
CHAGALLLTE_KERNEL_HEADERS := $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr
$(CHAGALLLTE_KERNEL_HEADERS): $(shell find device/samsung/chagalllte/prebuilt/kernel-headers -type f)
	rm -rf $@
	mkdir -p $@
	cp -r device/samsung/chagalllte/prebuilt/kernel-headers/include $@/
endif
