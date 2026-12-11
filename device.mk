LOCAL_PATH := device/samsung/chagalllte

DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/init.rc:root/init.rc \
    $(LOCAL_PATH)/rootdir/init.universal5420.rc:root/init.universal5420.rc \
    $(LOCAL_PATH)/rootdir/ueventd.universal5420.rc:root/ueventd.universal5420.rc \
    $(LOCAL_PATH)/prebuilt/zImage:kernel

PRODUCT_PROPERTY_OVERRIDES += \
    ro.sf.lcd_density=320 \
    dalvik.vm.heapsize=64m \
    wifi.interface=wlan0 \
    ro.secure=0 \
    persist.service.adb.enable=1

PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.secure=0 \
    ro.debuggable=1 \
    persist.service.adb.enable=1

PRODUCT_LOCALES += xhdpi hdpi

$(call inherit-product, build/target/product/full_base.mk)
