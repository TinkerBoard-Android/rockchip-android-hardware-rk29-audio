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

#define LOG_TAG "audio_hw_hfp"

/*#define LOG_NDEBUG 0*/
#define LOG_NDDEBUG 0

#include "audio_hw.h"
#include "audio_hw_hfp.h"

const char *up_in_file = "/data/misc/audioserver/up_in.pcm";
const char *up_out_file ="/data/misc/audioserver/up_out.pcm";
const char *dl_in_file = "/data/misc/audioserver/dl_in.pcm";
const char *dl_out_file = "/data/misc/audioserver/dl_out.pcm";

/* For HFP BT Call */
struct pcm_config config_hfp_downlink_in = {    //BT in
    .channels = AUDIO_HFP_CHANNEL,
    .rate = AUDIO_SPEAKER_RATE_48K,
    .period_size = AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION / 1000,
    .period_count = AUDIO_HFP_PERIOD_COUNT,
    .format = PCM_FORMAT_S16_LE,
};

struct pcm_config config_hfp_uplink_out = {     // BT out
    .channels = AUDIO_HFP_CHANNEL,
    .rate = AUDIO_SPEAKER_RATE_48K,
    .period_size = AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION / 1000,
    .period_count = AUDIO_HFP_PERIOD_COUNT,
    .format = PCM_FORMAT_S16_LE,
    .start_threshold = (AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION / 1000) * 2,
};

struct pcm_config config_hfp_downlink_out = {   // speak out
    .channels = AUDIO_HFP_CHANNEL,
    .rate = AUDIO_SPEAKER_RATE_48K,
    .period_size = AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION /1000,
    .period_count = AUDIO_HFP_PERIOD_COUNT,
    .format = PCM_FORMAT_S16_LE,
    .start_threshold = (AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION / 1000) * 2,
};

struct pcm_config config_hfp_uplink_in = {      // mic in
    .channels = AUDIO_HFP_CHANNEL,
    .rate = AUDIO_SPEAKER_RATE_48K,
    .period_size = AUDIO_SPEAKER_RATE_48K * AUDIO_HFP_PERIOD_DURATION /1000,
    .period_count = AUDIO_HFP_PERIOD_COUNT,
    .format = PCM_FORMAT_S16_LE,
};

/**
  * @brief stereo_lr_mix
  * left & right channel right mix data
  *
  * @param  indata bytes
  * @author alvis
  */
#define INT16_MIN (-32768)
#define INT16_MAX (32767)
void stereo_lr_mix(void * indata, int bytes)
{
   int i = 0;
   float channell = 0.0;
   float channelr = 0.0;
   float channelmix = 0.0;
   short *buffer = (short *)indata;

   for (i = 0; i < bytes / 2 ; i = i + 2) {
       channell = (float)(((short *)buffer)[i]);
       channelr = (float)(((short *)buffer)[i + 1]);
       if ((channell > 0.0) && (channelr > 0.0)) {
            channelmix = (channell + channelr) - ((channell * channelr) / INT16_MAX);
       } else if ((channell < 0.0) && (channelr < 0.0)) {
            channelmix = (channell + channelr) - ((channell * channelr) / INT16_MIN);
       } else {
            channelmix = channell + channelr;
       }
            ((short *)buffer)[i] = ((short *)buffer)[i + 1] = (short)channelmix;
    }
}

static int audio_hfp_software_apply_volume(struct audio_device *adev, void *buffer, int bytes)
{
    int16_t *int16_buffer = (int16_t *)buffer;
    size_t int16_size = bytes / sizeof(int16_t);

    for (int i = 0; i < int16_size; i++) {
        float multiplied = int16_buffer[i] * adev->hfp.hfp_volume;
        if (multiplied > INT16_MAX) {
            int16_buffer[i] = INT16_MAX;
        } else if (multiplied < INT16_MIN) {
            int16_buffer[i] = INT16_MIN;
        } else {
            int16_buffer[i] = (int16_t)multiplied;
        }
    }

    return 0;
}

static int audio_hfp_software_apply_mute(struct audio_device *adev, void *buffer, int bytes)
{
    if (adev->hfp.hfp_mute)
        memset(buffer, 0x00, bytes);

    return 0;
}

