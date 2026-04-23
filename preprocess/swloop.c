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

#define LOG_TAG "preproc-swloop"
// #define LOG_NDEBUG 0

#include <cutils/log.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <audio_utils/resampler.h>
#include <audio_utils/primitives.h>
#include <tinyalsa/asoundlib.h>
#include "swloop.h"

/*
 * swloop is used to handle the reverse stream (software reference) from another
 * output thread.
 *
 * The following diagram shows the stream procedure:
 *
 * HAL                 | Kernel                              | Hardware
 *                     |                                     |
 *   <Far End In>      |                       +----------+  |
 * +------*---------+  |  [L1][R1]...          | CPU DAI0 |  |               +-----+
 * | Output Stream  *------------------------->*          *----------------->* SPK |
 * +------*---------+  |                       +----------+  |               +-----+
 *        | Step#1     |                                     |
 *        |[L1][R1]... |                                     |
 *        v            |                                     |
 * +------*--------+   |                                     |
 * | NOTE[1]       |   |                                     |
 * |               |   |                                     |
 * | Cache Stream  |   |                                     |
 * +---------------+   |                                     |
 *        | Step#2     |                                     |
 *        |[L1][R1]... |                                     |
 *        v            |                                     |
 * +---------------+   |                                     |
 * | NOTE[2]       |   |                                     |
 * |(optional post |   |                                     |
 * |  resampler)   |   |                                     |
 * +-----*-*-------+   |                                     |
 * Step#4| ^ Step#3    |                                     |
 * <AEC> | |[L2][R2]...|                                     |
 *       v |           |                       +----------+  |              <Near End>
 * +-----*-*--------+  |  Step#2'              | CPU DAI1 |  |  [L2][R2]...  +-----+
 * | Input Stream   *<-------------------------*          *<-----------------* MIC |
 * +-----*----------+  |                       +----------+  |               +-----+
 *   <Far End Out>     |                                     |
 *
 * NOTE[1]: A session is enabled with effect "Reference Cache", and is bound to
 *          an output stream in an output thread.
 * <postprocess>
 *     <stream type="voice_call">
 *          <!-- ... -->
 *          <apply effect="preproc_ref_sw_alp_playback"/>
 *     </stream>
 * </postprocess>
 *
 * NOTE[2]: The other session is enabled with effect "Aloop Capture" and one of
 *          the "AEC", and is bound to an input stream in an input thread.
 *          The input thread will use AEC to process with data [L1][R1]... from
 *          <Far End In> and [L2][R2]... from <Near End>.
 * <preprocess>
 *     <stream type="voice_communication">
 *          <!-- <apply effect="preproc_aec_normal"/> -->
 *          <!-- <apply effect="preproc_aec_delay"/> -->
 *          <!-- <apply effect="preproc_aec_array_reset"/> -->
 *          <!-- ... -->
 *          <apply effect="preproc_ref_sw_alp_capture"/>
 *     </stream>
 * </preprocess>
 */

#define SWLOOP_BUFFER_FRAME_COUNT       8

struct swloop {
    struct resampler_itfe *resampler;
    struct resampler_buffer_provider provider;
    void(*converter)(int16_t *dst, const int16_t *src, size_t count);
    pthread_mutex_t lock;
    pthread_mutex_t buffer_lock;
    unsigned int rate_in;
    unsigned int rate_out;
    unsigned int channels_in;
    unsigned int channels_out;
    unsigned int frames_in;
    unsigned int frames_out;
    unsigned int frames_left;
    unsigned int frames_total;
    unsigned int frames_offset;
    unsigned int bytes_in;
    int16_t *buffer_raw;
    int16_t *buffer_dequeued;
    int16_t *buffer_processed;
    int16_t *buffer_converted;
    bool playback_initialized;
    bool capture_initialized;
};

struct swloop swloop = {
    .resampler = NULL,
    .lock = PTHREAD_MUTEX_INITIALIZER,
    .buffer_lock = PTHREAD_MUTEX_INITIALIZER,
    .rate_in = 0,
    .rate_out = 0,
    .channels_in = 0,
    .channels_out = 0,
    .frames_in = 0,
    .frames_out = 0,
    .frames_left = 0,
    .frames_total = 0,
    .frames_offset = 0,
    .buffer_raw = NULL,
    .buffer_dequeued = NULL,
    .buffer_processed = NULL,
    .buffer_converted = NULL,
    .playback_initialized = false,
    .capture_initialized = false,
};

static size_t inline roundup_16(size_t frames)
{
    return ((frames + 15) / 16) * 16;
}

