# CM9 product for chagalllte (SM-T805)

# Release name
PRODUCT_RELEASE_NAME := GalaxyTabS105LTE

# Boot animation
TARGET_BOOTANIMATION_NAME := horizontal-1280x800

# Inherit device configuration
$(call inherit-product, device/samsung/chagalllte/full_chagalllte.mk)

# Inherit common CM stuff (no radio in phase 1)
$(call inherit-product, vendor/cm/config/common_full_tablet_wifionly.mk)

# LTE: APNs, SPN list, STK and SMS
$(call inherit-product, vendor/cm/config/gsm.mk)
PRODUCT_PACKAGES += Mms

PRODUCT_NAME := cm_chagalllte
PRODUCT_DEVICE := chagalllte
PRODUCT_BRAND := samsung
PRODUCT_MANUFACTURER := samsung
PRODUCT_MODEL := SM-T805

PRODUCT_BUILD_PROP_OVERRIDES += \
    PRODUCT_NAME=chagallltexx \
    TARGET_DEVICE=chagalllte \
    BUILD_FINGERPRINT="samsung/chagallltexx/chagalllte:4.0.4/IMM76D/cm9:userdebug/test-keys" \
    PRIVATE_BUILD_DESC="chagallltexx-userdebug 4.0.4 IMM76D cm9 test-keys"
