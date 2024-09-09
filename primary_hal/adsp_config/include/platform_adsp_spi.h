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

#ifndef _PLATFORM_ADSP_SPI_H_
#define _PLATFORM_ADSP_SPI_H_

#include "../../audio_hw.h"

#define SPI_DEVICE_PATH "/dev/spidev0.1"

#ifdef RK3588
#undef SPI_DEVICE_PATH
#define SPI_DEVICE_PATH "/dev/spidev0.1"    // rk3588 spi0
#endif

#ifdef RK3576
#undef SPI_DEVICE_PATH
#define SPI_DEVICE_PATH "/dev/spidev1.0"  // rk3576 spi1
#endif

/*
 *  SPI2APB protocol
 *
 * read data:       "<0x00000077> <ADDR> <DUMMY> <READ_BEGING> <DATA>"
 * write data:      "<0x00000011> <ADDR> <DATA>"
 * write msg reg0   "<0x00010011> <DATA-32bits>"
 * write msg reg1   "<0x00020011> <DATA-32bits>"
 * query state      "<0x000000ff> <DATA-32bits>"
 * query msg reg2   "<0x000001ff> <DATA-32bits>"
 *
 */

#define SPI2APB_CMD_READ        (0x00000077)
#define SPI2APB_CMD_WRITE       (0x00000011)
#define SPI2APB_CMD_REG_0       (0x00010011)
#define SPI2APB_CMD_REG_1       (0x00020011)
#define SPI2APB_CMD_QUERY       (0x000000ff)
#define SPI2APB_CMD_QUERY_REG_2 (0x000001ff)

#define SPI2APB_READ_HEAD_SIZE  (16)
#define SPI2APB_WRITE_HEAD_SIZE (8)
#define SPI2APB_REG_HEAD_SIZE   (4)

#define SPI2APB_SRAM_BASE       (0x302ff000)
#define SPI2APB_SRAM_SIZE       (0x00000fff)

#define SPI2APB_SRAM_TX_BASE    (SPI2APB_SRAM_BASE)
#define SPI2APB_SRAM_RX_BASE    (0x302ff800)


#define SPI2APB_BUFFER_SIZE     (256)


/*
 *  packet protocol
 */

#define PACKET_HEADER_SIZE      (0x04)
#define SUBPACKET_HEADER_SIZE   (0x08)

typedef enum {

    RK_DSP_CORE_ID_DSP0 = 0x80,
    RK_DSP_CORE_ID_DSP1 = 0x81,
    RK_DSP_CORE_ID_DSP2 = 0x82,

    RK_DSP_CMD_FLASH_CMD = 0x85,
} RK_DSP_CMD;

typedef enum {

    AUDIO_DSP_MODULE_CMD_VERSION = 0x33,
    AUDIO_DSP_MODULE_CMD_WRITE = 0x47,
    AUDIO_DSP_MODULE_CMD_READ = 0x48,
} AUDIO_DSP_MODULE_CMD;


struct audio_dsp_module_data{

    unsigned char cmd;
    unsigned char pad;  // reserve, align
    unsigned short module_id;
    unsigned short parameter_id;
    unsigned short parameter_num;
    unsigned char data[120];
};

/*
 *  common API
 */

int platform_adsp_set_volume(struct audio_device *adev, const char *addr, int level);
int platform_adsp_init(struct audio_device *adev);
int platform_adsp_free(struct audio_device *adev);

#endif //_PLATFORM_ADSP_SPI_H_
