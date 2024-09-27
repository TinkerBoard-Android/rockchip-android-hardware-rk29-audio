/*
 * Copyright (C) 2023 The Android Open Source Project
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

#define LOG_TAG "adsp_spi"
#define LOG_NDEBUG 0
#define LOG_NDDEBUG 0
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <utils/Log.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/spi/spidev.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <grp.h>

#include "../include/platform_adsp_spi.h"
#include "../include/rk2118_config.h"

#define FIFO_NAME "/data/vendor/audio/spi_fifo"

#define AUDIO_MAX_INDEX         (38)
#define AUDIO_MAX_VOLUME_TABLE  (100)

struct audio_adsp_demo *ademo;

int dump_hex(unsigned char *data, unsigned int length)
{
    unsigned int i;
    unsigned char *hex;

    if (length <= 0)
        return -1;

    hex = (unsigned char *)malloc(length * 3 + 1); // "%02x %02x %02x \d"
    if (hex == NULL)
        return -1;

    for (i = 0; i < length; i++)
    {
        snprintf((char *)hex + (i * 3), 4, "%02x ", data[i]);
    }

    ALOGD("%s\n", hex);
    free(hex);

    return 0;
}

static int platform_adsp_deinit(struct audio_adsp_demo *demo)
{

    if (demo)
    {
        if (demo->spi_hd != -1)
        {
            close(demo->spi_hd);
            demo->spi_hd = -1;
        }

        if (demo->w_ipc_hd != -1)
        {
            close(demo->w_ipc_hd);
            demo->w_ipc_hd = -1;
        }

        if (demo->r_ipc_hd != -1)
        {
            close(demo->r_ipc_hd);
            demo->r_ipc_hd = -1;
        }

        free(demo);
    }

    return 0;
}

static int platform_adsp_send_fifo(struct rkstudio_rpc_packet *packet)
{
    int ret = 0;

    if (!ademo)
        return -EINVAL;

    if (ademo->w_ipc_hd <= 0)
    {
        ademo->w_ipc_hd = open(FIFO_NAME, O_WRONLY | O_NONBLOCK);
        if (ademo->w_ipc_hd < 0)
        {
            ALOGE("failed open write fifo: %s", strerror(errno));
            return ademo->w_ipc_hd;
        }
    }

    ret = write(ademo->w_ipc_hd,
            (void *) packet,
            sizeof(struct rkstudio_rpc_packet));

    return 0;
}

static int platform_adsp_recv_fifo(struct rkstudio_rpc_packet *packet)
{
    int ret = 0;

    if (!ademo)
        return -EINVAL;

    if (ademo->r_ipc_hd <= 0)
    {
        ademo->r_ipc_hd = open(FIFO_NAME, O_RDONLY);
        if (ademo->r_ipc_hd < 0)
        {
            ALOGE("failed open read fifo: %s", strerror(errno));
            return ademo->r_ipc_hd;
        }
    }

    ret = read(ademo->r_ipc_hd,
            (void *) packet,
            sizeof(struct rkstudio_rpc_packet));

    return ret;
}

static int platform_adsp_get_audioBus_vol_id(const char *addr)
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

static int platform_adsp_get_audioBus_mute_id(const char *addr)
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

static int platform_adsp_subpackage_playload(
                                        unsigned char *payload,
                                        struct rkstudio_rpc_packet *data,
                                        int data_size)
{
    unsigned int i, j;
    unsigned int cnt = 0;

    for (i = 0; i < data_size; i++)
    {
        // subpacked header
        payload[cnt + 0] = data[i].cmd;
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

static int platform_adsp_package_playload(
                                    unsigned char *payload,
                                    struct rkstudio_rpc_packet *data,
                                    int packet_cnt)
{
    unsigned int length = 0;

    length = platform_adsp_subpackage_playload(
                                    (payload + PACKET_HEADER_SIZE),
                                    data, packet_cnt);

    // packed header
    payload[0] = (unsigned char)RK_DSP_CORE_ID_DSP0;    // 0x80
    payload[1] = (unsigned char)packet_cnt;             // packet count
    payload[2] = (unsigned char)(length) & 0xff;        // data length
    payload[3] = (unsigned char)(length >> 8) & 0xff;

    return (length + PACKET_HEADER_SIZE);
}

static int platform_adsp_spi2apb_protocol_header(
                                        unsigned int proto_type,
                                        unsigned char *payload,
                                        int payload_size,
                                        int total_size)
{
    int header_size = 0;
    unsigned int addr;
    unsigned int read_begin = 0x000000AA;

    switch (proto_type)
    {
        case SPI2APB_CMD_READ:
        {
            addr = SPI2APB_SRAM_RX_BASE;
            header_size = 16;
        } break;

        case SPI2APB_CMD_WRITE:
        {
            addr = SPI2APB_SRAM_TX_BASE;
            header_size = 8;
        } break;

        default:
            break;
    }

    if (payload_size + header_size > total_size)
    {
        ALOGE("Insufficient length!");
        return -EINVAL;
    }

    memcpy(payload + header_size, payload, payload_size);

    // spi2apb cmd
    payload[3] = (unsigned char)(proto_type >> 24) & 0xFF;
    payload[2] = (unsigned char)(proto_type >> 16) & 0xFF;
    payload[1] = (unsigned char)(proto_type >> 8) & 0xFF;
    payload[0] = (unsigned char)(proto_type) & 0xFF;

    if (header_size >= 8)
    {
        // spi2apb addr
        payload[7] = (unsigned char)(addr >> 24) & 0xFF;
        payload[6] = (unsigned char)(addr >> 16) & 0xFF;
        payload[5] = (unsigned char)(addr >> 8) & 0xFF;
        payload[4] = (unsigned char)(addr) & 0xFF;
    }

    if (header_size >= 16)
    {
        // dummy
        payload[11] = 0x00;
        payload[10] = 0x00;
        payload[9] = 0x00;
        payload[8] = 0x00;
        // read-begin
        payload[15] = (unsigned char)(read_begin >> 24) & 0xFF;
        payload[14] = (unsigned char)(read_begin >> 16) & 0xFF;
        payload[13] = (unsigned char)(read_begin >> 8) & 0xFF;
        payload[12] = (unsigned char)(read_begin) & 0xFF;
    }

    return payload_size + header_size;
}

 static int platform_adsp_spi2apb_transfer(
                                        int spi_fd,
                                        unsigned int request_size,
                                        unsigned char *request,
                                        unsigned int reply_size,
                                        unsigned char *reply)
{
    unsigned int ret;
    struct spi_ioc_transfer tr;

    tr.tx_buf = (unsigned long)request;
    tr.rx_buf = (unsigned long)reply;
    tr.len = request_size;

    ret = ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 0) {

        ALOGE("transmitting spi data failed, ret: %d", ret);
        return ret;
    }

    return 0;
}

static int platform_adsp_find_spi(char *dev_path)
{
    struct stat statbuf;
    int dev = 4, subdev = 2;

    if (!dev_path)
        return -EINVAL;

    for (int i = 0; i < dev; i++)
    {
        for (int j = 0; j < subdev; j++)
        {
            sprintf(dev_path, "/dev/spidev%d.%d", i, j);
            if (stat(dev_path, &statbuf) == -1) {
                ALOGE("path: %s, err: %d", dev_path, errno);
                continue;
            }

            struct group *grp = getgrgid(statbuf.st_gid);
            if (grp) {
                if (strcmp("audioserver", grp->gr_name) == 0)
                {
                    return 0;
                }
            } else {
                ALOGE("path: %s, con't find group", dev_path);
            }
        }
    }

    ALOGE("con't find spi device for audio");
    return -ENODEV;
}

static int platform_adsp_init_spi()
{
    int ret, spi_hd;
    char dev_path[30];

    ret = platform_adsp_find_spi(dev_path);
    if (ret)
        return ret;

    {
        int mode = SPI_MODE_0;
        int speed_hz = 5000000;
        int bits_per_word = 8;

        ALOGD("%s, open spi device: %s", __FUNCTION__, dev_path);
        spi_hd = open(dev_path, O_RDWR);
        if (spi_hd < 0) {
            ALOGE("Error opening SPI device, ret: %d", spi_hd);
            return -1;
        }

        if (ioctl(spi_hd, SPI_IOC_WR_MODE, &mode) < 0 ||
            ioctl(spi_hd, SPI_IOC_WR_BITS_PER_WORD, &bits_per_word) < 0 ||
            ioctl(spi_hd, SPI_IOC_WR_MAX_SPEED_HZ, &speed_hz) < 0) {
            ALOGE("Error configuring SPI device");
            close(spi_hd);
            return -1;
        }

        ALOGD("%s, spi device open success", __FUNCTION__);
    }

    return spi_hd;
}

static int platform_adsp_init_fifo(struct audio_adsp_demo *demo)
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

    ademo->r_ipc_hd = -1;
    ademo->w_ipc_hd = -1;

    return 0;
}

void* platform_adsp_thread(void* arg)
{
    int length, ret, retry = 0;
    int reply_size = 0;
    struct rkstudio_rpc_packet packet;
    unsigned char tx_buffer[SPI2APB_BUFFER_SIZE] = {0};
    unsigned char rx_buffer[SPI2APB_BUFFER_SIZE] = {0};

    while (true)
    {
        ret = platform_adsp_recv_fifo(&packet);
        if (ret < 0)
        {
            if (retry >= 5)
            {
                ALOGE("retry read fifo failed, quit adsp thread");
                break;
            }

            retry += 1;
            continue;
        }

        retry = 0;
        dump_hex((unsigned char *)&packet, sizeof(struct rkstudio_rpc_packet));
        length = platform_adsp_package_playload(tx_buffer, &packet, 1);
        length = platform_adsp_spi2apb_protocol_header(
                    SPI2APB_CMD_WRITE, tx_buffer, length, SPI2APB_BUFFER_SIZE);

        platform_adsp_spi2apb_transfer(ademo->spi_hd, length, tx_buffer, reply_size, rx_buffer);
    }

    if (ademo->r_ipc_hd != -1)
    {
        close(ademo->r_ipc_hd);
        ademo->r_ipc_hd = -1;
    }

    return NULL;
}


/*
 *  function: platform_adsp_set_Mute
 *
 */
