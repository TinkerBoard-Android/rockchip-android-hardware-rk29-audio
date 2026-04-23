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

#define LOG_TAG "preproc-profile"
// #define LOG_NDEBUG 0

#include <errno.h>
#include <string.h>
#include <cutils/log.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <rkaudio_preprocess.h>
#include "profile.h"
#include "preprocess.h"

int profile_init(struct profile *profile, int rate, int frames, int channels_src, int channels_ref,
                 uint32_t enabled_mask)
{
    int channels = channels_src + channels_ref;

    if (channels != NUM_CHANNEL) {
        ALOGE("%s: got total number of channels %d, expected %d", __func__, channels, NUM_CHANNEL);
        return -EINVAL;
    }

    if (channels_ref != NUM_REF_CHANNEL) {
        ALOGE("%s: got reference channels %d, expected %d", __func__, channels_ref,
              NUM_REF_CHANNEL);
        return -EINVAL;
    }

    profile->rate = rate;
    profile->frames = frames;
    profile->channels_src = channels_src;
    profile->channels_ref = channels_ref;
    profile->channels = channels;
    profile_dump(profile);

    return 0;
}

void profile_release(struct profile *profile)
{
    profile->rate = 0;
    profile->frames = 0;
    profile->channels_src = 0;
    profile->channels_ref = 0;
    profile->channels = 0;
}

void profile_dump(struct profile *profile)
{
    if (!profile)
        return;

    ALOGV("rate: %d", profile->rate);
    ALOGV("frames: %d", profile->frames);
    ALOGV("chanels: %d", profile->channels);
    ALOGV("channels_src: %d", profile->channels_src);
    ALOGV("channels_ref: %d", profile->channels_ref);
}
