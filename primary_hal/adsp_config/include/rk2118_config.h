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


typedef enum
{
    DSP_CONFIG_MODULE_VOLUME = 1,
    DSP_CONFIG_MODULE_MUTE,

    DSP_CONFIG_MODULE_NB,
} DSP_CONFIG_MODULE_TYPE;

struct config_control
{
    unsigned short module_type;

    unsigned short module_id;
    unsigned short parameter_id;
    unsigned short length;
    unsigned char data[24];
};

struct audio_bus_ctls
{
    const char *bus_name;
    struct config_control *controls;
    const unsigned controls_count;
};

struct config_control rk2118_speaker_media_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 20,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 10,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_nav_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 21,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 11,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_voice_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 22,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 12,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_phone_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 23,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 13,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_notif_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 24,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 14,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_zone_1_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 25,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 15,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_zone_2_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 26,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 16,
        .parameter_id = 0,
        .length = 4,
    },
};

struct config_control rk2118_speaker_zone_3_controls[] = {
    {
        .module_type = DSP_CONFIG_MODULE_VOLUME,

        .module_id = 27,
        .parameter_id = 0,
        .length = 4,
    },
    {
        .module_type = DSP_CONFIG_MODULE_MUTE,

        .module_id = 17,
        .parameter_id = 0,
        .length = 4,
    },
};

struct audio_bus_ctls bus_table[] = {
    {
        .bus_name = BUS_NAME_MEDIA,
        .controls = rk2118_speaker_media_controls,
        .controls_count = sizeof(rk2118_speaker_media_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_NAVIGATION,
        .controls = rk2118_speaker_nav_controls,
        .controls_count = sizeof(rk2118_speaker_nav_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_VOICE,
        .controls = rk2118_speaker_voice_controls,
        .controls_count = sizeof(rk2118_speaker_voice_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_PHONE,
        .controls = rk2118_speaker_phone_controls,
        .controls_count = sizeof(rk2118_speaker_phone_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_SYS_NOTIFICATION,
        .controls = rk2118_speaker_notif_controls,
        .controls_count = sizeof(rk2118_speaker_notif_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_ZONE_1,
        .controls = rk2118_speaker_zone_1_controls,
        .controls_count = sizeof(rk2118_speaker_zone_1_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_ZONE_2,
        .controls = rk2118_speaker_zone_2_controls,
        .controls_count = sizeof(rk2118_speaker_zone_2_controls) / sizeof(struct config_control),
    },
    {
        .bus_name = BUS_NAME_ZONE_3,
        .controls = rk2118_speaker_zone_3_controls,
        .controls_count = sizeof(rk2118_speaker_zone_3_controls) / sizeof(struct config_control),
    },
};

#endif // _RK2118_CONFIG_H_