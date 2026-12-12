# CM7 (Gingerbread 2.3.7) board config for the Galaxy Tab S 10.5 LTE
# (SM-T805, chagalllte, Exynos 5420). Kernel: the CM9 port's 3.4 zImage.

LOCAL_PATH := device/samsung/chagalllte

BOARD_VENDOR := samsung
TARGET_BOARD_PLATFORM := exynos5
TARGET_BOOTLOADER_BOARD_NAME := universal5420
TARGET_OTA_ASSERT_DEVICE := chagalllte,SM-T805

TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
ARCH_ARM_HAVE_TLS_REGISTER := true

TARGET_NO_BOOTLOADER := true
TARGET_NO_RADIOIMAGE := true

TARGET_PREBUILT_KERNEL := $(LOCAL_PATH)/prebuilt/zImage
BOARD_KERNEL_BASE := 0x10000000
BOARD_KERNEL_PAGESIZE := 2048
# userdata_split: kernel presents USERDATA also as GBDATA (p22, 4 GiB, /data)
# and GBSDCARD (p23, the rest, vfat /mnt/sdcard); the GPT is untouched
BOARD_KERNEL_CMDLINE := console=ttySAC2,115200 androidboot.hardware=universal5420 userdata_split=4096

# Own init.rc: GB's mounts yaffs2/MTD
TARGET_PROVIDES_INIT_RC := true

# GPU: the KitKat Mali-T628 blob (device mali/) on gralloc.exynos5 (ION
# buffers, posts to the DECON itself), with the KitKat ANativeWindow ABI.
# CHAGALLLTE_USE_MALI=false: software GL (libagl) on the stock gralloc, which
# pans fb0's double-height virtual screen.
CHAGALLLTE_USE_MALI ?= true
ifeq ($(CHAGALLLTE_USE_MALI),true)
BOARD_EGL_CFG := $(LOCAL_PATH)/egl-mali.cfg
BOARD_USES_ANW_FENCE_COMPAT := true
else
BOARD_EGL_CFG := $(LOCAL_PATH)/egl.cfg
endif

BOARD_USES_GENERIC_AUDIO := false
CHAGALLLTE_GB_AUDIO := true
USE_CAMERA_STUB := false
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_BCM := true

BOARD_BOOTIMAGE_PARTITION_SIZE := 8388608
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 9639936
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 2506096640
BOARD_USERDATAIMAGE_PARTITION_SIZE := 12629049344
BOARD_FLASH_BLOCK_SIZE := 4096
TARGET_USERIMAGES_USE_EXT4 := true

BOARD_HAS_NO_MISC_PARTITION := true
BOARD_HAS_NO_SELECT_BUTTON := true
BOARD_HAS_LARGE_FILESYSTEM := true
BOARD_USES_MMCUTILS := true
BOARD_VOLD_EMMC_SHARES_DEV_MAJOR := true
BOARD_VOLD_MAX_PARTITIONS := 32

# WiFi: BCM4354 via bcmdhd built as a module (dhd.ko) for GB's wifi HAL;
# wpa_supplicant 0.6 over cfg80211's wireless-extensions compat
WPA_SUPPLICANT_VERSION := VER_0_6_X
BOARD_WPA_SUPPLICANT_DRIVER := WEXT
BOARD_WLAN_DEVICE := bcmdhd
WIFI_DRIVER_MODULE_PATH := "/system/lib/modules/dhd.ko"
WIFI_DRIVER_MODULE_NAME := "dhd"
WIFI_DRIVER_MODULE_ARG := "firmware_path=/system/etc/wifi/bcmdhd_sta.bin nvram_path=/system/etc/wifi/nvram_net.txt"
# bcmdhd (cfg80211) answers Android DRIVER commands only on SIOCDEVPRIVATE+1
# and has no SIOCSIWPRIV combo scan
BOARD_WEXT_ANDROID_PRIV_CMD := true
BOARD_WEXT_NO_COMBO_SCAN := true

# libagl hands texture draws to copybit (FIMG2D) instead of pixelflinger
TARGET_LIBAGL_USE_GRALLOC_COPYBITS := true
# SurfaceFlinger draws the dim layer with a texture, which libagl can
# then hand to copybit (plane alpha) instead of blending it in software
BOARD_AVOID_DRAW_TEXTURE_EXTENSION := true

# KitKat blobs (e.g. libak09911c) take __android_log_* from libcutils
BOARD_NEEDS_CUTILS_LOG := true

# UMS through the android_usb gadget's mass_storage function
TARGET_USE_CUSTOM_LUN_FILE_PATH := "/sys/class/android_usb/android0/f_mass_storage/lun%d/file"

# RIL: Samsung libril (device ril/) for the KitKat libsec-ril blob
BOARD_PROVIDES_LIBRIL := true
BOARD_MODEM_TYPE := xmm7260
BOARD_RIL_HEADER_PATH := device/samsung/chagalllte/include

# GPS: KitKat gpsd/HAL; Samsung GpsSvInfo/GpsCallbacks layout for the JNI
BOARD_GPS_HEADER_PATH := device/samsung/chagalllte/include

# Exynos support libraries (hardware/samsung_slsi, CM9 port layout)
TARGET_SOC := exynos5420
TARGET_SLSI_VARIANT := insignal
BOARD_USE_DMA_BUF := true
# Exynos OMX: MFC tiled NV12 -> linear output on the GScaler (dmabuf) instead
# of the CPU reading uncached MFC buffers
BOARD_USE_CSC_HW := true
# stagefright: MP4 presentation timestamps; the MFC returns B-frame streams in
# display order, and with decode timestamps every other frame looked late
BOARD_USE_MP4_CTTS := true

# Autosleep kernel: SurfaceFlinger powers the panel down on screen off (the
# s3c-fb driver holds a wakeup source while the panel is on)
BOARD_FB_BLANK_ON_SCREEN_OFF := true

# Camera: KitKat HAL1 blob under device camera/ libcamera wrapper; GB gralloc
# accepts the Exynos-layout preview buffers the wrapper allocates
BOARD_GRALLOC_EXYNOS_CAMERA_HANDLES := true
BOARD_CAMERA_PREVIEW_RGB565 := true

# Off-mode charging: AOSP charger (system/core/charger, GB backport); the
# kernel also registers sec-fuelgauge as a Battery supply, so name ours
BOARD_BATTERY_DEVICE_NAME := battery
# minui (charger) draws BGRA on fb0
TARGET_RECOVERY_PIXEL_FORMAT := "BGRA_8888"
# charger frames in the style of the status bar battery (charger/, made by
# make_charger_frames.py)
BOARD_CHARGER_RES := device/samsung/chagalllte/charger/images
