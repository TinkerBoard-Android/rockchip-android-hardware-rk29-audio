/*
 * Copyright (C) 2024 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define LOG_TAG "dsp_hal_api"
#define LOG_NDEBUG 0

#include <errno.h>
#include <string.h>
#include <malloc.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <getopt.h>
#include <errno.h>
#include <unistd.h>
#include <math.h>

#include <utils/Log.h>
#include <cutils/properties.h>
#include <sys/system_properties.h>
#include <hardware/hardware.h>
#include "adsp_api.h"
#include "platform_adsp_spi.h"

#define MEDIA_VOL_MAX    39
#define MEDIA_VOL_MIN     0
#define TTS_CALL_VOL_MAX    10
#define TTS_CALL_VOL_MIN    0
#define BALANCE_FADER_OFFSET_VALUE    10
#define BMT_OFFSET_VALUE    10
#define BMT_VALUE_MAX    20
#define BMT_VALUE_MIN    0
#define GEQ_VALUE_MAX    14

#define CHIME_VOL_MAX     66
#define CHIME_VOL_MIN     0

dsp_volume_t dsp_volume;

static int dspdev_set_volume(const char *address, int32_t value) {
    int ret = 0;

    if (strcmp(address, BUS_NAME_MEDIA) == 0) {
        if(value <= MEDIA_VOL_MAX) {
            dsp_volume.media_vol = value;
            ret = platform_adsp_set_volume(NULL, address, value);
        }
    } else if (strcmp(address, BUS_NAME_VOICE) == 0) {
        if(value <= MEDIA_VOL_MAX) {
            dsp_volume.phone_vol = value;
            ret = platform_adsp_set_volume(NULL, address, value);
        }
    } else if (strcmp(address, BUS_NAME_NAVIGATION) == 0) {
        if(value <= MEDIA_VOL_MAX) {
            dsp_volume.navi_vol = value;
            ret = platform_adsp_set_volume(NULL, address, value);
        }
    } else if (strcmp(address, BUS_NAME_PHONE) == 0) {
        if(value <= TTS_CALL_VOL_MAX) {
            dsp_volume.phone_vol = value;
            ret = platform_adsp_set_volume(NULL, address, value);
        }
    } else if (strcmp(address, BUS_NAME_SYS_NOTIFICATION) == 0) {
        if(value <= MEDIA_VOL_MAX) {
            dsp_volume.sys_vol = value;
            ret = platform_adsp_set_volume(NULL, address, value);
        }
    }

    if(ret < 0) {
        ALOGE("set_volume failed! ret = %d", ret);
        return -1;
    }

    return 0;
}

static int32_t dspdev_get_volume(const char *address) {
    ALOGI("%s, dsp_audio_context %s", __func__, address);

    int value = 0;
    if (strcmp(address, BUS_NAME_MEDIA) == 0) {
        value = dsp_volume.media_vol;
    } else if (strcmp(address, BUS_NAME_NAVIGATION) == 0) {
        value = dsp_volume.navi_vol;
    } else if (strcmp(address, BUS_NAME_VOICE) == 0) {
        value = dsp_volume.voice_vol;
    } else if (strcmp(address, BUS_NAME_PHONE) == 0) {
        value = dsp_volume.phone_vol;
    } else if (strcmp(address, BUS_NAME_SYS_NOTIFICATION) == 0) {
        value = dsp_volume.sys_vol;
    }

    return value;
}



/* Close an opened dsp device instance */
static int dspdev_close(hw_device_t *device) {
    free(device);
    return 0;
}

static int dsp_init() {
    ALOGI("%s;", __func__);
    int ret = 0;

    ALOGD("dsp_init %d", ret);
    return 0;
}

static int dspdev_open(const hw_module_t* module, const char* name,
                     hw_device_t** device) {
    ALOGD("dspdev_open in");
    struct dsp_hw_device *dspdev;
    int ret;

    if (strcmp(name, DSP_HARDWARE_INTERFACE) != 0)
        return -EINVAL;

    dspdev = calloc(1, sizeof(struct dsp_hw_device));
    if (!dspdev)
        return -ENOMEM;

    dspdev->common.tag = HARDWARE_DEVICE_TAG;
    dspdev->common.version = DSP_DEVICE_API_VERSION_1_0;
    dspdev->common.module = (struct hw_module_t *) module;
    dspdev->common.close = dspdev_close;

    dspdev->setVolume = dspdev_set_volume;
    dspdev->getVolume = dspdev_get_volume;

    *device = (hw_device_t*) dspdev;

    ret = dsp_init();

    return 0;
}

static struct hw_module_methods_t dsp_module_methods = {
    .open = dspdev_open,
};

struct dsp_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = 1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = DSP_HARDWARE_MODULE_ID,
        .name = "Default DSP HAL",
        .author = "The Android Open Source Project",
        .methods = &dsp_module_methods,
    },

};
