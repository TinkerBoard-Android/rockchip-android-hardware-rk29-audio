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


#ifndef RK_DSP_HAL_INTERFACE_H
#define RK_DSP_HAL_INTERFACE_H

#include <stdbool.h>
#include <hardware/hardware.h>

__BEGIN_DECLS

/**
 * The id of this module
 */
#define DSP_HARDWARE_MODULE_ID "librkdsp"

/**
 * Name of the dsp devices to open
 */
#define DSP_HARDWARE_INTERFACE "dsp_hw_if"


/**
 * Module versioning information for the Dsp hardware module, based on
 */
#define DSP_MODULE_API_VERSION_0_1 HARDWARE_MODULE_API_VERSION(0, 1)
#define DSP_MODULE_API_VERSION_CURRENT DSP_MODULE_API_VERSION_0_1

/* First generation of audio devices had version hardcoded to 0. all devices with versions < 1.0
 * will be considered of first generation API.
 */
#define DSP_DEVICE_API_VERSION_1_0 HARDWARE_DEVICE_API_VERSION(1, 0)
#define DSP_DEVICE_API_VERSION_CURRENT DSP_DEVICE_API_VERSION_1_0
/* Minimal dsp HAL version supported by the dsp framework */
#define DSP_DEVICE_API_VERSION_MIN DSP_DEVICE_API_VERSION_1_0
#define BUS_NAME_MEDIA              "bus0_media_out"
#define BUS_NAME_NAVIGATION         "bus1_navigation_out"
#define BUS_NAME_VOICE              "bus2_voice_command_out"
#define BUS_NAME_RING               "bus3_call_ring_out"
#define BUS_NAME_PHONE              "bus4_call_out"
#define BUS_NAME_SYS_NOTIFICATION   "bus6_notification_out"

#define BUS_NAME_ZONE_1             "bus100_audio_zone_1"
#define BUS_NAME_ZONE_2             "bus200_audio_zone_2"
#define BUS_NAME_ZONE_3             "bus300_audio_zone_3"

/*set volume for audio context*/
typedef enum {
    INVALID = 0,            /* Shouldn't be used */
    BUS_MUSIC,              /* Music playback */
    BUS_NAVIGATION,         /* Navigation directions */
    BUS_VOICE_TTS,          /* Voice tts session */
    BUS_VOICE_INTERACTION,  /* Voice interaction session */
    BUS_COMMUNICATION,      /* Communication session */
    BUS_NOTIFICATION_SYS,   /* Notifications and system sounds*/
    BUS_PHONE_RINGTONE,
    BUS_BT_MUSIC,
    BUS_RADIO,
    BUS_CHIME
} bus_address;

typedef struct{
    int32_t media_vol;
    int32_t navi_vol;
    int32_t voice_vol;
    int32_t phone_vol;
    int32_t sys_vol;
    int32_t carplay_vol;
    int32_t chime_vol;
    bool is_media_duck;
    bool is_navi_duck;
    bool is_voice_duck;
    bool is_phone_duck;
    bool is_sys_duck;
    bool is_carplay_duck;
} dsp_volume_t;

/**
 * Every hardware module must have a data structure named HAL_MODULE_INFO_SYM
 * and the fields of this data structure must begin with hw_module_t
 * followed by module specific information.
 */
typedef struct dsp_module {
    /**
     * Common methods of the DSP module.  This *must* be the first member of
     * dsp_module_t as users of this structure will cast a hw_module_t to
     * dsp_module_t pointer in contexts where it's known the hw_module_t references a
     * dsp_module_t.
     */
    struct hw_module_t common;
} dsp_module_t;

struct dsp_hw_device {
    /**
     *Common methods of the dsp device.  This *must* be the first member of dsp_hw_device
     *as users of this structure will cast a hw_device_t to dsp_hw_device pointer in contexts
     *where it's known the hw_device_t references an dsp_hw_device.
     */
    struct hw_device_t common;

    /**
     * set volume of channel
     * value:0~144
     */
    void (*setVolume)(const char *address, int32_t level);

    /**
     * get volume of channel
     */
    int32_t (*getVolume)(const char *address);
};

typedef struct dsp_hw_device dsp_hw_device_t;

/** convenience API for opening and closing a supported device */

static inline int dsp_hw_device_open(const struct hw_module_t* module,
                                               struct dsp_hw_device** device) {
    return module->methods->open(module, DSP_HARDWARE_INTERFACE,
                                                 TO_HW_DEVICE_T_OPEN(device));
}

static inline int dsp_hw_device_close(struct dsp_hw_device* device) {
    return device->common.close((struct hw_device_t *)&device->common);
}

__END_DECLS

#endif  // ANDROID_DSP_INTERFACE_H