static void inline swloop_enqueue_buffer(int16_t *buffer)
{
    if (swloop.frames_offset < SWLOOP_BUFFER_FRAME_COUNT) {
        size_t offset;

        /*
         * If the raw buffer is not full, enqueue the stream to the next frame.
         *
         * Take a buffer with 4 frames for example:
         * Enqueue [x3] to the next frame, [x1][x2][z][z] -> [x1][x2][x3][z]
         * Enqueue [x4] to the next frame, [x1][x2][x3][z] -> [x1][x2][x3][x4]
         *
         * Where [x1...4] indicate the frames to be consumed, [z] indicate the
         * frame is cleared and populated with zero.
         */
        offset = swloop.frames_offset * swloop.bytes_in;
        memcpy((int8_t *)swloop.buffer_raw + offset, buffer, swloop.bytes_in);

        /* Move to the next frame. */
        swloop.frames_offset++;
    } else {
        size_t size;
        size_t offset;

        /*
         * If the raw buffer is full, drop the first frame, move the remain
         * frames to the top, and enqueue the stream to the last frame.
         *
         * Take a buffer with 4 frames for example:
         * Enqueue [x5] to the next frame,
         * [x1][x2][x3][x4] -> [x2][x3][x4][x4] -> [x2][x3][x4][x5]
         *
         * Where [x1...5] indicate the frames to be consumed, [z] indicate the
         * frame is cleared and populated with zero.
         */
        size = (SWLOOP_BUFFER_FRAME_COUNT - 1) * swloop.bytes_in;
        offset = swloop.bytes_in;
        memmove(swloop.buffer_raw, (int8_t *)swloop.buffer_raw + offset, size);
        memcpy((int8_t *)swloop.buffer_raw + size, buffer, swloop.bytes_in);
    }
}

static void inline swloop_dequeue_buffer(void)
{
    if (swloop.frames_offset > 0) {
        size_t size;

        /* Get the first frame. */
        memcpy(swloop.buffer_dequeued, swloop.buffer_raw, swloop.bytes_in);

        /*
         * Drop the first frame, move the left frames to the top, and clear the
         * last frame.
         *
         * Take a buffer with 4 frames for example:
         * [x1][x2][x3][x4] -> [x2][x3][x4][x4] -> [x2][x3][x4][z]
         * Where [x1...4] indicate the frames to be consumed, [z] indicate the
         * frame is cleared and populated with zero.
         */
        size = (SWLOOP_BUFFER_FRAME_COUNT - 1) * swloop.bytes_in;
        memmove(swloop.buffer_raw, (int8_t *)swloop.buffer_raw + swloop.bytes_in, size);
        memset((int8_t *)swloop.buffer_raw + size, 0, swloop.bytes_in);

        /* Move to the previous frame. */
        swloop.frames_offset--;
    } else {
        memset(swloop.buffer_dequeued, 0, swloop.bytes_in);
    }
}

static int inline __swloop_next_buffer(int16_t **buffer, size_t *frames)
{
    int samples_consumed;

    if (!swloop.frames_left) {
        swloop_dequeue_buffer();

        swloop.frames_left = swloop.frames_in;
        swloop.frames_total = swloop.frames_in;
    }

    samples_consumed = (swloop.frames_total - swloop.frames_left) * swloop.channels_in;
    *buffer = swloop.buffer_dequeued + samples_consumed;
    *frames = (*frames > swloop.frames_left) ? swloop.frames_left : *frames;

    return 0;
}

static int swloop_next_buffer(struct resampler_buffer_provider *provider,
                             struct resampler_buffer* buffer)
{
    return __swloop_next_buffer(&buffer->i16, &buffer->frame_count);
}

static void inline __swloop_consume_buffer(int frames)
{
    swloop.frames_left -= frames;
}

static void swloop_consume_buffer(struct resampler_buffer_provider *provider,
                                 struct resampler_buffer* buffer)
{
    __swloop_consume_buffer(buffer->frame_count);
}

static int swloop_obtain_buffer_concat(audio_buffer_t *buffer)
{
    int16_t *tmp;
    size_t frames_total = buffer->frameCount;
    size_t frames_requested = 0;
    size_t frames_remain;
    size_t bytes_requested;
    size_t bytes_remain;
    int ret;

    while (frames_requested < frames_total) {
        bytes_requested = frames_requested *
                          audio_bytes_per_frame(swloop.channels_in, AUDIO_FORMAT_PCM_16_BIT);
        frames_remain = frames_total - frames_requested;

        if (swloop.resampler) {
            tmp = (int16_t *)((char *)swloop.buffer_processed + bytes_requested);
            ret = swloop.resampler->resample_from_provider(swloop.resampler,
                                                           tmp,
                                                           &frames_remain);
            if (ret)
                return ret;

        } else {
            ret = __swloop_next_buffer(&tmp, &frames_remain);
            if (ret)
                return ret;

            if (frames_remain) {
                bytes_remain = frames_remain *
                               audio_bytes_per_frame(swloop.channels_in, AUDIO_FORMAT_PCM_16_BIT);
                memcpy((char *)swloop.buffer_processed + bytes_requested, tmp, bytes_remain);
            }

            __swloop_consume_buffer(frames_remain);
        }

        frames_requested += frames_remain;
    }

    if (swloop.converter)
        swloop.converter(swloop.buffer_converted, swloop.buffer_processed, frames_requested);

    buffer->frameCount = frames_requested;
    buffer->s16 = swloop.buffer_processed;

    return 0;
}

