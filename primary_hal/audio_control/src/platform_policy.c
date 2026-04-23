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
#define LOG_TAG "dsp_policy"

#define LOG_NDEBUG 0        /* ALOGV */
#define LOG_NIDEBUG 0       /* ALOGI */
#define LOG_NDDEBUG 0       /* ALOGD */

#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <log/log.h>

#include "platform_spi2apb.h"
#include "platform_upgrade.h"
#include "platform_policy.h"

/*
 *
 */
static int32_t r_ipc_hd = -1;

/*
 *
 */
static int32_t platform_policy_dump_hex(char *data, int32_t length)
{
    char *hex;

    if (length <= 0)
        return -1;

    hex = (char *)malloc(length * 3 + 1); // "%02x %02x %02x \d"
    if (hex == NULL)
        return -1;

    for (int32_t i = 0; i < length; i++)
        snprintf((char *)hex + (i * 3), 4, "%02x ", data[i]);

    ALOGD("%s\n", hex);

    free(hex);
    return 0;
}

#if 0
static int32_t platform_policy_send_fifo(uint8_t *tx_buffer, int32_t length)
{
    int ret = 0;

    if (!adsp_ctl)
        return -EINVAL;

    if (adsp_ctl->w_ipc_hd <= 0)
    {
        adsp_ctl->w_ipc_hd = open(FIFO_NAME, O_WRONLY | O_NONBLOCK);
        if (adsp_ctl->w_ipc_hd < 0)
        {
            ALOGE("failed open write fifo: %s", strerror(errno));
            return adsp_ctl->w_ipc_hd;
        }
    }

    ret = write(adsp_ctl->w_ipc_hd, (void *)tx_buffer, length);
    return ret;
}
#endif

static int32_t platform_policy_recv_fifo(uint8_t *rx_buffer, int32_t length)
{

    if (r_ipc_hd <= 0)
    {
        r_ipc_hd = open(FIFO_NAME, O_RDONLY);
        if (r_ipc_hd < 0)
        {
            ALOGE("failed open read fifo: %s", strerror(errno));
            return r_ipc_hd;
        }
    }

    return read(r_ipc_hd, (void *)rx_buffer, length);
}

static int32_t platform_policy_subpackage_playload(
                                        unsigned char *payload,
                                        rkstudio_rpc_packet *data,
                                        int data_size)
{
    int32_t i, j;
    int32_t cnt = 0;

    for (i = 0; i < data_size; i++)
    {
        // subpacked header
        payload[cnt + 0] = data[i].command;
        payload[cnt + 1] = data[i].reserved;

        payload[cnt + 2] = (unsigned char)(data[i].scene_id) & 0xff;
        payload[cnt + 3] = (unsigned char)(data[i].scene_id >> 8) & 0xff;

        payload[cnt + 4] = (unsigned char)(data[i].unite_id) & 0xff;
        payload[cnt + 5] = (unsigned char)(data[i].unite_id >> 8) & 0xff;

        payload[cnt + 6] = (unsigned char)(data[i].params_num) & 0xff;
        payload[cnt + 7] = (unsigned char)(data[i].params_num >> 8) & 0xff;

        for (j = 0; j < data[i].params_num; j++)
        {
            memcpy(&payload[cnt + 8], data[i].params_data, data[i].params_num * 4);
        }

        cnt += (SUBPACKET_HEADER_SIZE + data[i].params_num * 4);
    }

    return cnt;
}

static int32_t platform_policy_package_playload(
                                            unsigned char *payload,
                                            rkstudio_rpc_packet *packet,
                                            int32_t count)
{
    int32_t length = 0;

    length = platform_policy_subpackage_playload(
                                    (payload + PACKET_HEADER_SIZE),
                                    packet, count);

    // packed header
    payload[0] = (unsigned char)RK_DSP_CORE_ID_DSP0;    // 0x80
    payload[1] = (unsigned char)count;                  // packet count
    payload[2] = (unsigned char)(length) & 0xff;        // data length
    payload[3] = (unsigned char)(length >> 8) & 0xff;

    return (length + PACKET_HEADER_SIZE);
}

static void* platform_policy_transmit_thread(void *arg)
{
    int32_t ret = 0, length = 0;
    //int32_t respone_timeout = 5;
    rkstudio_rpc_packet packet;
    unsigned char request_buffer[SPI2APB_BUFFER_SIZE] = {0};
    //unsigned char respond_buffer[SPI2APB_BUFFER_SIZE] = {0};

    while (true)
    {
        length = platform_policy_recv_fifo((uint8_t *)&packet, sizeof(rkstudio_rpc_packet));
        if (ret < 0)
        {
            ALOGE("read fifo failed, retry read\n");
            continue;
        }

        platform_policy_dump_hex((char *)&packet, sizeof(rkstudio_rpc_packet));

        if (packet.reserved == RK_DSP_CMD_FLASH_CMD)
        {
            /* DSP OTA upgrade */
            platform_upgrade_process();
        }
        else
        {
            /* DSP module control */
            length = platform_policy_package_playload(request_buffer, &packet, 1);
            ret = platform_spi2apb_write(request_buffer, length);

            if (ret == 0)
            {
                ALOGD("message send success\n");
#if 0
               do
               {
                 usleep(10 * 1000);  // 10ms
                 respone_timeout --;

                 ret = platform_spi2apb_read(respond_buffer, SPI2APB_BUFFER_SIZE);
                 if (ret == 0)
                 {
                    if (respond_buffer[0] == 0x80 &&
                        respond_buffer[1] == 0x00 &&
                        respond_buffer[2] == 0xc0)
                    {
                        break;
                    }
                 }

               } while (respone_timeout >= 0);
               respone_timeout  = 5;
#endif
            }
            else
            {
                ALOGE("message send failed\n");
            }
        }

    }

    return NULL;
}

static int32_t platform_policy_init_fifo()
{

    if (access(FIFO_NAME, F_OK) == 0) {
         ALOGD("create fifo exit");
        if (unlink(FIFO_NAME)  != 0) {
            ALOGE("failed to delete existing fifo file");
            return -EPERM;
        }
        ALOGD("existing fifo deleted success");
    }

    if (mkfifo(FIFO_NAME, S_IFIFO | 0666) != 0) {
        ALOGE("failed create fifo: %s", strerror(errno));
        return -ENOENT;
    }

    return 0;
} 

int32_t platform_policy_init(void)
{
    int32_t ret = 0;
    pthread_t thread_id;

    ALOGD(ADSP_HAL_VERSION);

    ret = platform_spi2apb_init();
    if (ret < 0)
    {
        ALOGE("init spi device failed\n");
        goto ERR;
    }

    ret = platform_policy_init_fifo();
    if (ret < 0)
    {
        ALOGE("init fifo failed\n");
        goto ERR;
    }

    ret = pthread_create(&thread_id, NULL, platform_policy_transmit_thread, NULL);
    if (ret != 0)
        goto ERR;


    return 0;
ERR:
    platform_policy_deinit();

    return ret;
}

int32_t platform_policy_deinit(void)
{
    int32_t ret = 0;

    /* TODO */

    return ret;
}
