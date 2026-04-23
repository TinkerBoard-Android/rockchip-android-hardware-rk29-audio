/*
 * Copyright (C) 2012 The Android Open Source Project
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
/**
 * @file platform_rk2118.h
 * @brief
 * @author  RkAudio
 * @version 1.0.0
 * @date 2024-12-5
 */
#ifndef __PLATFORM_RK2118_H__
#define __PLATFORM_RK2118_H__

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

typedef enum
{
    Scene_ID_Invalid = 0,

    Scene_ID_AudioBus_Vol = 1,
    Scene_ID_AudioBus_Mute = 2,
    Scene_ID_Mic_Mute = 3,
    Scene_ID_Route_Path = 4,
} Scene_ID;

#endif //__PLATFORM_RK2118_H__