static int swloop_obtain_buffer_raw(audio_buffer_t *buffer)
{
    swloop_dequeue_buffer();

    if (swloop.converter) {
        swloop.converter(swloop.buffer_converted, swloop.buffer_dequeued, swloop.frames_out);

        buffer->frameCount = swloop.frames_out;
        buffer->s16 = swloop.buffer_converted;
    } else {
        buffer->frameCount = swloop.frames_out;
        buffer->s16 = swloop.buffer_dequeued;
    }

    return 0;
}

static int swloop_init_common(void)
{
    size_t size;
    size_t rsmp_frames_out;
    int ret;

    if (swloop.rate_out != swloop.rate_in) {
        /* Create resampler */
        swloop.provider.get_next_buffer = swloop_next_buffer;
        swloop.provider.release_buffer = swloop_consume_buffer;
        ret = create_resampler(swloop.rate_in,
                               swloop.rate_out,
                               swloop.channels_in,
                               RESAMPLER_QUALITY_DEFAULT,
                               &swloop.provider,
                               &swloop.resampler);
        if (ret) {
            ALOGE("%s: failed to create resampler", __func__);
            goto err;
        }

        rsmp_frames_out = swloop.frames_in * swloop.rate_out / swloop.rate_in;
        rsmp_frames_out = roundup_16(rsmp_frames_out);
        size = rsmp_frames_out *
               audio_bytes_per_frame(swloop.channels_in, AUDIO_FORMAT_PCM_16_BIT);
        swloop.buffer_processed = malloc(size);
        if (!swloop.buffer_processed) {
            ALOGE("%s: failed to allocate processed buffer", __func__);
            ret = -ENOMEM;
            goto err;
        }
    }

    if (swloop.channels_out != swloop.channels_in) {
        if ((swloop.channels_out == 1) && (swloop.channels_in == 2)) {
            swloop.converter = downmix_to_mono_i16_from_stereo_i16;
        } else if ((swloop.channels_out == 1) && (swloop.channels_in == 2)) {
            swloop.converter = upmix_to_stereo_i16_from_mono_i16;
        }

        if (!swloop.converter) {
            ALOGE("%s: unsupported channel conversion, in %d, out %d", __func__,
                  swloop.channels_in, swloop.channels_out);
            ret = -EINVAL;
            goto err;
        }

        size = swloop.frames_out *
               audio_bytes_per_frame(swloop.channels_out, AUDIO_FORMAT_PCM_16_BIT);
        swloop.buffer_converted = malloc(size);
        if (!swloop.buffer_converted) {
            ALOGE("%s: failed to allocate converted buffer", __func__);
            ret = -ENOMEM;
            goto err;
        }
    }

    return 0;

err:
    if (swloop.resampler) {
        release_resampler(swloop.resampler);
        swloop.resampler = NULL;
    }

    if (swloop.buffer_processed) {
        free(swloop.buffer_processed);
        swloop.buffer_processed = NULL;
    }

    swloop.converter = NULL;

    if (swloop.buffer_converted) {
        free(swloop.buffer_converted);
        swloop.buffer_converted = NULL;
    }

    return ret;
}

static void swloop_release_common(void)
{
    swloop.frames_left = 0;
    swloop.frames_total = 0;
    swloop.frames_offset = 0;
    swloop.converter = NULL;

    if (swloop.resampler) {
        release_resampler(swloop.resampler);
        swloop.resampler = NULL;
    }

    if (swloop.buffer_processed) {
        free(swloop.buffer_processed);
        swloop.buffer_processed = NULL;
    }

    if (swloop.buffer_converted) {
        free(swloop.buffer_converted);
        swloop.buffer_converted = NULL;
    }
}

