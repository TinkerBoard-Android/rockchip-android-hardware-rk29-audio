LOCAL_PATH:= $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := librkpreprocess
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_RELATIVE_PATH := soundfx
LOCAL_SRC_FILES := \
    algo.c \
    aloop.c \
    swloop.c \
    preprocess.c \
    profile.c
LOCAL_CFLAGS := -Wall -Werror -Wextra -Wno-unused-parameter
LOCAL_SHARED_LIBRARIES := libaudioutils liblog libutils libcutils libxml2 libtinyalsa_iec958 \
                          librkaudio_vqe librkaudio_common
LOCAL_HEADER_LIBRARIES := libaudioeffects libaudioutils_headers libhardware_headers
LOCAL_REQUIRED_MODULES := rkaudio_effect_preprocess.json
include $(BUILD_SHARED_LIBRARY)

include $(CLEAR_VARS)
LOCAL_MODULE := rkaudio_effect_preprocess.json
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE_CLASS := ETC
LOCAL_MODULE_PATH := $(TARGET_OUT_VENDOR_ETC)
LOCAL_SRC_FILES := rkaudio_effect_preprocess.json
include $(BUILD_PREBUILT)
