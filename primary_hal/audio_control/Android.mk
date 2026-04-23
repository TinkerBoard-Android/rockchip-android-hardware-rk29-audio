# Copyright (C) 2023, Rockchip Electronics Co. Ltd. All rights reserved.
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

LOCAL_PATH := $(call my-dir)

# audiocontrol hal
include $(CLEAR_VARS)
LOCAL_MODULE := audiocontrol.$(TARGET_BOARD_HARDWARE)
LOCAL_PROPRIETARY_MODULE := true
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_RELATIVE_PATH := hw

LOCAL_SRC_FILES := $(sort $(call all-c-files-under))
#
# It is easier to exclude the ones we don't want...
#
#LOCAL_SRC_FILES := $(filter-out src/platform_control.c, $(LOCAL_SRC_FILES))
#LOCAL_SRC_FILES := $(filter-out src/platform_policy.c, $(LOCAL_SRC_FILES))
#LOCAL_SRC_FILES := $(filter-out src/platform_upgrade.c, $(LOCAL_SRC_FILES))
#LOCAL_SRC_FILES := $(filter-out src/platform_spi2apb.c, $(LOCAL_SRC_FILES))

LOCAL_C_INCLUDES += \
    $(LOCAL_PATH)/inc \
    $(LOCAL_PATH)/config \

LOCAL_HEADER_LIBRARIES += libhardware_headers
LOCAL_CFLAGS := -Wno-unused-parameter

#
# board info
#
ifeq ($(strip $(TARGET_BOARD_PLATFORM)),rk3588)
    LOCAL_CFLAGS += -DBOARD_RK3588
endif
ifeq ($(strip $(TARGET_BOARD_PLATFORM)),rk3576)
    LOCAL_CFLAGS += -DBOARD_RK3576
endif

LOCAL_SHARED_LIBRARIES := \
            liblog \
            libcutils

LOCAL_LDLIBS := -lcrypto
LOCAL_MODULE_TAGS := optional
include $(BUILD_SHARED_LIBRARY)
