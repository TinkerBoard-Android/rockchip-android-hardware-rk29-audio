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

/* FOR debug */
#define LOG_TAG "audio_control"

#define LOG_NDEBUG 0        /* ALOGV */
#define LOG_NIDEBUG 0       /* ALOGI */
#define LOG_NDDEBUG 0       /* ALOGD */


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <log/log.h>

#include "platform_control.h"
#include "audio_control.h"

/*
 *
 */
struct audio_control_device *adev;

/*
 *
 */
static int32_t adev_init_check(const struct audio_control_hw_device *dev)
{
    ALOGD("%s", __FUNCTION__);

    /* TODO */

    return 0;
}

static int32_t adev_get_dsp_version(char *version)
{
    ALOGD("%s", __FUNCTION__);

    if (!version)
        return -EINVAL;

    strncpy(version, "10.0.0.1", strlen("10.0.0.1"));

    return 0;
}

static int32_t adev_update_dsp_firmware(upgrade_callback_t cb)
{
    int32_t ret = 0;
    ALOGD("%s", __FUNCTION__);

    ret = platform_control_update_dsp_firmware(cb);
    return ret;
}

static int32_t adev_set_volume(AudioBus bus, int32_t level)
{
    int32_t ret = 0;
    ALOGD("%s", __FUNCTION__);

    ret = platform_control_set_volume(bus, level);
    return ret;
}

static int adev_get_volume(AudioBus bus, float *volume)
{
    ALOGD("%s", __FUNCTION__);

    /* TODO */

    return -ENOSYS;
}

static int adev_set_mute(AudioBus bus, bool mute)
{
    int32_t ret = 0;
    ALOGD("%s", __FUNCTION__);

    ret = platform_control_set_mute(bus, mute);
    return 0;
}

static int adev_get_mute(AudioBus bus, bool *mute)
{
    ALOGD("%s", __FUNCTION__);

    /* TODO */

    return -ENOSYS;
}

static int32_t adev_close(hw_device_t *device)
{

    platform_policy_deinit();

    if (adev) free(adev);

    return 0;
}

static int32_t adev_set_effect_mode(int32_t effect_mode)
{
    ALOGD("%s, effect_mode %d", __FUNCTION__, effect_mode);

    /* TODO */

    return 0;
}

static int32_t adev_set_effect_config(int32_t bass, int32_t mid, int32_t treble)
{
    ALOGD("%s, bass %d, mid %d, treble %d", __FUNCTION__, bass, mid, treble);

    /* TODO */

    return 0;
}

static int32_t adev_set_sound_balance(float horizontal, float vertical)
{
    ALOGD("%s, horizontal: %f vertical: %f", __FUNCTION__, horizontal, vertical);

    /* TODO */

    return 0;
}

static int32_t adev_set_parameters(struct audio_control_hw_device *dev, const char *kvpairs)
{
    ALOGD("%s: kvpairs: %s", __FUNCTION__, kvpairs);

    /* TODO */

    return 0;
}

static char *adev_get_parameters(const struct audio_control_hw_device *dev, const char *keys)
{
    ALOGD("%s", __func__);

    /* TODO */

    return strdup("");
}

static int32_t adev_open(const hw_module_t* module, const char* name,
                     hw_device_t** device)
{
    ALOGI(AUDIO_CONTROL_HAL_VERSION);

    adev = (struct audio_control_device *)calloc(1, sizeof(struct audio_control_device));
    if (!adev)
        return -ENOMEM;

    pthread_mutex_lock(&adev->lock);

    adev->device.common.tag = HARDWARE_DEVICE_TAG;
    adev->device.common.module = (struct hw_module_t *)module;
    adev->device.common.close = adev_close;

    adev->device.init_check = adev_init_check;
    adev->device.get_dsp_version = adev_get_dsp_version;
    adev->device.update_dsp_firmware = adev_update_dsp_firmware;

    adev->device.set_volume = adev_set_volume;
    adev->device.get_volume = adev_get_volume;
    adev->device.set_mute = adev_set_mute;
    adev->device.get_mute = adev_get_mute;

    adev->device.set_effect_mode = adev_set_effect_mode;
    adev->device.set_effect_config = adev_set_effect_config;
    adev->device.set_sound_balance = adev_set_sound_balance;
    adev->device.set_parameters = adev_set_parameters;
    adev->device.get_parameters = adev_get_parameters;

    *device = &adev->device.common;

    pthread_mutex_unlock(&adev->lock);

    platform_policy_init();

    return 0;
}

static struct hw_module_methods_t hal_module_methods = {
    .open = adev_open,
};

struct hw_module_t HAL_MODULE_INFO_SYM = {
    .tag = HARDWARE_MODULE_TAG,
    .module_api_version = AUDIO_CONTROL_MODULE_API_VERSION_0_1,
    .hal_api_version = HARDWARE_HAL_API_VERSION,
    .id = AUDIO_CONTROL_HARDWARE_MODULE_ID,
    .name = "audio control HW HAL",
    .author = "The Android Open Source Project",
    .methods = &hal_module_methods,
};