static int audio_hfp_free_link(struct audio_device *adev, struct audio_hfp_link *link)
{

    if (!adev || !link)
        return -EINVAL;

    if (link->streamIn.stream)
        pcm_close(link->streamIn.stream);

    if (link->streamOut.stream)
        pcm_close(link->streamOut.stream);

    if (link->streamIn.dump_file != 0) {
        fclose(link->streamIn.dump_file);
        link->streamIn.dump_file = NULL;
    }

    if (link->streamOut.dump_file != 0) {
        fclose(link->streamOut.dump_file);
        link->streamOut.dump_file = NULL;
    }

    if (link->resampler) {
        release_resampler(link->resampler);
        link->resampler = NULL;
    }

    link->streamIn.config = NULL;
    link->streamOut.config = NULL;

    return 0;
}

static int audio_hfp_debug_dump(struct audio_hfp_stream *pStream, void *data, unsigned int bytes)
{

    property_get("vendor.audio.dump.hfp", pStream->enable_dump, "0");

    if (atoi(pStream->enable_dump))
    {
        if (pStream->dump_file == NULL) {
             if ((pStream->dump_file = fopen(pStream->dump_name, "wb+")) == NULL) {
                 ALOGE("%s() open %s failed! reason:%s \n", __func__, pStream->dump_name, strerror(errno));
             }
         } else {
             fwrite(data, bytes, 1, pStream->dump_file);
             fflush(pStream->dump_file);
        }
    } else {
         if (pStream->dump_file) {
             fclose(pStream->dump_file);
             pStream->dump_file = NULL;
         }
    }

    return 0;
}

/* BT out <-- rk soc in */
static void* audio_hfp_run_uplink(void * args)
{
    int ret;
    struct audio_device * adev = (struct audio_device *)args;
    struct audio_hfp_link *pLink;
    struct audio_hfp_stream *pStreamIn;
    struct audio_hfp_stream *pStreamOut;
    void *raw_data = NULL, *resampler_data = NULL;

    if (!adev)
        return NULL;

    pLink = &adev->hfp.up_link;
    pStreamIn = &pLink->streamIn;
    pStreamOut = &pLink->streamOut;

    unsigned int resampler_in_bytes =
            pStreamIn->config->period_size *
            pStreamIn->config->channels *
            pcm_format_to_bits(pStreamIn->config->format) / 8;

    unsigned int resampler_out_bytes =
            pStreamOut->config->period_size *
            pStreamOut->config->channels *
            pcm_format_to_bits(pStreamOut->config->format) / 8;


    raw_data = (void *)malloc(resampler_in_bytes);
    if (raw_data == NULL) {
        ALOGE("%s: failed to allocate %d", __func__, resampler_in_bytes);
        goto done;
    }

    resampler_data = (void *)malloc(resampler_out_bytes);
    if (resampler_data == NULL) {
        ALOGE("%s: failed to allocate %d", __func__, resampler_out_bytes);
        goto done;
    }

    ALOGI("%s() open pcmC%dD%dc, period byte: %d", __func__,
        pStreamIn->card, pStreamIn->device, resampler_in_bytes);
    ALOGI("%s() rate: %d, frames: %d, count: %d", __func__,
        pStreamIn->config->rate, pStreamIn->config->period_size,pStreamIn->config->period_count);

    ALOGI("%s() open pcmC%dD%dp, period byte: %d", __func__,
        pStreamOut->card, pStreamOut->device, resampler_out_bytes);
    ALOGI("%s() rate: %d, frames: %d, count: %d", __func__,
        pStreamOut->config->rate, pStreamOut->config->period_size,pStreamOut->config->period_count);

    pStreamIn->stream = pcm_open(pStreamIn->card, pStreamIn->device, PCM_IN, pStreamIn->config);
    if (!pStreamIn->stream || !pcm_is_ready(pStreamIn->stream)) {
        ALOGE("%s() unable to open pcmC%dD%dc (%s)\n",
               __func__, pStreamIn->card, pStreamIn->device, pcm_get_error(pStreamIn->stream));
        goto done;
    }

    pStreamOut->stream = pcm_open(pStreamOut->card, pStreamOut->device, PCM_OUT, pStreamOut->config);
    if (!pStreamOut->stream || !pcm_is_ready(pStreamOut->stream)) {
        ALOGE("%s() unable to open pcmC%dD%dp (%s)\n",
                __func__, pStreamOut->card, pStreamOut->device, pcm_get_error(pStreamIn->stream));
        goto done;
    }

    ALOGD("%s() uplink start data transfer!", __func__);
    while (adev->hfp.hfp_enable) {

        /* rk soc in --> BT out */
        ret = pcm_read(pStreamIn->stream, raw_data, resampler_in_bytes);
        if (ret != 0){
            ALOGE("%s up_in pcm_read failed! error:%d", __func__, ret);
            break;
        }

       audio_hfp_debug_dump(pStreamIn, raw_data, resampler_in_bytes);

       stereo_lr_mix(raw_data, resampler_in_bytes);
       audio_hfp_software_apply_mute(adev, raw_data, resampler_in_bytes);

#ifdef AUDIO_3A
       ret = adev->hfp.rk_effect->quueCaputureBuffer(raw_data, resampler_in_bytes);
       if (ret < 0) {
           break;
       }

       ret = adev->hfp.rk_effect->getCapureBuffer(raw_data, resampler_in_bytes);
       if (ret < 0)
           memset(raw_data, 0x00, resampler_out_bytes);
#endif

#if 0
       /* 48KHz resampling 16KHz*/
       pLink->resampler->resample_from_input(
                                pLink->resampler,
                                (int16_t *)raw_data,
                                (size_t *)&pStreamIn->config->period_size,
                                (int16_t *)resampler_data,
                                (size_t *)&pStreamOut->config->period_size);
#else
        memcpy(resampler_data, raw_data, resampler_out_bytes);
#endif

        ret = pcm_write(pStreamOut->stream, resampler_data, resampler_out_bytes);
        if (ret != 0){
            ALOGE("%s up_out pcm_write failed! error:%d", __func__, ret);
            break;
        }

        audio_hfp_debug_dump(pStreamOut, resampler_data, resampler_out_bytes);
    }

    ALOGD("%s: uplink exit the data transfer cycle!", __func__);
done:

    if (raw_data) {
        free(raw_data);
        raw_data = NULL;
    }
    if (resampler_data) {
        free(resampler_data);
        resampler_data = NULL;
    }

    audio_hfp_free_link(adev, pLink);
    pthread_exit(NULL);

    return NULL;
}

