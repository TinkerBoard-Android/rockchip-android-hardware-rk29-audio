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

#ifndef __PLATFORM_CONTROL_H__
#define __PLATFORM_CONTROL_H__

#include <stdint.h>
#include <errno.h>

#include "audio_hw.h"
#include "platform_policy.h"

#define FIFO_NAME "/data/vendor/audio/spi_fifo"

typedef enum
{
    AudioBus_Vol_Media_Bus = 0,
    AudioBus_Vol_Nav_Bus = 1,
    AudioBus_Vol_Sys_Bus = 2,
    AudioBus_Vol_Call_Bus = 3,
    AudioBus_Vol_Zone_1_Bus = 4,
    AudioBus_Vol_Zone_2_Bus = 5,
    AudioBus_Vol_Zone_3_Bus = 6,

    AudioBus_Vol_Max,
} AudioBus_Vol;

typedef enum
{
    AudioBus_Mute_Media_Bus = 0,
    AudioBus_Mute_Nav_Bus = 1,
    AudioBus_Mute_Sys_Bus = 2,
    AudioBus_Mute_Call_Bus = 3,
    AudioBus_Mute_Zone_1_Bus = 4,
    AudioBus_Mute_Zone_2_Bus = 5,
    AudioBus_Mute_Zone_3_Bus = 6,

    AudioBus_Mute_Max,
} AudioBus_Mute;

typedef enum
{
    Route_Paths_Media_Path = 0,
    Route_Paths_Nav_Path = 1,
    Route_Paths_Sys_Path = 2,
    Route_Paths_Call_Path = 3,

    Route_Paths_Max,
} Route_Paths;

/*
 *  RK2118M Scene ID
 */
typedef enum
{
    Scene_ID_Invalid = 0,

    Scene_ID_AudioBus_Vol = 1,
    Scene_ID_AudioBus_Mute = 2,
    Scene_ID_Mic_Mute = 3,
    Scene_ID_Route_Path = 4,
} Scene_ID;

int32_t platform_hardware_set_mute(struct audio_device *adev, const char *addr, int isMute);
int32_t platform_hardware_set_volume(struct audio_device *adev, const char *addr, int level);

#endif //__PLATFORM_CONTROL_H__