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

#ifndef __PLATFORM_CONTROL_H__
#define __PLATFORM_CONTROL_H__

#include <stdint.h>
#include <errno.h>

#include "platform_spi2apb.h"
#include "platform_upgrade.h"
#include "platform_policy.h"
#include "platform_rk2118.h"

#define FIFO_NAME "/data/vendor/audio/spi_fifo"

int32_t platform_control_update_dsp_firmware(upgrade_callback_t           callback);
int32_t platform_control_set_mute(const char *addr, int inMute);
int32_t platform_control_set_volume(const char *addr, int level);

#endif //__PLATFORM_CONTROL_H__