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

static int spi_fd = -1;
static int fifo_fd_read = -1;
static int fifo_fd_write = -1;

#define AUDIO_MAX_INDEX         (38)
#define AUDIO_MAX_VOLUME_TABLE  (100)

float g_volume_table[101] = {
    -80.0, -55.0, -53.0, -52.5, -52.0, -51.5, -51.0, -50.5, -50.0, -49.5,
    -49.0, -48.5, -48.0, -47.5, -47.0, -46.5, -46.0, -45.5, -45.0, -44.5,
    -44.0, -43.5, -43.0, -42.5, -42.0, -41.5, -41.0, -40.5, -40.0, -39.5,
    -39.0, -38.5, -38.0, -37.5, -37.0, -36.5, -36.0, -35.5, -35.0, -34.5,
    -34.0, -33.5, -33.0, -32.5, -32.0, -31.5, -31.0, -30.5, -30.0, -29.5,
    -29.0, -28.5, -28.0, -27.5, -27.0, -26.5, -26.0, -25.5, -25.0, -24.5,
    -24.0, -23.5, -23.0, -22.5, -22.0, -22.0, -22.0, -21.5, -21.0, -20.5,
    -20.5, -20.5, -20.0, -19.5, -19.0, -19.0, -19.0, -18.5, -18.0, -17.5,
    -17.5, -17.0, -16.5, -16.0, -16.0, -15.5, -15.0, -14.5, -14.5, -14.5,
    -13.5, -13.0, -13.0, -12.5, -12.0, -11.5, -11.0, -10.5, -10.0, -9.5,
    -9.0
};

//float g_volume_table[101] = {
//    -80.0, -55.0, -54.5, -54.0, -53.5, -53.0, -52.5, -52.0, -51.5, -51.0,
//    -50.5, -50.0, -49.5, -49.0, -48.5, -48.0, -47.5, -47.0, -46.5, -46.0,
//    -45.5, -45.0, -44.5, -44.0, -43.5, -43.0, -42.5, -42.0, -41.5, -41.0,
//    -40.5, -40.0, -39.5, -39.0, -38.5, -38.0, -37.5, -37.0, -36.5, -36.0,
//    -35.5, -35.0, -34.5, -34.0, -33.5, -33.0, -32.5, -32.0, -31.5, -31.0,
//    -30.5, -30.0, -29.5, -29.0, -28.5, -28.0, -27.5, -27.0, -26.5, -26.0,
//    -25.5, -25.0, -24.5, -24.0, -23.5, -23.0, -22.5, -22.0, -21.5, -21.0,
//    -20.5, -20.0, -19.5, -19.0, -18.5, -18.0, -17.5, -17.0, -16.5, -16.0,
//    -15.5, -15.0, -14.5, -14.0, -13.5, -13.0, -12.5, -12.0, -11.5, -11.0,
//    -10.5, -10.0, -9.5,  -9.0,  -8.5,  -8.0,  -7.5,  -7.0,  -6.5,  -6.0,
//    -5.5
//};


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


float db_to_linear(float db) {
    return pow(10.0, (db / 20.0));
}

static struct audio_bus_ctls * platform_adsp_get_path_by_addr(const char *addr)
{
    unsigned int count, i;

    count = sizeof(bus_table) / sizeof(bus_table[0]);
    for (i= 0; i < count; i++)
    {
        if (strcmp(bus_table[i].bus_name, addr) == 0)
        {
            return &bus_table[i];
        }
    }

    return NULL;
}

static struct config_control* platform_adsp_get_ctl_by_type(
                                                struct audio_bus_ctls *bus_ctls,
                                                DSP_CONFIG_MODULE_TYPE type)
{
    unsigned int count, i;

    count = bus_ctls->controls_count;
    for (i = 0; i < count; i++)
    {
        if (bus_ctls->controls[i].module_type == type)
        {
            return &bus_ctls->controls[i];
        }
    }

    return NULL;
}

int platform_adsp_set_volume(struct audio_device *adev, const char *addr, int level)
{
    int index;
    float dbgain, line;
    struct audio_bus_ctls *audio_path;
    struct config_control *audio_ctl;
    struct audio_dsp_module_data pdata;

    audio_path = platform_adsp_get_path_by_addr(addr);
    if (audio_path == NULL)
    {
        ALOGE("%s(), invalid addr: %s", __FUNCTION__, addr);
        return -ENXIO;
    }

    audio_ctl = platform_adsp_get_ctl_by_type(audio_path, DSP_CONFIG_MODULE_VOLUME);
    if (audio_ctl == NULL)
    {
        ALOGE("%s(), can't find volume type", __FUNCTION__);
        return -ENXIO;
    }

    index = (int32_t)(((float)level * AUDIO_MAX_VOLUME_TABLE) / AUDIO_MAX_INDEX);
    dbgain = g_volume_table[index];
    line = db_to_linear(dbgain);
    *(float *)audio_ctl->data = line;

    ALOGD("%s(), addr: %s, dbgain: %lf, linear: %lf", __FUNCTION__, addr, dbgain, line);

    pdata.cmd = AUDIO_DSP_MODULE_CMD_WRITE;
    pdata.pad = 0x00;
    pdata.module_id = audio_ctl->module_id;
    pdata.parameter_id = audio_ctl->parameter_id;
    pdata.parameter_num = 1;
    *(float *)pdata.data = *(float *)audio_ctl->data;
    if (fifo_fd_write == -1) {
        fifo_fd_write = open(FIFO_NAME, O_WRONLY | O_NONBLOCK);
        if (fifo_fd_write == -1) {
            ALOGD("Failed to fifo_fd_write FIFO: %s", strerror(errno));
            return -ENXIO;
        }
    }

    ssize_t len = 0;
    //dump_hex((unsigned char *)&pdata, sizeof(struct audio_dsp_module_data));
    len = write(fifo_fd_write, (void *)&pdata, sizeof(struct audio_dsp_module_data));
    return 0;
}