int platform_adsp_set_Mute(struct audio_device *adev, const char *addr, int inMute)
{
    AudioBus_Mute unite_id;
    struct rkstudio_rpc_packet packet = {0};

    unite_id = platform_adsp_get_audioBus_mute_id(addr);

    packet.cmd = CMD_AUDIO_RPC_WRITE;
    packet.reserved = 0x00;

    packet.scene_id = Scene_ID_AudioBus_Mute;
    packet.unite_id = unite_id;
    packet.params_num = 1;
    packet.params_data[0] = inMute;

    ALOGD("%s, addr: %s, inMute: %d", __FUNCTION__, addr, inMute);
    platform_adsp_send_fifo(&packet);
    return 0;
}

/*
 *  function: platform_adsp_set_volume
 *
 */
int platform_adsp_set_volume(struct audio_device *adev, const char *addr, int level)
{
    AudioBus_Vol unite_id;
    struct rkstudio_rpc_packet packet = {0};

    unite_id = platform_adsp_get_audioBus_vol_id(addr);

    packet.cmd = CMD_AUDIO_RPC_WRITE;
    packet.reserved = 0x00;

    packet.scene_id = Scene_ID_AudioBus_Vol;
    packet.unite_id = unite_id;
    packet.params_num = 1;
    packet.params_data[0] = level;

    ALOGD("%s, addr: %s, level: %d", __FUNCTION__, addr, level);
    platform_adsp_send_fifo(&packet);
    return 0;
}


/*
 *  function: platform_adsp_init
 *
 */
int platform_adsp_init(struct audio_device *adev)
{
    int ret;
    pthread_t thread_id;

    ALOGD(ADSP_HAL_VERSION);

    ademo = calloc(1, sizeof(struct audio_adsp_demo));
    if (!ademo)
        return -ENOMEM;

    ademo->spi_hd = platform_adsp_init_spi();
    if (ademo->spi_hd < 0)
        goto ERR;

    ret = platform_adsp_init_fifo(ademo);
    if (ret < 0)
        goto ERR;

    ret = pthread_create(&thread_id, NULL, platform_adsp_thread, NULL);
    if (ret != 0)
        goto ERR;

    return 0;
ERR:

    platform_adsp_deinit(ademo);

    return 0;
}

/*
 *  function: platform_adsp_free
 *
 */
int platform_adsp_free(struct audio_device *adev)
{

    platform_adsp_deinit(ademo);
    return 0;
}

