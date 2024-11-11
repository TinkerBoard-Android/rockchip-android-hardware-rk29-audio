/*
 * Copyright 2024 Rockchip Electronics Co. LTD.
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

#ifndef PREPROCESS_DESC_H_
#define PREPROCESS_DESC_H_

/*
 * NOTE: All the diagrams below are illustrated using stereo playback and
 * capture as examples.
 *
 * [L1][R1]... is a playback stream in a HAL, and then turns out to be a
 * loopback (reference) stream in the kernel (with DLP or Aloop) and a hardware.
 *
 * [L2][R2]... is a capture stream.
 */

/*
 * Disable AEC/AES processing.
 *
 * HAL                | Kernel                              | Hardware
 *                    |                                     |
 *   No AEC/AES       |                       +----------+  |
 * +---------------+  |                       | CPU DAI0 |  |    [L2][R2]...+-----+
 * | Input Stream  *<-------------------------*          *<-----------------* MIC |
 * +---------------+  |                       +----------+  |               +-----+
 *                    |                                     |
 */
const effect_descriptor_t preproc_without_ref_descriptor = {
    { 0x34805d32, 0x2e6d, 0x4d1e, 0x9296, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // type
    { 0xca002f38, 0x5304, 0x4e93, 0x93de, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // uuid
    EFFECT_CONTROL_API_VERSION,
    (EFFECT_FLAG_TYPE_PRE_PROC | EFFECT_FLAG_DEVICE_IND | EFFECT_FLAG_HW_ACC_TUNNEL |
     EFFECT_FLAG_NO_PROCESS),
    0, // FIXME indicate CPU load
    0, // FIXME indicate memory usage
    "Preprocess Without Reference",
    "Rockchip Electronics Co., Ltd."
};

/*
 * Enable AEC/AES processing.
 *
 * Case1: The reference signal is wired to a CPU DAI, and the reference data is
 * interleaved with the near-end data (i.e. microphone).
 *
 * HAL                | Kernel                              | Hardware
 *                    |                                     |
 *                    |                       +----------+  |
 * +---------------+  |  [L1][R1]...          | CPU DAI0 |  |               +-----+
 * | Output Stream *------------------------->*          *----\------------>* SPK |
 * +---------------+  |                       +----------+  |  \            +-----+
 *                    |                                     |  |(Wired)
 *                    |                       +----------+  |  |
 * +---------------+  |  [L2][R2][L1][R1]...  | CPU DAI1 |  |  v [L2][R2]...+-----+
 * | Input Stream  *<=========================*          *<====+<-----------* MIC |
 * +---------------+  |                       +----------+  |               +-----+
 *                    |                                     |
 *
 * Case2: The reference data is cached in digital loopback (DLP) and
 * interleaved with the near-end data (i.e. microphone).
 *
 * HAL                | Kernel                              | Hardware
 *                    |                                     |
 *                    |                       +----------+  |
 * +---------------+  |  [L1][R1]...          | CPU DAI0 |  |
 * | Output Stream *--------------------------*---\      |  |
 * +---------------+  |                       |    \     |  |
 *                    |                       |    |(DLP)|  |
 * +---------------+  |  [L2][R2][L1][R1]...  |    v     |  |  [L2][R2]...  +-----+
 * | Input Stream  *<=========================*====+<----*------------------* MIC |
 * +---------------+  |                       |          |  |               +-----+
 *                    |                       +----------+  |
 */
const effect_descriptor_t preproc_with_ref_interleaved_descriptor = {
    { 0x34805d32, 0x2e6d, 0x4d1e, 0x9296, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // type
    { 0xbc23650c, 0xdddf, 0x47d6, 0xa426, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // uuid
    EFFECT_CONTROL_API_VERSION,
    (EFFECT_FLAG_TYPE_PRE_PROC | EFFECT_FLAG_DEVICE_IND | EFFECT_FLAG_HW_ACC_TUNNEL |
     EFFECT_FLAG_NO_PROCESS),
    0, // FIXME indicate CPU load
    0, // FIXME indicate memory usage
    "Preprocess With Reference Interleaved",
    "Rockchip Electronics Co., Ltd."
};

/*
 * Enable AEC/AES processing.
 *
 * Case3: The reference data is cached in Aloop ("Generic loopback driver (PCM)")
 * and separated with the near-end data (i.e. microphone).
 *
 * HAL                | Kernel                              | Hardware
 *                    |                                     |
 *                    |                       +----------+  |
 * +---------------+  |                       | CPU DAI1 |  |  [L2][R2]...  +-----+
 * | Input Stream  *<-------------------------*          *<-----------------* MIC |
 * +-------*-------+  |                       +----------+  |               +-----+
 *         ^          |                                     |
 *          \         |                       +----------+  |
 *           \        |                       | Aloop    |  |
 *            \-------------------------------* Capture  |  |
 *                    |                       | PCM      |  |
 *                    |                       +-*--------+  |
 *                    |                         ^           |
 *                    |                         |#cable0    |
 *                    |                         |[L1][R1]...|
 *                    |                       +----------+  |
 *                    |                       | Aloop    |  |
 *                    |                       | Playback |  |
 *                    |                       | PCM      |  |
 *                    |                       +----------+  |
 */
const effect_descriptor_t preproc_with_ref_separated_descriptor = {
    { 0x34805d32, 0x2e6d, 0x4d1e, 0x9296, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // type
    { 0xd3d81983, 0xb1fd, 0x459f, 0x99f4, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // uuid
    EFFECT_CONTROL_API_VERSION,
    (EFFECT_FLAG_TYPE_PRE_PROC | EFFECT_FLAG_DEVICE_IND | EFFECT_FLAG_HW_ACC_TUNNEL |
     EFFECT_FLAG_NO_PROCESS),
    0, // FIXME indicate CPU load
    0, // FIXME indicate memory usage
    "Preprocess With Reference Separated",
    "Rockchip Electronics Co., Ltd."
};

/*
 * Use Aloop ("Generic loopback driver (PCM)") to cached the reference data from
 * an output stream.
 *
 * HAL                | Kernel                              | Hardware
 *                    |                                     |
 *                    |                       +----------+  |
 * +---------------+  |  [L1][R1]...          | CPU DAI0 |  |               +-----+
 * | Output Stream *------------------------->*          *----------------->* SPK |
 * +-------*-------+  |                       +----------+  |               +-----+
 *         |          |                                     |
 *          \         |                       +----------+  |
 *           \        |  [L1][R1]...          | Aloop    |  |
 *            \------------------------------>* Playback |  |
 *                    |                       | PCM      |  |
 *                    |                       +----------+  |
 *                    |                         |#cable0    |
 *                    |                         |[L1][R1]...|
 *                    |                         v           |
 *                    |                       +----------+  |
 *                    |                       | Aloop    |  |
 *                    |                       * Capture  |  |
 *                    |                       | PCM      |  |
 *                    |                       +-*--------+  |
 */
const effect_descriptor_t preproc_ref_cache_descriptor = {
    { 0x34805d32, 0x2e6d, 0x4d1e, 0x9296, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // type
    { 0x9adba6e4, 0xce07, 0x4c50, 0xafbf, { 0x00, 0x02, 0xa5, 0xd5, 0xc5, 0x1b } }, // uuid
    EFFECT_CONTROL_API_VERSION,
    (EFFECT_FLAG_TYPE_POST_PROC | EFFECT_FLAG_DEVICE_IND | EFFECT_FLAG_HW_ACC_TUNNEL |
     EFFECT_FLAG_NO_PROCESS),
    0, // FIXME indicate CPU load
    0, // FIXME indicate memory usage
    "Reference Cache",
    "Rockchip Electronics Co., Ltd."
};

#endif /* PREPROCESS_DESC_H_ */
