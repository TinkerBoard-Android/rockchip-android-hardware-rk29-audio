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

#ifndef __AUDIO_CONTROL_HW_H__
#define __AUDIO_CONTROL_HW_H__

#include <hardware/hardware.h>

#include "platform_policy.h"
#include "platform_control.h"

#define AUDIO_CONTROL_HAL_VERSION "Audio Control HAL Version: V1.0.0"

typedef const char* AudioBus;

/**
 * The id of this module
 */
#define AUDIO_CONTROL_HARDWARE_MODULE_ID "audiocontrol"

#define AUDIO_CONTROL_MODULE_API_VERSION_0_1 HARDWARE_MODULE_API_VERSION(0, 1)

struct audio_control_hw_device {
    /**
     * Common methods of the audio control device.  This *must* be the first member of audio_control_hw_device
     * as users of this structure will cast a hw_device_t to audio_hw_device pointer in contexts
     * where it's known the hw_device_t references an audio_hw_device.
     */
    struct hw_device_t common;

    /**
     * check to see if the audio control hardware interface has been initialized.
     * returns 0 on success, -ENODEV on failure.
     */
    int32_t (*init_check)(const struct audio_control_hw_device *dev);
    int32_t (*get_dsp_version)(char *version);
    int32_t (*update_dsp_firmware)(upgrade_callback_t cb);

    int32_t (*set_volume)(AudioBus bus, int32_t level);
    int32_t (*get_volume)(struct audio_control_hw_device *dev, float *volume);

    int32_t (*set_mute)(AudioBus bus, bool mute);
    int32_t (*get_mute)(struct audio_control_hw_device *dev, bool *mute);

    int32_t (*set_effect_mode)(int32_t effect_mode);
    int32_t (*set_effect_config)(int32_t bass, int32_t mid, int32_t treble);
    int32_t (*set_sound_balance)(float horizontal, float vertical);

    /* set/get global audio parameters */
    int32_t (*set_parameters)(struct audio_control_hw_device *dev, const char *kv_pairs);

    /*
     * Returns a pointer to a heap allocated string. The caller is responsible
     * for freeing the memory for it using free().
     */
    char * (*get_parameters)(const struct audio_control_hw_device *dev,
                             const char *keys);

};

struct audio_control_device {

    struct audio_control_hw_device device;
    pthread_mutex_t lock;
};

#endif // __AUDIO_CONTROL_HW_H__
