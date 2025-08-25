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

#ifndef AUDIO_HW_HFP_H
#define AUDIO_HW_HFP_H

#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <cutils/properties.h>
#include <cutils/str_parms.h>
#include <audio_utils/resampler.h>
#include <asoundlib.h>

#define AUDIO_HFP_BT_CARD_16K   (101)
#define AUDIO_HFP_BT_CARD_8K    (102)
#define AUDIO_HFP_BT_DEV        (0)
#define AUDIO_HFP_SOC_CARD      (100)
#define AUDIO_HFP_SOC_DEV       (3)

#define AUDIO_PARAMETER_HFP_ENABLE              "hfp_enable"
#define AUDIO_PARAMETER_HFP_VOLUME              "hfp_volume"
#define AUDIO_PARAMETER_HFP_SET_SAMPLING_RATE   "hfp_set_sampling_rate"

#define AUDIO_SPEAKER_RATE_48K      (48000)
#define AUDIO_HFP_RATE_8K           (8000)
#define AUDIO_HFP_RATE_16K          (16000)
#define AUDIO_HFP_CHANNEL           (2)
#define AUDIO_HFP_PERIOD_DURATION   (20)
#define AUDIO_HFP_PERIOD_COUNT      (4)

struct audio_hfp_stream {

    int card;
    int device;
    struct pcm *stream;
    struct pcm_config *config;

    /* debug dump */
    char enable_dump[PROPERTY_VALUE_MAX];
    const char *dump_name;
    FILE *dump_file;
};

struct audio_hfp_link {
    struct resampler_itfe *resampler;
    struct audio_hfp_stream streamIn;
    struct audio_hfp_stream streamOut;
};

struct audio_hfp {
    bool hfp_enable;

    int hfp_mute;
    float hfp_volume;

    rk_process_api *rk_effect;
    struct audio_hfp_link up_link;  // MIC -> BT
    struct audio_hfp_link dl_link;  // BT -> MIC
};

int audio_hfp_run(struct audio_device *adev);
int audio_hfp_stop(struct audio_device *adev);
int audio_hfp_set_sample_rate(struct audio_device *adev, unsigned int rate);
int audio_hfp_set_volume(struct audio_device *adev, float volume);
int audio_hfp_set_mute(struct audio_device *adev, int mute);

#endif //AUDIO_HW_HFP_H