int swloop_init_playback(int rate, int channels, int frames)
{
    size_t size;
    int ret;

    pthread_mutex_lock(&swloop.lock);

    if (swloop.playback_initialized) {
        ALOGE("%s: playback is in used", __func__);
        ret = -EBUSY;
        goto err;
    }

    swloop.rate_in = rate;
    swloop.channels_in = channels;
    swloop.frames_in = frames;
    swloop.bytes_in = frames * audio_bytes_per_frame(channels, AUDIO_FORMAT_PCM_16_BIT);

    size = swloop.bytes_in * SWLOOP_BUFFER_FRAME_COUNT;
    swloop.buffer_raw = malloc(size);
    if (!swloop.buffer_raw) {
        ALOGE("%s: failed to alloc raw buffer", __func__);
        pthread_mutex_unlock(&swloop.lock);
        ret = -ENOMEM;
        goto err;
    }

    /* Allocate the buffer to cache stream in the raw buffer. */
    size = swloop.bytes_in;
    swloop.buffer_dequeued = malloc(size);
    if (!swloop.buffer_dequeued) {
        ALOGE("%s: failed to allocate dequeued buffer", __func__);
        free(swloop.buffer_raw);
        ret = -ENOMEM;
        goto err;
    }

    if (swloop.capture_initialized) {
        ret = swloop_init_common();
        if (ret) {
            ALOGE("%s: failed to init common", __func__);
            goto err;
        }
    }

    swloop.playback_initialized = true;

    pthread_mutex_unlock(&swloop.lock);

    return 0;

err:
    swloop.rate_in = 0;
    swloop.channels_in = 0;
    swloop.frames_in = 0;
    swloop.bytes_in = 0;

    if (swloop.buffer_raw) {
        free(swloop.buffer_raw);
        swloop.buffer_raw = NULL;
    }

    if (swloop.buffer_dequeued) {
        free(swloop.buffer_dequeued);
        swloop.buffer_dequeued = NULL;
    }

    pthread_mutex_unlock(&swloop.lock);

    return ret;
}

void swloop_release_playback(void)
{
    pthread_mutex_lock(&swloop.lock);

    swloop.rate_in = 0;
    swloop.channels_in = 0;
    swloop.frames_in = 0;
    swloop.bytes_in = 0;

    if (swloop.buffer_raw) {
        free(swloop.buffer_raw);
        swloop.buffer_raw = NULL;
    }

    if (swloop.buffer_dequeued) {
        free(swloop.buffer_dequeued);
        swloop.buffer_dequeued = NULL;
    }

    swloop.playback_initialized = false;

    if (!swloop.capture_initialized)
        swloop_release_common();

    pthread_mutex_unlock(&swloop.lock);
}

int swloop_init_capture(int rate, int channels, int frames)
{
    int ret;

    pthread_mutex_lock(&swloop.lock);

    if (swloop.capture_initialized) {
        ALOGE("%s: capture is in used", __func__);
        ret = -EBUSY;
        goto err;
    }

    swloop.rate_out = rate;
    swloop.channels_out = channels;
    swloop.frames_out = frames;

    if (swloop.playback_initialized) {
        ret = swloop_init_common();
        if (ret) {
            ALOGE("%s: failed to init common", __func__);
            goto err;
        }
    }

    swloop.capture_initialized = true;

    pthread_mutex_unlock(&swloop.lock);

    return 0;

err:

    swloop.rate_out = 0;
    swloop.channels_out = 0;
    swloop.frames_out = 0;

    pthread_mutex_unlock(&swloop.lock);

    return ret;
}

void swloop_release_capture(void)
{
    pthread_mutex_lock(&swloop.lock);

    swloop.rate_out = 0;
    swloop.channels_out = 0;
    swloop.frames_out = 0;

    swloop.capture_initialized = false;

    if (!swloop.playback_initialized)
        swloop_release_common();

    pthread_mutex_unlock(&swloop.lock);
}

int swloop_cache_buffer(audio_buffer_t *buffer)
{
    pthread_mutex_lock(&swloop.lock);

    if (swloop.frames_in != buffer->frameCount) {
        ALOGE("%s: got %zu frames, expected %d", __func__, buffer->frameCount, swloop.frames_in);
        pthread_mutex_unlock(&swloop.lock);
        return -EINVAL;
    }

    pthread_mutex_unlock(&swloop.lock);

    pthread_mutex_lock(&swloop.buffer_lock);

    swloop_enqueue_buffer(buffer->raw);

    pthread_mutex_unlock(&swloop.buffer_lock);

    return 0;
}

int swloop_obtain_buffer(audio_buffer_t *buffer)
{
    int ret;

    pthread_mutex_lock(&swloop.buffer_lock);

    if (swloop.playback_initialized) {
        if (swloop.resampler)
            ret = swloop_obtain_buffer_concat(buffer);
        else
            ret = swloop_obtain_buffer_raw(buffer);

        if (ret) {
            buffer->frameCount = 0;
            buffer->s16 = NULL;
        }
    } else {
        buffer->frameCount = 0;
        buffer->s16 = NULL;
    }

    pthread_mutex_unlock(&swloop.buffer_lock);

    return 0;
}