/* BT in --> rk soc out */
static void* audio_hfp_run_downlink(void * args)
{
    int ret;
    struct audio_device * adev = (struct audio_device *)args;
    struct audio_hfp_link *pLink;
    struct audio_hfp_stream *pStreamIn;
    struct audio_hfp_stream *pStreamOut;
    void *raw_data = NULL, *resampler_data = NULL;

    if (!adev)
        return NULL;

    pLink = &adev->hfp.dl_link;
    pStreamIn = &pLink->streamIn;
    pStreamOut = &pLink->streamOut;

    unsigned int resampler_in_bytes =
            pStreamIn->config->period_size *
            pStreamIn->config->channels *
            pcm_format_to_bits(pStreamIn->config->format) / 8;

    unsigned int resampler_out_bytes =
            pStreamOut->config->period_size *
            pStreamOut->config->channels *
            pcm_format_to_bits(pStreamOut->config->format) / 8;

    raw_data = (void *)malloc(resampler_in_bytes);
    if (raw_data == NULL) {
        ALOGE("%s: failed to allocate %d", __func__, resampler_in_bytes);
        goto done;
    }

    resampler_data = (void *)malloc(resampler_out_bytes);
    if (resampler_data == NULL) {
        ALOGE("%s: failed to allocate %d", __func__, resampler_out_bytes);
        goto done;
    }

    ALOGI("%s() open pcmC%dD%dc, period byte: %d", __func__,
        pStreamIn->card, pStreamIn->device, resampler_in_bytes);
    ALOGI("%s() rate: %d, frames: %d, count: %d", __func__,
        pStreamIn->config->rate, pStreamIn->config->period_size,pStreamIn->config->period_count);

    ALOGI("%s() open pcmC%dD%dp, period byte: %d", __func__,
        pStreamOut->card, pStreamOut->device, resampler_out_bytes);
    ALOGI("%s() rate: %d, frames: %d, count: %d", __func__,
        pStreamOut->config->rate, pStreamOut->config->period_size, pStreamOut->config->period_count);

    pStreamIn->stream = pcm_open(pStreamIn->card, pStreamIn->device, PCM_IN, pStreamIn->config);
    if (!pStreamIn->stream || !pcm_is_ready(pStreamIn->stream)) {
        ALOGE("%s() unable to open pcmC%dD%dc (%s)\n",
               __func__, pStreamIn->card, pStreamIn->device, pcm_get_error(pStreamIn->stream));
        goto done;
    }

    pStreamOut->stream = pcm_open(pStreamOut->card, pStreamOut->device, PCM_OUT, pStreamOut->config);
    if (!pStreamOut->stream || !pcm_is_ready(pStreamOut->stream)) {
        ALOGE("%s() unable to open pcmC%dD%dp (%s)\n",
                __func__, pStreamOut->card, pStreamOut->device, pcm_get_error(pStreamIn->stream));
        goto done;
    }

    ALOGD("%s() downlink start data transfer!", __func__);
    while (adev->hfp.hfp_enable) {

        /* BT in --> rk soc out */
        ret = pcm_read(pStreamIn->stream, raw_data, resampler_in_bytes);
        if (ret != 0) {
            ALOGE("%s dl_in pcm_read failed! error:%d", __func__, ret);
            break;
        }

        audio_hfp_debug_dump(pStreamIn, raw_data, resampler_in_bytes);

        stereo_lr_mix(raw_data, resampler_in_bytes);
        audio_hfp_software_apply_volume(adev, raw_data, resampler_in_bytes);
#if 0
        /* 16KHz resampling 48KHz*/
        pLink->resampler->resample_from_input(
                                    pLink->resampler,
                                    (int16_t *)raw_data,
                                    (size_t *)&pStreamIn->config->period_size,
                                    (int16_t *)resampler_data,
                                    (size_t *)&pStreamOut->config->period_size);
#else
        memcpy(resampler_data, raw_data, resampler_out_bytes);
#endif

#ifdef AUDIO_3A
        ret = adev->hfp.rk_effect->queuePlaybackBuffer(resampler_data, resampler_out_bytes);
        if (ret < 0) {
            break;
        }

        ret = adev->hfp.rk_effect->getPlaybackBuffer(resampler_data, resampler_out_bytes);
        if (ret < 0)
            memset(resampler_data, 0x00, resampler_out_bytes);
#endif

        ret = pcm_write(pStreamOut->stream, resampler_data, resampler_out_bytes);
        if (ret != 0) {
            ALOGE("%s dl_out pcm_write failed! error:%d", __func__, ret);
            break;
        }

        audio_hfp_debug_dump(pStreamOut, resampler_data, resampler_out_bytes);
    }

    ALOGD("%s: downlink exit data transfer cycle!", __func__);
done:

    if (raw_data){
        free(raw_data);
        raw_data = NULL;
    }
    if (resampler_data) {
        free(resampler_data);
        resampler_data = NULL;
    }

    audio_hfp_free_link(adev, pLink);
    pthread_exit(NULL);

    return NULL;
}

