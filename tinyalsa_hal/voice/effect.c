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

/**
 * @file    effect.h
 * @brief
 * @author  RkAudio
 * @version 1.0.0
 * @date    2023-11-09
 */

#include <errno.h>
#include <cutils/log.h>
#include <audio_utils/primitives.h>
#include "utils/channel.h"
#include "asoundlib.h"
#include "voice.h"

#ifdef LOG_TAG
#undef LOG_TAG
#endif

#define LOG_TAG "voice-effect"

static int frames_to_bytes(unsigned int frames, unsigned int channels)
{
    /* NOTE: This is only for S16 */
    return frames * channels * 2;
}

/* Audio data conversion. */
static void stereo_i16_copy_to_right(int16_t *dst, int16_t const *src, size_t frames)
{
    /* NOTE: 2 channel for stereo. */
    unsigned int samples = frames * 2;

    channel_fixed((void *)src, samples, CHL_VALID);
}

static void stereo_i16_copy_to_left(int16_t *dst, int16_t const *src, size_t frames)
{
    /* NOTE: 2 channel for stereo. */
    unsigned int samples = frames * 2;

    channel_fixed((void *)src, samples, CHR_VALID);
}

static bool is_convert_overlapped(void (*convert)(int16_t *dst, const int16_t *src, size_t frames))
{
    return (convert == stereo_i16_copy_to_left) ||
           (convert == stereo_i16_copy_to_right);
}

static int voice_effect_init_converter(struct voice_effect *effect,
                                       const struct voice_stream *stream)
{
    const struct voice_device *source = stream->source;
    const struct voice_device *sink = stream->sink;
    unsigned int frames;

    effect->convert = NULL;

    /*
     * FIXME: If the number of input and output channels matches the requirements
     * of the algorithm, no conversion is necessary.
     */

    /*
     * Selects the appropriate audio conversion function based on the channel
     * configuration of the input and output audio streams.
     */
    if (source->config->channels == 1) {
        if (sink->config->channels == 2) {
            /*
             * If the input stream is mono and the output stream is stereo,
             * selects the function for upmixing mono to stereo.
             * [X]... -> [X][X]...
             */
            effect->convert = upmix_to_stereo_i16_from_mono_i16;
        }
    } else if (source->config->channels == 2) {
        if (sink->config->channels == 1) {
            /*
             * If the input stream is stereo and the output stream is mono,
             * selects the function for downmixing stereo to mono.
             * [X][Y]... -> [(X+Y)/2]...
             */
            effect->convert = downmix_to_mono_i16_from_stereo_i16;
        } else if (sink->config->channels == 2) {
            if (stream->quirks & VOICE_STREAM_CHANNEL_MONO_RIGHT) {
                /*
                 * If the input stream and the output stream are stereo, and
                 * the channel configuration flag of the input stream indicates
                 * the use of only the right channel, selects the function for
                 * copying the right channel to the left channel.
                 * [N/A][X]... -> [X][X]...
                 */
                effect->convert = stereo_i16_copy_to_left;
            } else if (stream->quirks & VOICE_STREAM_CHANNEL_MONO_LEFT) {
                /*
                 * If the input stream and the output stream are stereo, and
                 * the channel configuration flag of the input stream indicates
                 * the use of only the left channel, selects the function for
                 * copying the left channel to the right channel.
                 * [X][N/A]... -> [X][X]...
                 */
                effect->convert = stereo_i16_copy_to_right;
            }
        }
    }

    if (effect->convert && !is_convert_overlapped(effect->convert)) {
        frames = source->config->period_size;
        effect->convert_buffer = malloc(frames_to_bytes(frames, sink->config->channels));
        if (!effect->convert_buffer)
            return -ENOMEM;
    }

    return 0;
}

static void voice_effect_release_converter(struct voice_effect *effect)
{
    if (effect->convert_buffer) {
        free(effect->convert_buffer);
        effect->convert_buffer = NULL;
    }
}

/* Algorithm, i.e. AEC. */
static int voice_effect_init_algo(struct voice_effect *effect,
                                  const struct voice_stream *stream)
{
    /* TODO */
    effect->algo_buffer = NULL;
    effect->algo = NULL;

    return 0;
}

static void voice_effect_release_algo(struct voice_effect *effect)
{
    /* TODO */
    if (effect->algo_buffer) {
        free(effect->algo_buffer);
        effect->algo_buffer = NULL;
    }
}

/* Resampler. */
static int voice_effect_init_resampler(struct voice_effect *effect,
                                       const struct voice_stream *stream)
{
    const struct voice_device *source = stream->source;
    const struct voice_device *sink = stream->sink;
    int ret;

    /*
     * FIXME: If the rate of input and output matches the requirements of the algorithm,
     * no resampler is necessary.
     */

    if (source->config->rate == sink->config->rate)
        return 0;

    ret = create_resampler(source->config->rate,
                           sink->config->rate,
                           sink->config->channels,
                           RESAMPLER_QUALITY_DEFAULT,
                           NULL,
                           &effect->resampler);
    if (ret < 0) {
        ALOGE("%s: failed to create resampler", __FUNCTION__);
        return ret;
    }

    return 0;
}

static void voice_effect_release_resampler(struct voice_effect *effect)
{
    if (effect->resampler) {
        release_resampler(effect->resampler);
        effect->resampler = NULL;
    }
}

int voice_effect_init(struct voice_effect *effect, const struct voice_stream *stream)
{
    const struct voice_device *source = stream->source;
    const struct voice_device *sink = stream->sink;
    int ret;

    effect->in_channels = source->config->channels;
    effect->out_channels = sink->config->channels;

    ret = voice_effect_init_converter(effect, stream);
    if (ret)
        return ret;

    ret = voice_effect_init_algo(effect, stream);
    if (ret)
        return ret;

    ret = voice_effect_init_resampler(effect, stream);
    if (ret)
        return ret;

    return 0;
}

int voice_effect_process(struct voice_effect *effect, int16_t *dst, int16_t *src,
                         size_t *frames_out, size_t *frames_in)
{
    int16_t *final = src;
    size_t frames;
    size_t size;

    if (effect->convert) {
        if (is_convert_overlapped(effect->convert)) {
            effect->convert(NULL, src, *frames_in);
            final = src;
        } else {
            effect->convert(effect->convert_buffer, src, *frames_in);
            final = effect->convert_buffer;
        }
    }

    if (effect->algo) {
        /* TODO: Process data with algo here. */
        final = effect->algo_buffer;
    }

    if (effect->resampler) {
        effect->resampler->resample_from_input(effect->resampler,
                                               final,
                                               frames_in,
                                               dst,
                                               frames_out);
        final = dst;
    }

    /* NOTE: frames_out could be updated in the resampler or here :) */
    if (final != dst) {
        frames = *frames_in > *frames_out ? *frames_out : *frames_in;
        size = frames_to_bytes(*frames_out, effect->out_channels);
        memcpy(dst, final, size);

        *frames_out = frames;
    }

    return 0;
}

void voice_effect_release(struct voice_effect *effect)
{
    voice_effect_release_converter(effect);
    voice_effect_release_algo(effect);
    voice_effect_release_resampler(effect);
}
