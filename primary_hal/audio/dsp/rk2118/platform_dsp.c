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
#define LOG_TAG "dsp_control"

#define LOG_NDEBUG 0        /* ALOGV */
#define LOG_NIDEBUG 0       /* ALOGI */
#define LOG_NDDEBUG 0       /* ALOGD */

#include <string.h>
#include <sys/ioctl.h>
#include <log/log.h>

#include "platform_dsp.h"

static int32_t w_ipc_hd = -1;

static int32_t platform_control_send_fifo(uint8_t *tx_buffer, int32_t length)
{

    if (w_ipc_hd <= 0)
    {
        w_ipc_hd = open(FIFO_NAME, O_WRONLY | O_NONBLOCK);
        if (w_ipc_hd < 0)
        {
            ALOGE("failed open write fifo: %s", strerror(errno));
            return w_ipc_hd;
        }
    }

    return write(w_ipc_hd, (void *)tx_buffer, length);
}

static int platform_control_get_audioBus_vol_id(const char *addr)
{
    if (strcmp(addr, BUS_NAME_MEDIA) == 0)
        return AudioBus_Vol_Media_Bus;
    else if (strcmp(addr, BUS_NAME_NAVIGATION) == 0)
        return AudioBus_Vol_Nav_Bus;
    else if (strcmp(addr, BUS_NAME_VOICE) == 0)
        return AudioBus_Vol_Call_Bus;
    else if (strcmp(addr, BUS_NAME_RING) == 0)
        return AudioBus_Vol_Call_Bus;
    else if (strcmp(addr, BUS_NAME_PHONE) == 0)
        return AudioBus_Vol_Call_Bus;
    else if (strcmp(addr, BUS_NAME_SYS_NOTIFICATION) == 0)
        return AudioBus_Vol_Nav_Bus;

    else if (strcmp(addr, BUS_NAME_ZONE_1) == 0)
        return AudioBus_Vol_Zone_1_Bus;
    else if (strcmp(addr, BUS_NAME_ZONE_2) == 0)
        return AudioBus_Vol_Zone_2_Bus;
    else if (strcmp(addr, BUS_NAME_ZONE_3) == 0)
        return AudioBus_Vol_Zone_3_Bus;
    else
        return AudioBus_Vol_Media_Bus;

}

static int platform_control_get_audioBus_mute_id(const char *addr)
{
    if (strcmp(addr, BUS_NAME_MEDIA) == 0)
        return AudioBus_Mute_Media_Bus;
    else if (strcmp(addr, BUS_NAME_NAVIGATION) == 0)
        return AudioBus_Mute_Nav_Bus;
    else if (strcmp(addr, BUS_NAME_VOICE) == 0)
        return AudioBus_Mute_Call_Bus;
    else if (strcmp(addr, BUS_NAME_RING) == 0)
        return AudioBus_Mute_Call_Bus;
    else if (strcmp(addr, BUS_NAME_PHONE) == 0)
        return AudioBus_Mute_Call_Bus;
    else if (strcmp(addr, BUS_NAME_SYS_NOTIFICATION) == 0)
        return AudioBus_Mute_Nav_Bus;

    else if (strcmp(addr, BUS_NAME_ZONE_1) == 0)
        return AudioBus_Mute_Zone_1_Bus;
    else if (strcmp(addr, BUS_NAME_ZONE_2) == 0)
        return AudioBus_Mute_Zone_2_Bus;
    else if (strcmp(addr, BUS_NAME_ZONE_3) == 0)
        return AudioBus_Mute_Zone_3_Bus;
    else
        return AudioBus_Mute_Media_Bus;

}

int32_t platform_hardware_set_mute(struct audio_device *adev, const char *addr, int isMute)
{
    AudioBus_Mute unite_id;
    rkstudio_rpc_packet packet = {0};

    unite_id = platform_control_get_audioBus_mute_id(addr);

    packet.command = CMD_AUDIO_RPC_WRITE;
    packet.reserved = 0x00;

    packet.scene_id = Scene_ID_AudioBus_Mute;
    packet.unite_id = unite_id;
    packet.params_num = 1;
    packet.params_data[0] = isMute;

    ALOGI("%s() update %s mute to %d", __func__, addr, isMute);
    platform_control_send_fifo((uint8_t *)&packet, sizeof(rkstudio_rpc_packet));
    return 0;
}

int32_t platform_hardware_set_volume(struct audio_device *adev, const char *addr, int level)
{
    AudioBus_Vol unite_id;
    rkstudio_rpc_packet packet = {0};

    unite_id = platform_control_get_audioBus_vol_id(addr);

    packet.command = CMD_AUDIO_RPC_WRITE;
    packet.reserved = 0x00;

    packet.scene_id = Scene_ID_AudioBus_Vol;
    packet.unite_id = unite_id;
    packet.params_num = 1;
    packet.params_data[0] = level;

    ALOGI("%s() update %s volume to %d", __func__, addr, level);
    platform_control_send_fifo((uint8_t *)&packet, sizeof(rkstudio_rpc_packet));
    return 0;
}
