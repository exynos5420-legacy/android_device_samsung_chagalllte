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
# CM9 (ICS) product configuration for chagalllte (SM-T805).

LOCAL_PATH := device/samsung/chagalllte
VENDOR_PATH := vendor/samsung/chagalllte/proprietary

$(call inherit-product, $(SRC_TARGET_DIR)/product/languages_full.mk)

PRODUCT_CHARACTERISTICS := tablet
DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay-ics

PRODUCT_AAPT_CONFIG := xlarge mdpi hdpi xhdpi
PRODUCT_AAPT_PREF_CONFIG := xhdpi

# Kernel
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/prebuilt/zImage:kernel

# Ramdisk
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir-ics/init.universal5420.rc:root/init.universal5420.rc \
    $(LOCAL_PATH)/configs/bt_hciattach.sh:system/bin/bt_hciattach.sh \
    $(LOCAL_PATH)/configs/media_profiles.xml:system/etc/media_profiles.xml \
    $(LOCAL_PATH)/rootdir-ics/init.universal5420.usb.rc:root/init.universal5420.usb.rc \
    $(LOCAL_PATH)/rootdir-ics/ueventd.universal5420.rc:root/ueventd.universal5420.rc \
    $(LOCAL_PATH)/rootdir-ics/init.sensors.sh:system/etc/init.sensors.sh

# Storage
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/vold.fstab:system/etc/vold.fstab

# Graphics: libagl (software GLES) rendering into ion buffers from the
# exynos5420 gralloc, posted by the ICS port of the exynos5 hwcomposer.
# egl.cfg comes from BOARD_EGL_CFG (CHAGALLLTE_USE_MALI in BoardConfig);
# the Mali blob is installed either way and only used when listed there.
PRODUCT_COPY_FILES += \
    $(VENDOR_PATH)/vendor/lib/libmalicore.bc:system/vendor/lib/libmalicore.bc

# Mali blob with libui.so -> libuk.so (KitKat android::Region), see mali/
PRODUCT_PACKAGES += \
    libGLES_mali \
    libuk

PRODUCT_PACKAGES += \
    libion \
    gralloc.exynos5 \
    hwcomposer.exynos5

# gscaler path of the hwcomposer (insignal slsi userspace)
PRODUCT_PACKAGES += \
    libexynosgscaler \
    libexynosv4l2 \
    libexynosutils \
    libMcClient

# Lights
PRODUCT_PACKAGES += \
    lights.universal5420

# Audio: CM11 tinyalsa HAL ported to the ICS (v0) API in audio-ics/
PRODUCT_PACKAGES += \
    audio.primary.universal5420 \
    audio_policy.default \
    audio.a2dp.default \
    libaudioutils \
    libaudioroute \
    libaudience_voicefx \
    mixer_paths.xml \
    tinymix \
    tinyplay \
    tinycap \
    tinypcminfo

# Filesystem management tools
PRODUCT_PACKAGES += \
    make_ext4fs \
    setup_fs

# Misc
PRODUCT_PACKAGES += \
    com.android.future.usb.accessory

# Keylayouts
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/sec_touchkey.kl:system/usr/keylayout/sec_touchkey.kl

# Wifi
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/wpa_supplicant-ics.conf:system/etc/wifi/wpa_supplicant.conf

