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

#ifndef __PLATFORM_SPI2APB_H__
#define __PLATFORM_SPI2APB_H__

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdbool.h>

#define APB_PROTOCOL_MAX    (32)

/*
 *  read data
 *  <0x00000077> <ADDR> <DUMMY> <READ_BEGING> <DATA>
 *
 *  write data
 *  <0x00000011> <ADDR> <DATA>
 *
 */
#define APB_CMD_WRITE           0x00000011
#define APB_CMD_WRITE_REG0      0X00010011
#define APB_CMD_WRITE_REG1      0X00020011
#define APB_CMD_READ            0x00000077
#define APB_CMD_READ_BEGIN      0x000000AA
#define APB_CMD_QUERY           0x000000FF
#define APB_CMD_QUERY_REG2      0x000001FF

#define APB_SRAM_BASE       (0x302ff000)
#define APB_SRAM_SIZE       (0x00000fff)
#define APB_SRAM_TX_BASE    (0x302ff000)
#define APB_SRAM_RX_BASE    (0x302ff800)

int platform_spi2apb_init();
uint32_t platform_spi2apb_read_reg(uint32_t reg);
int platform_spi2apb_write_io(int32_t addr, uint8_t *data, int32_t data_len);
int platform_spi2apb_read_io(int32_t addr, uint8_t *data, int32_t data_len);
int platform_spi2apb_write(uint8_t *data_buf, uint32_t data_len);
int platform_spi2apb_read(uint8_t *data_buf, uint32_t data_len);
int platform_spi2apb_transfer_message(int32_t request_size,
                                                uint8_t *request,
                                                int32_t reply_size,
                                                uint8_t *reply);


#endif //__PLATFORM_SPI2APB_H__
