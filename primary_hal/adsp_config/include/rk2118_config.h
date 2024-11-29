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
 * @file rk2118_config.h
 * @brief
 * @author  RkAudio
 * @version 1.0.0
 * @date 2024-05-5
 */
#ifndef _RK2118_CONFIG_H_
#define _RK2118_CONFIG_H_

#define BUS_NAME_MEDIA              "bus0_media_out"
#define BUS_NAME_NAVIGATION         "bus1_navigation_out"
#define BUS_NAME_VOICE              "bus2_voice_command_out"
#define BUS_NAME_RING               "bus3_call_ring_out"
#define BUS_NAME_PHONE              "bus4_call_out"
#define BUS_NAME_SYS_NOTIFICATION   "bus6_notification_out"

#define BUS_NAME_ZONE_1             "bus100_audio_zone_1"
#define BUS_NAME_ZONE_2             "bus200_audio_zone_2"
#define BUS_NAME_ZONE_3             "bus300_audio_zone_3"

#define RK_DSP_CORE_ID_DSP0     (0x80)
#define RK_DSP_CORE_ID_DSP1     (0x81)
#define RK_DSP_CORE_ID_DSP2     (0x82)
#define RK_DSP_CMD_FLASH_CMD    (0x85)

#define CMD_AUDIO_MODULE_WRITE  (0x47)
#define CMD_AUDIO_MODULE_READ   (0x48)
#define CMD_AUDIO_RPC_WRITE     (0x49)
#define CMD_AUDIO_RPC_READ      (0x50)

#define CMD_AUDIO_RPC_ARGS_MAX  (0x20)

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


struct rkstudio_rpc_packet
{
    uint8_t cmd;
    uint8_t reserved;
    uint16_t scene_id;
    uint16_t unite_id;

    uint16_t params_num;
    uint32_t params_data[CMD_AUDIO_RPC_ARGS_MAX];
};


#endif // _RK2118_CONFIG_H_
