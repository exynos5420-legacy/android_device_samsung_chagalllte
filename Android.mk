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

LOCAL_PATH := $(call my-dir)

ifeq ($(TARGET_DEVICE),chagalllte)

# CM9: only the modules that have been ported to the ICS APIs.
# The remaining CM11 directories (audio, camera, cmhw, consumerir, power,
# ril, sepolicy, rootdir) are kept for reference but not built.
include $(LOCAL_PATH)/liblights/Android.mk
include device/samsung/chagalllte/audio-ics/Android.mk
include device/samsung/chagalllte/mali/Android.mk
include device/samsung/chagalllte/fingerprint/Android.mk
include device/samsung/chagalllte/consumerir/Android.mk

endif
