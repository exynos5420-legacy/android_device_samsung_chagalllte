LOCAL_PATH := device/samsung/chagalllte

DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/init.rc:root/init.rc \
    $(LOCAL_PATH)/rootdir/init.universal5420.rc:root/init.universal5420.rc \
    $(LOCAL_PATH)/rootdir/ueventd.universal5420.rc:root/ueventd.universal5420.rc \
    $(LOCAL_PATH)/prebuilt/zImage:kernel \
    $(LOCAL_PATH)/prebuilt/modules/dhd.ko:system/lib/modules/dhd.ko \
    $(LOCAL_PATH)/configs/wpa_supplicant.conf:system/etc/wifi/wpa_supplicant.conf \
    frameworks/base/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml

PRODUCT_COPY_FILES += \
    $(foreach f,$(notdir $(wildcard vendor/samsung/chagalllte/proprietary/wifi/*)),\
        vendor/samsung/chagalllte/proprietary/wifi/$(f):system/etc/wifi/$(f))

PRODUCT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=320 \
    dalvik.vm.heapsize=64m \
    wifi.interface=wlan0 \
    wifi.supplicant_scan_interval=15 \
    ro.secure=0 \
    persist.service.adb.enable=1

PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.secure=0 \
    ro.debuggable=1 \
    persist.service.adb.enable=1

PRODUCT_LOCALES += xhdpi hdpi

$(call inherit-product, build/target/product/full_base.mk)

# Bluetooth (BlueZ): BCM4354 patchram over ttySAC0
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/bt_hciattach.sh:system/bin/bt_hciattach.sh \
    vendor/samsung/chagalllte/proprietary/firmware/BT_FW_VER_BCM4354_003.001.012.0184.0286_Chagall_WIFI_ORC.hcd:system/vendor/firmware/BT_FW_VER_BCM4354_003.001.012.0184.0286_Chagall_WIFI_ORC.hcd

PRODUCT_PACKAGES += \
    brcm_patchram_plus

# 2D blitter for SurfaceFlinger composition (libagl copybit path)
PRODUCT_PACKAGES += \
    copybit.exynos5

# GPU (CHAGALLLTE_USE_MALI, see BoardConfig.mk): gralloc.exynos5 replaces
# the stock gralloc when installed (ro.board.platform=exynos5)
CHAGALLLTE_USE_MALI ?= true
ifeq ($(CHAGALLLTE_USE_MALI),true)
PRODUCT_PACKAGES += \
    gralloc.exynos5 \
    libGLES_mali \
    libuk
PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/mali/libmalicore.bc:system/vendor/lib/libmalicore.bc
PRODUCT_PROPERTY_OVERRIDES += \
    ro.opengles.version=131072
endif

# Keys: home button (KEY_HOMEPAGE) and touch keys (recents -> MENU)
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/keylayout/gpio-keys.kl:system/usr/keylayout/gpio-keys.kl \
    $(LOCAL_PATH)/keylayout/sec_touchkey.kl:system/usr/keylayout/sec_touchkey.kl

# Audio: the CM9 port's tinyalsa HAL under a GB libaudio wrapper
PRODUCT_PACKAGES += \
    audio.universal5420 \
    libaudio \
    libaudiopolicy \
    mixer_paths.xml \
    tinymix

# Sensors: KitKat sensors HAL blob (BMI055, AK09911C, CM3323)
PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/hw/sensors.universal5420.so:system/lib/hw/sensors.universal5420.so \
    $(LOCAL_PATH)/configs/init.sensors.sh:system/etc/init.sensors.sh \
    vendor/samsung/chagalllte/proprietary/lib/libak09911c.so:system/lib/libak09911c.so

# Storage: GBSDCARD as /mnt/sdcard via vold
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/vold.fstab:system/etc/vold.fstab

# Lights: panel backlight + touch key backlight
PRODUCT_PACKAGES += \
    lights.universal5420

# RIL: XMM7260 via the KitKat libsec-ril blob, Samsung libril (ril/), GB rild
PRODUCT_PACKAGES += \
    libril \
    librilutils \
    rild \
    libsecril-client \
    libsecril-client-sap

PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/lib/libsec-ril.so:system/lib/libsec-ril.so \
    vendor/samsung/chagalllte/proprietary/lib/libsecnativefeature.so:system/lib/libsecnativefeature.so \
    vendor/samsung/chagalllte/proprietary/sbin/cbd:root/sbin/cbd \
    $(LOCAL_PATH)/rootdir/init.baseband.rc:root/init.baseband.rc \
    frameworks/base/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml

PRODUCT_PROPERTY_OVERRIDES += \
    rild.libpath=/system/lib/libsec-ril.so \
    rild.libargs=-d /dev/ttyS0 \
    ro.telephony.ril_class=chagalllteRIL \
    ro.telephony.default_network=9 \
    ro.ril.telephony.mqanelements=6 \
    ro.ril.gprsclass=10 \
    ro.ril.hsxpa=1

# GPS: KitKat gpsd + gps.default (PIE gpsd needs the bionic linker backport)
PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/bin/gpsd:system/bin/gpsd \
    vendor/samsung/chagalllte/proprietary/hw/gps.default.so:system/lib/hw/gps.default.so \
    vendor/samsung/chagalllte/proprietary/etc/gps.xml:system/etc/gps.xml \
    vendor/samsung/chagalllte/proprietary/etc/gps.conf:system/etc/gps.conf \
    frameworks/base/data/etc/android.hardware.location.gps.xml:system/etc/permissions/android.hardware.location.gps.xml

# Camera: KitKat HAL1 blob + Samsung libs under the GB libcamera wrapper
PRODUCT_PACKAGES += \
    libcamera \
    libcsc \
    libhwjpeg \
    libion_exynos \
    libion \
    libexynosv4l2 \
    libexynosutils \
    libexynosgscaler \
    libpower

PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/hw/camera.universal5420.so:system/lib/hw/camera.universal5420.so \
    $(foreach f,libexynoscamera.so libvdis.so libliveframework.so libarcsoft_nighthawk.so,\
        vendor/samsung/chagalllte/proprietary/lib/$(f):system/lib/$(f)) \
    frameworks/base/data/etc/android.hardware.camera.xml:system/etc/permissions/android.hardware.camera.xml \
    frameworks/base/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
    frameworks/base/data/etc/android.hardware.camera.autofocus.xml:system/etc/permissions/android.hardware.camera.autofocus.xml

# Firmware (camera fimc-is, MFC, audio DSP, BT patch)
PRODUCT_COPY_FILES += \
    $(foreach f,$(notdir $(wildcard vendor/samsung/chagalllte/proprietary/firmware/*)),\
        vendor/samsung/chagalllte/proprietary/firmware/$(f):system/vendor/firmware/$(f))

# Exynos MFC OMX (hardware/samsung_slsi/openmax) + stagefright plugin
PRODUCT_PACKAGES += \
    libstagefrighthw \
    libExynosOMX_Core \
    libExynosOMX_Resourcemanager \
    libOMX.Exynos.AVC.Decoder \
    libOMX.Exynos.MPEG4.Decoder \
    libOMX.Exynos.AVC.Encoder \
    libOMX.Exynos.MPEG4.Encoder

# Fingerprint: VFS61xx HAL + MobiCore t-base userspace (source built),
# Validity trustlets from the stock firmware, framework FingerprintService
PRODUCT_PACKAGES += \
    fingerprint.universal5420 \
    mcDriverDaemon \
    libMcClient \
    libMcRegistry \
    fptest

PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/android.hardware.fingerprint.xml:system/etc/permissions/android.hardware.fingerprint.xml \
    vendor/samsung/chagalllte/proprietary/app/FFFFFFFF000000000000000000000001.drbin:system/app/FFFFFFFF000000000000000000000001.drbin \
    $(foreach f,$(notdir $(wildcard vendor/samsung/chagalllte/proprietary/app/mcRegistry/*.tlbin)),\
        vendor/samsung/chagalllte/proprietary/app/mcRegistry/$(f):system/app/mcRegistry/$(f))

# Consumer IR (iCE40 FPGA IR blaster): HAL + framework ConsumerIrService
PRODUCT_PACKAGES += \
    consumerir.universal5420

PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/android.hardware.consumerir.xml:system/etc/permissions/android.hardware.consumerir.xml

# Camcorder/JPEG profiles for both cameras (GB-safe qualities only)
PRODUCT_COPY_FILES += \
    device/samsung/chagalllte/configs/media_profiles.xml:system/etc/media_profiles.xml

# Off-mode charging: AOSP charger (ICS backport) with its frames
PRODUCT_PACKAGES += \
    charger
