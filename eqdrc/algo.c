/*
 * Copyright 2024 Rockchip Electronics Co. LTD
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

#define LOG_TAG "eqdrc-algo"

#include <errno.h>
#include <cutils/log.h>
#include <cutils/properties.h>
#include <audio_utils/primitives.h>
#include <system/audio_effect.h>
#include <rkaudio_effect_eqdrc.h>
#include "algo.h"

#define ALGO_DEBUG_INPUT_FMT "/data/misc/audioserver/eqdrc_input_%dhz_%dch.pcm"
#define ALGO_DEBUG_OUTPUT_FMT "/data/misc/audioserver/eqdrc_output_%dhz_%dch.pcm"

int algo_init(struct algo *algo, struct profile *profile)
{
    char value[PROPERTY_VALUE_MAX] = { 0 };
    char fname[NAME_MAX] = { 0 };
    int debug;

    algo->handle = AudioPost_Init((float *)profile, algo->frames);
    if (!algo->handle)
        return -EINVAL;

    pthread_mutex_init(&algo->lock, NULL);

    property_get("vendor.audio.eqdrc.debug", value, "0");
    debug = atoi(value);
    if (debug) {
        snprintf(fname, sizeof(fname), ALGO_DEBUG_INPUT_FMT, (int)profile->sampling_rate,
                 (int)profile->channels);
        algo->fd_input = fopen(fname, "wb+");

        snprintf(fname, sizeof(fname), ALGO_DEBUG_OUTPUT_FMT, (int)profile->sampling_rate,
                 (int)profile->channels);
        algo->fd_output = fopen(fname, "wb+");
    }

    return 0;
}

int algo_process(struct algo *algo, audio_buffer_t *input, audio_buffer_t *output)
{
    size_t size;
    size_t frames = input->frameCount;

    if (algo->handle) {
        pthread_mutex_lock(&algo->lock);

        if (algo->fd_input) {
            size = frames * audio_bytes_per_frame(algo->channels, AUDIO_FORMAT_PCM_16_BIT);
            fwrite(input->s16, size, 1, algo->fd_input);
            fflush(algo->fd_input);
        }

        AudioPost_Process(algo->handle, input->raw, output->raw, algo->channels, algo->frames);

        if (algo->fd_output) {
            size = frames * audio_bytes_per_frame(algo->channels, AUDIO_FORMAT_PCM_16_BIT);
            fwrite(output->s16, size, 1, algo->fd_output);
            fflush(algo->fd_output);
        }

        pthread_mutex_unlock(&algo->lock);
    }

    return 0;
}

void algo_release(struct algo *algo)
{
    if (algo->handle) {
        AudioPost_Destroy(algo->handle);
        algo->handle = NULL;

        if (algo->fd_input) {
            fclose(algo->fd_input);
            algo->fd_input = NULL;
        }

        if (algo->fd_output) {
            fclose(algo->fd_output);
            algo->fd_output = NULL;
        }
    }
}

int algo_set_params(struct algo *algo, struct profile *profile)
{
    if (algo->handle) {
        pthread_mutex_lock(&algo->lock);
        AudioPost_SetPara(algo->handle, (float *)profile, algo->frames);
        pthread_mutex_unlock(&algo->lock);
    }

    return 0;
}

bool algo_initialized(struct algo *algo)
{
    return algo->handle ? true : false;
}