int audio_hfp_run(struct audio_device *adev)
{
    int ret;
    pthread_t uplink_thr;
    pthread_t downlink_thr;
    struct audio_hfp *hfp = &adev->hfp;

    hfp->hfp_enable = true;

    /* set default sample rate */
    audio_hfp_set_sample_rate(adev, AUDIO_HFP_RATE_16K);

    hfp->dl_link.streamIn.config = &config_hfp_downlink_in;
    hfp->dl_link.streamOut.config = &config_hfp_downlink_out;
    hfp->up_link.streamIn.config = &config_hfp_uplink_in;
    hfp->up_link.streamOut.config = & config_hfp_uplink_out;

    hfp->dl_link.streamIn.dump_name = dl_in_file;
    hfp->dl_link.streamOut.dump_name = dl_out_file;
    hfp->up_link.streamIn.dump_name = up_in_file;
    hfp->up_link.streamOut.dump_name = up_out_file;

#ifdef AUDIO_3A
    ALOGD("3a process has opened, try to create 3a process!");
    hfp->rk_effect = rk_voiceprocess_create(config_hfp_downlink_out.rate,
                                    config_hfp_downlink_out.channels,
                                    config_hfp_uplink_in.rate,
                                    config_hfp_uplink_in.channels);
    if (hfp->rk_effect == NULL) {
        ALOGE("crate voice process failed!");
        return 0;
    }

    hfp->rk_effect->start();
#endif

    ret = create_resampler(
            hfp->dl_link.streamIn.config->rate,
            hfp->dl_link.streamOut.config->rate,
            2, RESAMPLER_QUALITY_DEFAULT, NULL, &hfp->dl_link.resampler);
    if (ret != 0) {
        hfp->dl_link.resampler = NULL;
        ALOGE("%s() failure to create resampler %d", __func__, ret);
        goto done;
    }

    ret = create_resampler(
            hfp->up_link.streamIn.config->rate,
            hfp->up_link.streamOut.config->rate,
            2, RESAMPLER_QUALITY_DEFAULT, NULL, &hfp->up_link.resampler);
    if (ret != 0) {
        hfp->up_link.resampler = NULL;
        ALOGE("%s() failure to create resampler %d", __func__, ret);
        goto done;
    }

    pthread_create(&downlink_thr, NULL, &audio_hfp_run_downlink, adev);
    pthread_create(&uplink_thr, NULL, &audio_hfp_run_uplink, adev);
    pthread_detach(downlink_thr);
    pthread_detach(uplink_thr);

done:
    /* FIXME: release resources */

    return 0;
}

