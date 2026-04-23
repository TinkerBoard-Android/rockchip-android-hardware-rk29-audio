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

#ifndef __PLATFORM_POLICY_H__
#define __PLATFORM_POLICY_H__

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#define ADSP_HAL_VERSION "Audio DSP HAL Version: V1.2.0"

#define FIFO_NAME "/data/vendor/audio/spi_fifo"

#define BUS_NAME_MEDIA              "bus0_media_out"
#define BUS_NAME_NAVIGATION         "bus1_navigation_out"
#define BUS_NAME_VOICE              "bus2_voice_command_out"
#define BUS_NAME_RING               "bus3_call_ring_out"
#define BUS_NAME_PHONE              "bus4_call_out"
#define BUS_NAME_SYS_NOTIFICATION   "bus6_notification_out"

#define BUS_NAME_ZONE_1             "bus100_audio_zone_1"
#define BUS_NAME_ZONE_2             "bus200_audio_zone_2"
#define BUS_NAME_ZONE_3             "bus300_audio_zone_3"

#define SPI2APB_BUFFER_SIZE     (256)

#define RK_DSP_CORE_ID_DSP0     (0x80)
#define RK_DSP_CORE_ID_DSP1     (0x81)
#define RK_DSP_CORE_ID_DSP2     (0x82)
#define RK_DSP_CMD_FLASH_CMD    (0x85)

#define CMD_AUDIO_MODULE_WRITE  (0x47)
#define CMD_AUDIO_MODULE_READ   (0x48)
#define CMD_AUDIO_RPC_WRITE     (0x49)
#define CMD_AUDIO_RPC_READ      (0x50)

#define CMD_AUDIO_RPC_ARGS_MAX  (0x20)

#define PACKET_HEADER_SIZE      (0x04)
#define SUBPACKET_HEADER_SIZE   (0x08)

typedef struct
{

    int32_t r_ipc_hd;
    int32_t w_ipc_hd;
} audio_dsp_ctl;

typedef struct
{
    uint8_t command;
    uint8_t reserved;
    uint16_t scene_id;
    uint16_t unite_id;

    uint16_t params_num;
    uint32_t params_data[CMD_AUDIO_RPC_ARGS_MAX];
} rkstudio_rpc_packet;

int32_t platform_policy_init(void);
int32_t platform_policy_deinit(void);

#endif //__PLATFORM_POLICY_H__

