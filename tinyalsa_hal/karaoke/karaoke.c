#include <stdlib.h>

#include "utils/audio_time.h"
#include "karaoke.h"
#include "rk_karaok.h"
#include "audio_hw.h"

static uint64_t timespecToUs(struct timespec *time) {
    return (uint64_t)time->tv_sec * 1000000 + (uint64_t)time->tv_nsec / 1000;
}


static void usToTimespec(uint64_t us, struct timespec *time) {
    time->tv_sec = us / 1000000;
    time->tv_nsec = (us % 1000000) * 1000;
}

static void karaoke_update_params(struct stream_out *out)
{
    char value[PROPERTY_VALUE_MAX];
    struct rk_karaok_attr karaok_attr;
    int karaok_mode = 0;
    int vocal_level = 0;
    int other_level = 0;

    /**
     * karaok vocal sperate mode:
     * 0: bypas
     * 1: vocal sperate
     */
    property_get("vendor.audio.vocal.mode", value, "0");
    karaok_mode = atoi(value);
    if (karaok_mode < 0)
        return;

    property_get("vendor.audio.seperate.vocal_level", value, "100");
    vocal_level = atoi(value);
    if (vocal_level < 0)
        vocal_level = 0;
    if (vocal_level > 100)
        vocal_level = 100;

    property_get("vendor.audio.seperate.other_level", value, "100");
    other_level = atoi(value);
    if (other_level < 0)
        other_level = 0;
    if (other_level > 100)
        other_level = 100;

    if (karaok_mode == out->current_karaok_mode &&
        vocal_level == out->current_vocal_level &&
        other_level == out->current_other_level)
        return;

    out->current_karaok_mode = karaok_mode;
    out->current_vocal_level = vocal_level;
    out->current_other_level = other_level;
    memset(&karaok_attr, 0, sizeof(struct rk_karaok_attr));
    karaok_attr.cmd = RK_KARAOK_CMD_MUSIC;
    switch (karaok_mode) {
        case 0:
            karaok_attr.music.volume.vocal_percent = vocal_level;
            karaok_attr.music.volume.guitar_percent = 100;
            karaok_attr.music.volume.drums_percent = 100;
            karaok_attr.music.volume.other_percent = other_level;
            break;
        case 1:
            karaok_attr.music.volume.vocal_percent = vocal_level;
            karaok_attr.music.volume.guitar_percent = 0;
            karaok_attr.music.volume.drums_percent = 0;
            karaok_attr.music.volume.other_percent = other_level;
            break;
        default:
            break;
    }

    rk_karaok_stream_set_attr(RK_KARAOK_STREAM_MUSIC, &karaok_attr);
}

int karaoke_stream_start(int card, int device, int index, struct stream_out *out)
{
    struct rk_karaok_strm_param strm_params;
    int ret = 0;

    memset(&strm_params, 0, sizeof(struct rk_karaok_strm_param));

    strm_params.enable = 1;
    strm_params.use_thread = 1;
    strm_params.chn_id = index;
    strm_params.card = card;
    strm_params.device = device;
    memcpy(&strm_params.cfg, &out->config, sizeof(struct pcm_config));
    strm_params.cfg.period_size = 384;
    strm_params.cfg.period_count = 2;
    ret = rk_karaok_stream_start(RK_KARAOK_STREAM_OUTPUT, &strm_params);
    out->started_karaok_chns[index] = 1;

    return ret;
}

int karaoke_stream_stop(int index, struct stream_out *out)
{
    if (out->started_karaok_chns[index]) {
        rk_karaok_stream_stop(RK_KARAOK_STREAM_OUTPUT, index);
        out->started_karaok_chns[index] = 0;
    }
    return 0;
}

int karaoke_stream_send_music(const void *buffer, size_t bytes, struct stream_out *out)
{
    int ret = 0;

    karaoke_update_params(out);
    ret = rk_karaok_send_music(buffer, bytes);

    return ret;
}

int karaoke_stream_get_presentation_position(
        struct stream_out *out, uint64_t *frames, struct timespec *timestamp)
{
    *frames = 0;
    usToTimespec(getRelativeUs(), timestamp);

    return 0;
}