PRODUCT_COPY_FILES += \
    $(foreach f,$(notdir $(wildcard $(VENDOR_PATH)/etc/wifi/*)),\
        $(VENDOR_PATH)/etc/wifi/$(f):system/etc/wifi/$(f))

PRODUCT_PROPERTY_OVERRIDES += \
    wifi.interface=wlan0 \
    wifi.supplicant_scan_interval=15

# Firmware (MFC, audio DSP, Bluetooth patch) - data only, no KK libraries
PRODUCT_COPY_FILES += \
    $(foreach f,$(notdir $(wildcard $(VENDOR_PATH)/vendor/firmware/*)),\
        $(VENDOR_PATH)/vendor/firmware/$(f):system/vendor/firmware/$(f))

# Permissions (ICS keeps these in frameworks/base)
PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/tablet_core_hardware.xml:system/etc/permissions/tablet_core_hardware.xml \
    frameworks/base/data/etc/android.hardware.wifi.xml:system/etc/permissions/android.hardware.wifi.xml \
    frameworks/base/data/etc/android.hardware.wifi.direct.xml:system/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/base/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:system/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml \
    frameworks/base/data/etc/android.hardware.usb.accessory.xml:system/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/base/data/etc/android.hardware.usb.host.xml:system/etc/permissions/android.hardware.usb.host.xml \
    frameworks/base/data/etc/android.hardware.sensor.accelerometer.xml:system/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/base/data/etc/android.hardware.sensor.compass.xml:system/etc/permissions/android.hardware.sensor.compass.xml \
    frameworks/base/data/etc/android.hardware.sensor.gyroscope.xml:system/etc/permissions/android.hardware.sensor.gyroscope.xml \
    frameworks/base/data/etc/android.hardware.sensor.light.xml:system/etc/permissions/android.hardware.sensor.light.xml

# Display / dalvik
PRODUCT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=320 \
    hwui.render_dirty_regions=false \
    keyguard.no_require_sim=true

# GLES version: 1.0 for software GLES (libagl), 2.0 with the Mali blob
# (ICS knows nothing past 2.0). CHAGALLLTE_USE_MALI: see BoardConfig.mk.
CHAGALLLTE_USE_MALI ?= true
ifeq ($(CHAGALLLTE_USE_MALI),true)
PRODUCT_PROPERTY_OVERRIDES += ro.opengles.version=131072 debug.sf.hw=1
else
PRODUCT_PROPERTY_OVERRIDES += ro.opengles.version=65536 debug.sf.hw=0
endif

# Native landscape only: rotated layers can't go to the FIMD windows and
# software GLES can't rotate 2560x1600 fast enough
PRODUCT_PROPERTY_OVERRIDES += ro.wm.fixed_rotation=0

# USB: adb on by default for bring-up (post_process_props appends ",adb"
# because ro.debuggable=1; insecure adbd via ro.secure=0)
PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    persist.sys.usb.config=mtp \
    ro.secure=0 \
    ro.adb.secure=0 \
    ro.debuggable=1

# Dalvik heap for 2560x1600 (bitmaps live in the Java heap; the ICS tablet
# defaults, 48m growth limit, OOM launchers on full-screen bitmaps).
# KitKat's xhdpi-2048 values.
PRODUCT_PROPERTY_OVERRIDES += \
    dalvik.vm.heapstartsize=16m \
    dalvik.vm.heapgrowthlimit=192m \
    dalvik.vm.heapsize=512m

# Sensors: KK HAL blob (needs only the FORTIFY entry points added to bionic)
PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/lib/hw/sensors.universal5420.so:system/lib/hw/sensors.universal5420.so \
    vendor/samsung/chagalllte/proprietary/lib/libak09911c.so:system/lib/libak09911c.so

# Bluetooth (BlueZ)
PRODUCT_PACKAGES += \
    brcm_patchram_plus \
    hciconfig \
    hcitool

# Camera (KK HAL1 blob) and the slsi libraries it links against
PRODUCT_PACKAGES += \
    libcsc \
    libhwjpeg \
    libion_exynos

PRODUCT_COPY_FILES += \
    $(foreach f,hw/camera.universal5420.so libexynoscamera.so libvdis.so \
        libsecnativefeature.so libliveframework.so libarcsoft_nighthawk.so,\
        vendor/samsung/chagalllte/proprietary/lib/$(f):system/lib/$(f)) \
    frameworks/base/data/etc/android.hardware.camera.xml:system/etc/permissions/android.hardware.camera.xml \
    frameworks/base/data/etc/android.hardware.camera.front.xml:system/etc/permissions/android.hardware.camera.front.xml \
    frameworks/base/data/etc/android.hardware.camera.autofocus.xml:system/etc/permissions/android.hardware.camera.autofocus.xml

# RIL: XMM7260 via the KK libsec-ril blob, CM11 Samsung libril, rild
PRODUCT_PACKAGES += \
    libril \
    librilutils \
    rild \
    libsecril-client \
    libsecril-client-sap

PRODUCT_COPY_FILES += \
    vendor/samsung/chagalllte/proprietary/lib/libsec-ril.so:system/lib/libsec-ril.so \
    vendor/samsung/chagalllte/proprietary/sbin/cbd:root/sbin/cbd \
    $(LOCAL_PATH)/rootdir-ics/init.baseband.rc:root/init.baseband.rc \
    frameworks/base/data/etc/android.hardware.telephony.gsm.xml:system/etc/permissions/android.hardware.telephony.gsm.xml

# OpenSSL 3.5 (TLS 1.3) for the Java SSL stack; the system OpenSSL 1.0.1
# stays for everything else and the blobs
PRODUCT_PACKAGES += \
    libcrypto3 \
    libssl3

# GPS: KitKat gpsd/HAL blobs; the GPS JNI uses the device gps.h
# (BOARD_GPS_HEADER_PATH) for Samsung's GpsSvInfo layout
# (gpsd, gps.default, gps.xml/gps.conf: see the curated blob list below)
PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/android.hardware.location.gps.xml:system/etc/permissions/android.hardware.location.gps.xml

# Off-mode charging: the AOSP charger and its images (init.universal5420.rc)
PRODUCT_PACKAGES += \
    charger \
    charger_res_images

# Exynos MFC OMX, built from hardware/samsung_slsi/openmax (VP8 is left to
# ICS's software decoder), and the stagefright plugin that loads it
PRODUCT_PACKAGES += \
    libstagefrighthw \
    libExynosOMX_Core \
    libOMX.Exynos.AVC.Decoder \
    libOMX.Exynos.MPEG4.Decoder \
    libOMX.Exynos.AVC.Encoder \
    libOMX.Exynos.MPEG4.Encoder \
    libExynosOMX_Resourcemanager

# KitKat blobs not covered above (curated from chagalllte-vendor-blobs.mk:
# not its drmserver, Widevine/HDCP, MobiCore or the ArcSoft camera-app libs)
PRODUCT_COPY_FILES += \
    $(VENDOR_PATH)/bin/gpsd:system/bin/gpsd \
    $(VENDOR_PATH)/lib/hw/gps.default.so:system/lib/hw/gps.default.so \
    $(VENDOR_PATH)/etc/gps.conf:system/etc/gps.conf \
    $(VENDOR_PATH)/etc/gps.xml:system/etc/gps.xml \
    $(VENDOR_PATH)/usr/idc/Synaptics_HID_TouchPad.idc:system/usr/idc/Synaptics_HID_TouchPad.idc \
    $(VENDOR_PATH)/usr/keylayout/gpio-keys.kl:system/usr/keylayout/gpio-keys.kl


# Fingerprint: VFS61xx HAL + MobiCore t-base userspace (source built),
# Validity trustlets from the Marshmallow stock firmware (match the TEE),
# framework FingerprintService
PRODUCT_PACKAGES += \
    fingerprint.universal5420 \
    mcDriverDaemon \
    libMcClient \
    libMcRegistry \
    fptest

PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/android.hardware.fingerprint.xml:system/etc/permissions/android.hardware.fingerprint.xml \
    vendor/samsung/chagalllte/proprietary/app/FFFFFFFF000000000000000000000001.drbin:system/app/FFFFFFFF000000000000000000000001.drbin \
    $(foreach f,ffffffff00000000000000000000000e ffffffffd0000000000000000000000a ffffffffd0000000000000000000000e,\
        vendor/samsung/chagalllte/proprietary/app/mcRegistry/$(f).tlbin:system/app/mcRegistry/$(f).tlbin)

# Consumer IR (iCE40 FPGA IR blaster): HAL + framework ConsumerIrService
PRODUCT_PACKAGES += \
    consumerir.universal5420

PRODUCT_COPY_FILES += \
    frameworks/base/data/etc/android.hardware.consumerir.xml:system/etc/permissions/android.hardware.consumerir.xml