int audio_hfp_stop(struct audio_device *adev)
{
    adev->hfp.hfp_enable = false;
    return 0;
}

int audio_hfp_set_sample_rate(struct audio_device *adev, unsigned int rate)
{

    ALOGD("%s(): set hfp sample rate to %d\n", __func__, rate);
    switch(rate) {
        case AUDIO_HFP_RATE_8K: {
            adev->hfp.dl_link.streamIn.card = AUDIO_HFP_BT_CARD_8K;
            adev->hfp.dl_link.streamIn.device = AUDIO_HFP_BT_DEV;
            adev->hfp.dl_link.streamOut.card = AUDIO_HFP_SOC_CARD;
            adev->hfp.dl_link.streamOut.device = AUDIO_HFP_SOC_DEV;

            adev->hfp.up_link.streamIn.card = AUDIO_HFP_SOC_CARD;
            adev->hfp.up_link.streamIn.device = AUDIO_HFP_SOC_DEV;
            adev->hfp.up_link.streamOut.card = AUDIO_HFP_BT_CARD_8K;
            adev->hfp.up_link.streamOut.device = AUDIO_HFP_BT_DEV;
        } break;

        case AUDIO_HFP_RATE_16K: {
            adev->hfp.dl_link.streamIn.card = AUDIO_HFP_BT_CARD_16K;
            adev->hfp.dl_link.streamIn.device = AUDIO_HFP_BT_DEV;
            adev->hfp.dl_link.streamOut.card = AUDIO_HFP_SOC_CARD;
            adev->hfp.dl_link.streamOut.device = AUDIO_HFP_SOC_DEV;

            adev->hfp.up_link.streamIn.card = AUDIO_HFP_SOC_CARD;
            adev->hfp.up_link.streamIn.device = AUDIO_HFP_SOC_DEV;
            adev->hfp.up_link.streamOut.card = AUDIO_HFP_BT_CARD_16K;
            adev->hfp.up_link.streamOut.device = AUDIO_HFP_BT_DEV;
        } break;

        default:
            ALOGE("%s(): unsupported rate %d !!!\n", __func__, rate);
            break;
    }

    return 0;
}

int audio_hfp_set_volume(struct audio_device *adev, float volume)
{
    adev->hfp.hfp_volume = volume;
    return 0;
}

int audio_hfp_set_mute(struct audio_device *adev, int mute)
{
    adev->hfp.hfp_mute = mute;
    return 0;
}

