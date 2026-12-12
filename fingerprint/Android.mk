#
# Copyright (C) 2016 The Mokee Project
# Copyright (C) 2016 The CyanogenMod Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# VFS61xx swipe sensor HAL (fingerprint 2.1 ABI): talks to /dev/vfsspi and
# the Validity trustlets through MobiCore. From the universal5420 LineageOS
# HAL, built for the GB/ICS ports (loaded by the framework FingerprintService).

LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := fingerprint.universal5420
LOCAL_MODULE_PATH := $(TARGET_OUT_SHARED_LIBRARIES)/hw
LOCAL_SRC_FILES := \
    fingerprint.c \
    fingerprint_tz.c \
    hash.c

LOCAL_C_INCLUDES += \
    external/sqlite/dist \
    hardware/samsung_slsi/exynos5420/libion/include \
    hardware/samsung_slsi/exynos5420/mobicore/common/MobiCore/inc \
    hardware/samsung_slsi/exynos5420/mobicore/daemon/ClientLib/public \
    $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr/include

LOCAL_CFLAGS += -std=gnu99 -include $(LOCAL_PATH)/fp_compat.h \
    -include device/samsung/chagalllte/include/ril_log_compat.h

LOCAL_SHARED_LIBRARIES := \
        liblog \
        libsqlite \
        libdl \
        libion \
        libcutils \
        libMcClient

LOCAL_LDFLAGS += -Wl,--version-script,$(LOCAL_PATH)/exports.map
LOCAL_ADDITIONAL_DEPENDENCIES := $(LOCAL_PATH)/exports.map \
    $(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr

LOCAL_PRELINK_MODULE := false
LOCAL_MODULE_TAGS := optional

include $(BUILD_SHARED_LIBRARY)

include $(LOCAL_PATH)/fptest/Android.mk