static int platform_adsp_subpackage_playload(
                                        unsigned char *payload,
                                        struct audio_dsp_module_data *data,
                                        int data_size)
{
    unsigned int i, j;
    unsigned int cnt = 0;

    for (i = 0; i < data_size; i++)
    {
        // subpacked header
        payload[cnt + 0] = data[i].cmd;
        payload[cnt + 1] = data[i].pad;

        payload[cnt + 2] = (unsigned char)(data[i].module_id) & 0xff;
        payload[cnt + 3] = (unsigned char)(data[i].module_id >> 8) & 0xff;

        payload[cnt + 4] = (unsigned char)(data[i].parameter_id) & 0xff;
        payload[cnt + 5] = (unsigned char)(data[i].parameter_id >> 8) & 0xff;

        payload[cnt + 6] = (unsigned char)(data[i].parameter_num) & 0xff;
        payload[cnt + 7] = (unsigned char)(data[i].parameter_num >> 8) & 0xff;

        for (j = 0; j < data[i].parameter_num; j++)
        {
            memcpy(&payload[cnt + 8], data[i].data, data[i].parameter_num * 4);
        }

        cnt += (SUBPACKET_HEADER_SIZE + data[i].parameter_num * 4);
    }

    return cnt;
}

static int platform_adsp_package_playload(
                                    unsigned char *payload,
                                    struct audio_dsp_module_data *data,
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
        ALOGD("Insufficient length! \n");
        return -1;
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

    // 1. send information
    tr.tx_buf = (unsigned long)request;
    tr.rx_buf = (unsigned long)reply;
    tr.len = request_size;

    ret = ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 0) {
        ALOGE("Error transmitting SPI data, ret: %d", ret);
        close(spi_fd);
        return -1;
    }
    return 0;
}

/*
 *  function: platform_adsp_thread
 *
 */
void* platform_adsp_thread(void* arg)
{
    int length;
    int reply_size = 0;
    int spi_fd = *((int *) arg);
    struct audio_dsp_module_data pdata;
    unsigned char tx_buffer[SPI2APB_BUFFER_SIZE] = {0};
    unsigned char rx_buffer[SPI2APB_BUFFER_SIZE] = {0};

    fifo_fd_read = open(FIFO_NAME, O_RDONLY);
    if (fifo_fd_read == -1) {
        ALOGD("Failed to open FIFO: %s", strerror(errno));
        return NULL;
    }
    ALOGD("open success fd :%d", fifo_fd_read);

    while (true)
    {
        ssize_t read_len = 0;
        read_len = read(fifo_fd_read, (void *)&pdata, sizeof(struct audio_dsp_module_data));
        //dump_hex((unsigned char *)&pdata, sizeof(struct audio_dsp_module_data));
        length = platform_adsp_package_playload(tx_buffer, &pdata, 1);
        length = platform_adsp_spi2apb_protocol_header(
                    SPI2APB_CMD_WRITE, tx_buffer, length, SPI2APB_BUFFER_SIZE);

        platform_adsp_spi2apb_transfer(spi_fd, length, tx_buffer, reply_size, rx_buffer);
    }

    close(fifo_fd_read);
    return NULL;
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
/*
 *  function: platform_adsp_init_spi
 *
 */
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

/*
 *  function: platform_adsp_init
 *
 */
int platform_adsp_init(struct audio_device *adev)
{
    int ret;
    pthread_t thread_id;

    ALOGD("%s() ", __FUNCTION__);
    ret = platform_adsp_init_spi();
    if (ret < 0)
        goto ERR;

    spi_fd = ret;

    if (access(FIFO_NAME, F_OK) == 0) {
         ALOGD("create FIFO exit");
        if (unlink(FIFO_NAME)  != 0) {
            ALOGD("Error deleting existing FIFO");
            return 0;
        }
        ALOGD("Existing FIFO deleted.\n");
    }

    if (mkfifo(FIFO_NAME, S_IFIFO | 0666) == -1) {
        ALOGD("Failed to create FIFO: %s", strerror(errno));
        return 0;
    }

    ret = pthread_create(&thread_id, NULL, platform_adsp_thread, (void *)&spi_fd);

ERR:
    return ret;
}

int platform_adsp_free(struct audio_device *adev)
{
    int ret = 0;

    return ret;
}


