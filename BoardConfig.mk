#
# Copyright (C) 2013 The CyanogenMod Project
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
# CM9 (Android 4.0 / ICS) downport of the chagalllte (SM-T805) tree.
# Phase 1: software rendering over /dev/graphics/fb0, prebuilt kernel.

LOCAL_PATH := device/samsung/chagalllte

# Platform
BOARD_VENDOR := samsung
TARGET_BOARD_PLATFORM := exynos5
# Not exynos5250, so hardware/samsung/exynos5 (5250 HALs) is not built
TARGET_SOC := exynos5420
# CM11-era Samsung LSI userspace (gscaler, v4l2, ion_exynos, OMX)
TARGET_SLSI_VARIANT := insignal

# Architecture
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
TARGET_CPU_SMP := true
ARCH_ARM_HAVE_TLS_REGISTER := true
ARCH_ARM_HAVE_NEON := true
ARCH_ARM_HAVE_VFP := true

# Bootloader
TARGET_BOOTLOADER_BOARD_NAME := universal5420
TARGET_NO_BOOTLOADER := true
TARGET_NO_RADIOIMAGE := true
TARGET_OTA_ASSERT_DEVICE := chagalllte

# Kernel (built separately in the chroot, see build-kernel.sh)
TARGET_PREBUILT_KERNEL := $(LOCAL_PATH)/prebuilt/zImage
BOARD_KERNEL_BASE := 0x10000000
BOARD_KERNEL_PAGESIZE := 2048
BOARD_KERNEL_CMDLINE := console=ttySAC2,115200 androidboot.hardware=universal5420
# CM9 mkbootimg puts the ramdisk at base + 0x01000000 (0x11000000),
# the same layout the CM11 tree used via --ramdisk_offset.

# Ramdisk
TARGET_PROVIDES_INIT_RC := false

# Graphics: the KitKat Mali blob (patched to libuk for KitKat Region, see
# mali/; relies on BOARD_USES_ANW_FENCE_COMPAT below). CHAGALLLTE_USE_MALI=false
# for software GLES (libagl).
CHAGALLLTE_USE_MALI ?= true
ifeq ($(CHAGALLLTE_USE_MALI),true)
BOARD_EGL_CFG := $(LOCAL_PATH)/configs/egl-mali.cfg
# hardware-accelerated app drawing (libhwui) on Mali
USE_OPENGL_RENDERER := true
else
USE_OPENGL_RENDERER := false
BOARD_EGL_CFG := $(LOCAL_PATH)/configs/egl.cfg
endif
TARGET_USES_GL_VENDOR_EXTENSIONS := false

# Lights (built from source)
TARGET_PROVIDES_LIBLIGHTS := true

# Audio: no ICS HAL yet, use the stub
BOARD_USES_GENERIC_AUDIO := true

# Bluetooth: ICS uses bluez; not wired up in phase 1
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_BCM := true

# Camera: none in phase 1
# Camera: KK Samsung HAL1 blob on the ported framework hooks
USE_CAMERA_STUB := false
COMMON_GLOBAL_CFLAGS += -DSAMSUNG_CAMERA_HARDWARE -DSAMSUNG_DVFS

# Partitions
BOARD_BOOTIMAGE_PARTITION_SIZE := 8388608
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 9639936
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 2506096640
BOARD_USERDATAIMAGE_PARTITION_SIZE := 12629049344
BOARD_FLASH_BLOCK_SIZE := 4096
TARGET_USERIMAGES_USE_EXT4 := true

# Storage: internal storage is /data/media served by the sdcard FUSE daemon
BOARD_HAS_SDCARD_INTERNAL := false
BOARD_VOLD_EMMC_SHARES_DEV_MAJOR := true
BOARD_VOLD_MAX_PARTITIONS := 32
TARGET_USE_CUSTOM_LUN_FILE_PATH := "/sys/class/android_usb/android0/f_mass_storage/lun%d/file"

# Recovery
TARGET_RECOVERY_PIXEL_FORMAT := "BGRA_8888"
BOARD_HAS_NO_SELECT_BUTTON := true
BOARD_HAS_LARGE_FILESYSTEM := true
BOARD_USES_MMCUTILS := true
BOARD_HAS_NO_MISC_PARTITION := true
TARGET_RECOVERY_FSTAB := $(LOCAL_PATH)/recovery/recovery.fstab

# Wifi (bcmdhd built into the kernel; firmware path switched via sysfs)
BOARD_HAVE_SAMSUNG_WIFI          := true
BOARD_WLAN_DEVICE                := bcmdhd
WPA_SUPPLICANT_VERSION           := VER_0_8_X
BOARD_WPA_SUPPLICANT_DRIVER      := NL80211
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_bcmdhd
BOARD_HOSTAPD_DRIVER             := NL80211
BOARD_HOSTAPD_PRIVATE_LIB        := lib_driver_cmd_bcmdhd
WIFI_DRIVER_FW_PATH_PARAM        := "/sys/module/dhd/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_STA          := "/system/etc/wifi/bcmdhd_sta.bin"
WIFI_DRIVER_FW_PATH_AP           := "/system/etc/wifi/bcmdhd_apsta.bin"
WIFI_DRIVER_FW_PATH_P2P          := "/system/etc/wifi/bcmdhd_sta.bin"

# inherit from the proprietary version
-include vendor/samsung/chagalllte/BoardConfigVendor.mk

# RIL: CM11 Samsung libril for the XMM7260 and the KK libsec-ril blob
BOARD_PROVIDES_LIBRIL := true
BOARD_MODEM_TYPE := xmm7260
BOARD_RIL_HEADER_PATH := device/samsung/chagalllte/include
BOARD_GPS_HEADER_PATH := device/samsung/chagalllte/include

# KitKat Mali GLES blob: KitKat fence entry points on ICS ANativeWindow
BOARD_USES_ANW_FENCE_COMPAT := true
# No implicit cross-process sync in the KitKat Mali driver or on FIMD overlays:
# never hand the producer the buffer that is on screen
BOARD_NO_ALLOW_DEQUEUE_CURRENT_BUFFER := true

# AOSP charger: the kernel also registers sec-fuelgauge as a Battery supply
BOARD_BATTERY_DEVICE_NAME := battery

# KitKat camera HAL refuses startPreview without a preview window
BOARD_CAMERA_DEFER_PREVIEW := true
BOARD_CAMERA_ION_HEAP_FD := true

# Exynos OMX (hardware/samsung_slsi/openmax): gralloc handles carry ION fds
BOARD_USE_DMA_BUF := true

# The MFC driver leaves the CPU cache of buffers to ION_FLAG_CACHED_NEEDS_SYNC
BOARD_USE_IMPROVED_BUFFER := true
