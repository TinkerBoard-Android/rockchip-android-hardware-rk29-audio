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

#ifndef __PLATFORM_UPGRADE_H__
#define __PLATFORM_UPGRADE_H__

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>

#define BOOT_FLAG_CRC               (1<<0)
#define BOOT_FLAG_RUN               (1<<1)
#define BOOT_FLAG_ACK               (1<<2)

#define IMEM_BASE_ADDR          0x00200000  /* 1MB */
#define SRAM_XFER_ADDR          (IMEM_BASE_ADDR + 256*1024)

#define SPI_REQ_ADDR            (IMEM_BASE_ADDR + 1024*1024 - 64)
#define SPI_0471_ADDR           (IMEM_BASE_ADDR + 4*1024)
#define SPI_STATUS1_ADDR        (SPI_REQ_ADDR + 16)
#define SPI_STATUS2_ADDR        (SPI_REQ_ADDR + 28)
#define SPI_XFER_ADDR1          (IMEM_BASE_ADDR + 256*1024)

#define TO_NS_ADDR(a)           (0x30000000 + a)
#define TO_SS_ADDR(a)           (0x0FFFFFFF & a)

#define CMD_ST_OK                   0
#define CMD_ST_BUSY                 (1<<0)//BIT(0)
#define CMD_ST_ERROR                (1<<3)//BIT(3)
#define CMD_ST_PARAM_ERR            (1<<4)//BIT(4)
#define CMD_ST_CRC_ERR              (1<<5)//BIT(5)
#define CMD_ST_SECURE_ERR           (1<<6)//BIT(6)

#define SPI_LBA_READ_10         0x14
#define SPI_LBA_WRITE_10        0x15
#define SPI_ERASE_DATA          0x25
#define SPI_READ_FLASH_INFO     0x1A
#define SPI_FW_RESET            0xFF

#define WAIT_READY_TIMEOUT_MAX_COUNT (100)

#define MASKROOM_MODE           0xAA55
#define BOOT_IS_READY           0x0471
#define WRITE_FLASH_DONE        0x0000

#if defined(BOARD_RK3588)
#define BOOT_PIN                (77)
#define RESET_PIN               (135)
#elif defined(BOARD_RK3576)
#define BOOT_PIN                (132)
#define RESET_PIN               (130)
#else
#define BOOT_PIN                (0)
#define RESET_PIN               (0)
#endif

#define OTA_PKT_DATA_BYTES      (64 * 1024)
#define OTA_PKT_HDR_BYTES       (12)

typedef struct
{
    uint32_t flag;
    uint32_t load_addr;
    uint32_t boot_len;         //Byte  Unit
    uint32_t hash;
    uint16_t status;
    uint16_t cmd;
} boot_request_t;

typedef struct
{
    uint16_t tag;
    uint8_t version;
    uint8_t head_size;
    uint32_t head_hash;      /*hash for head,check by bootrom.*/
    uint16_t flag;
    uint8_t reseved0;
    uint8_t lun;
    uint32_t lba;
    uint16_t nsec;
    uint16_t reseved1;
    uint32_t buf_addr;
    uint32_t parity;
    uint16_t status;
    uint16_t cmd;
} spi_request_t;

struct upgrade_packet
{
    /* upgrade 0x75 */
    uint8_t id;
    /* reserved */
    uint8_t res;
    /* packet count */
    uint16_t cnt;
    /* data hash */
    uint32_t hash;
    /* data length */
    uint32_t length;
    /* image data */
    uint8_t data[OTA_PKT_DATA_BYTES];
};

typedef enum {

    upgrade_state_idle = 0,
    upgrade_state_check_file_failed,
    upgrade_state_check_hash_failed,
    upgrade_state_check_boot_failed,
    upgrade_state_download_hash_failed,
    upgrade_state_download_failed,

    upgrade_state_check_file,
    upgrade_state_download_bin,
    upgrade_state_download_fw,
    upgrade_state_download_sucess,

}upgrade_state;

typedef void (*upgrade_callback_t)(int32_t state, float percent);

int32_t platform_upgrade_init(upgrade_callback_t callback);
int32_t platform_upgrade_deinit(void);
int32_t platform_upgrade_process(void);

#endif /* __PLATFORM_UPGRADE_H__ */
