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

/* FOR debug */
#define LOG_TAG "dsp_spi2apb"

#define LOG_NDEBUG 0        /* ALOGV */
#define LOG_NIDEBUG 0       /* ALOGI */
#define LOG_NDDEBUG 0       /* ALOGD */

#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <log/log.h>
#include <linux/spi/spidev.h>

#include "platform_spi2apb.h"

static int spi_hd = 0;

static int platform_spi2apb_find_dev(char *dev_path)
{
    int dev = 4, subdev = 4;

    if (!dev_path)
        return -EINVAL;

    for (int i = 0; i < dev; i++)
    {
        for (int j = 0; j < subdev; j++)
        {
            sprintf(dev_path, "/dev/spidev%d.%d", i, j);

#if 0
            /* filtration spidev0.0 */
            if (strcmp(dev_path, "/dev/spidev0.0") == 0)
                continue;
#endif
            if (access(dev_path, F_OK) == 0)
            {
                strcpy(dev_path, dev_path);
                return 0;
            }
        }
    }

    return -ENODEV;
}

static int platform_spi2apb_init_spi2apb(int mode, int speed_hz, int bits, int lsb_first)
{
    int ret = 0, hd = 0;
    char dev_path[60] = {0};

    ret = platform_spi2apb_find_dev(dev_path);
    if (ret)
    {
        ALOGE("con't find spi device!\n");
        return ret;
    }

    hd = open(dev_path, O_RDWR);
    if (hd < 0)
    {
        ALOGE("open spi device failed, ret: %d\n", hd);
        return hd;
    }

    ALOGI("int spi, mode: %d bits: %d speed_hz: %d lsb_fist: %d\n",mode, bits, speed_hz, lsb_first);

    if (ioctl(hd, SPI_IOC_WR_MODE, &mode) < 0 ||
        ioctl(hd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0 ||
        ioctl(hd, SPI_IOC_WR_MAX_SPEED_HZ, &speed_hz) < 0 ||
        ioctl(hd, SPI_IOC_WR_LSB_FIRST, &lsb_first) < 0) {
        ALOGE("error configuring SPI device\n");
        close(hd);
        return -EINVAL;
    }

    spi_hd = hd;

    ALOGI("open dev %s sucess\n", dev_path);
    return 0;
}

int platform_spi2apb_transfer_message(int32_t request_size,
                                                uint8_t *request,
                                                int32_t reply_size,
                                                uint8_t *reply)
{
    int ret;
    struct spi_ioc_transfer tr;

    if (request_size == 0 && !request)
    {
        tr.tx_buf = (unsigned long)reply;
        tr.rx_buf = (unsigned long)reply;
        tr.len = reply_size;
    }
    else if (reply_size == 0 && !reply)
    {
        tr.tx_buf = (unsigned long)request;
        tr.rx_buf = (unsigned long)reply;
        tr.len = request_size;
    }

    ret = ioctl(spi_hd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 0) {
        ALOGE("Error transmitting SPI data, ret: %d\n", ret);
        return ret;
    }

    return 0;
}

int platform_spi2apb_write_io(int32_t addr, uint8_t *data, int32_t data_len)
{
    int ret = 0;
    int32_t write_cmd = APB_CMD_WRITE;
    int8_t head_size = 8;
    uint8_t *request_data;

    request_data = calloc(data_len + head_size, sizeof(uint8_t));
    if (!request_data)
    {
        ALOGE("spi2apb write malloc failed!\n");
        return -ENOMEM;
    }

    request_data[3] = (unsigned char)(write_cmd >> 24) & 0xFF;
    request_data[2] = (unsigned char)(write_cmd >> 16) & 0xFF;
    request_data[1] = (unsigned char)(write_cmd >> 8) & 0xFF;
    request_data[0] = (unsigned char)(write_cmd) & 0xFF;

    request_data[7] = (unsigned char)(addr >> 24) & 0xFF;
    request_data[6] = (unsigned char)(addr >> 16) & 0xFF;
    request_data[5] = (unsigned char)(addr >> 8) & 0xFF;
    request_data[4] = (unsigned char)(addr) & 0xFF;

    memcpy(&request_data[head_size], data, data_len);
    ret = platform_spi2apb_transfer_message(data_len + head_size, request_data, 0, NULL);

    free(request_data);
    return 0;
}

int platform_spi2apb_read_io(int32_t addr, uint8_t *data, int32_t data_len)
{
    int ret = 0;
    int32_t read_cmd = APB_CMD_READ;
    int8_t head_size = 16;
    uint32_t read_begin = 0x000000AA;
    uint8_t *response_data;


    response_data = calloc(data_len + head_size, sizeof(uint8_t));
    if (!response_data)
    {
        ALOGE("spi2apb read malloc failed!\n");
        return -ENOMEM;
    }

    response_data[3] = (unsigned char)(read_cmd >> 24) & 0xFF;
    response_data[2] = (unsigned char)(read_cmd >> 16) & 0xFF;
    response_data[1] = (unsigned char)(read_cmd >> 8) & 0xFF;
    response_data[0] = (unsigned char)(read_cmd) & 0xFF;

    response_data[7] = (unsigned char)(addr >> 24) & 0xFF;
    response_data[6] = (unsigned char)(addr >> 16) & 0xFF;
    response_data[5] = (unsigned char)(addr >> 8) & 0xFF;
    response_data[4] = (unsigned char)(addr) & 0xFF;

    response_data[11] = 0x00;
    response_data[10] = 0x00;
    response_data[9] = 0x00;
    response_data[8] = 0x00;

    response_data[15] = (unsigned char)(read_begin >> 24) & 0xFF;
    response_data[14] = (unsigned char)(read_begin >> 16) & 0xFF;
    response_data[13] = (unsigned char)(read_begin >> 8) & 0xFF;
    response_data[12] = (unsigned char)(read_begin) & 0xFF;

    ret = platform_spi2apb_transfer_message(0, NULL, data_len + head_size, response_data);
    memcpy((uint8_t *)data, &response_data[head_size], data_len);

    free(response_data);
    return ret;
}


uint32_t platform_spi2apb_read_reg(uint32_t reg)
{
    uint8_t request_data[8];

    request_data[3] = (unsigned char)(reg >> 24) & 0xFF;
    request_data[2] = (unsigned char)(reg >> 16) & 0xFF;
    request_data[1] = (unsigned char)(reg >> 8) & 0xFF;
    request_data[0] = (unsigned char)(reg) & 0xFF;

    platform_spi2apb_transfer_message(0, NULL, 8, request_data);

    //ALOGI("0x%x 0x%x 0x%x 0x%x\n", request_data[4], request_data[5], request_data[6], request_data[7]);

    return *((uint32_t *)&request_data[4]);
}

int platform_spi2apb_write(uint8_t *data_buf, uint32_t data_len)
{
    int32_t ret = 0;

    ALOGI("%s: len: %d\n", __func__, data_len);

    ret = platform_spi2apb_write_io(APB_SRAM_TX_BASE, (void *)data_buf, data_len);
    if (ret)
    {
        ALOGE("platform_spi2apb_write_io fail addr:0x%x, ret: %d\n", APB_SRAM_TX_BASE, ret);
        return ret;
    }

    return 0;
}

int platform_spi2apb_read(uint8_t *data_buf, uint32_t data_len)
{
    int32_t ret = 0;

    ALOGI("%s: len: %d\n", __func__, data_len);
    ret = platform_spi2apb_read_io(APB_SRAM_RX_BASE, (void *)data_buf, data_len);
    if (ret)
    {
        ALOGE("platform_spi2apb_write_io fail addr:0x%x, ret: %d\n", APB_SRAM_TX_BASE, ret);
        return ret;
    }

    return 0;
}

int platform_spi2apb_init()
{
    int ret = 0;

    ret = platform_spi2apb_init_spi2apb(SPI_MODE_0, 15000000, 8, 1);
    if (ret)
        return ret;

    /** TODO **/

    return 0;
}
