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

#ifndef PREPROCESS_H_
#define PREPROCESS_H_

#include <hardware/audio_effect.h>
#include <rkaudio_preprocess.h>

#define BIT(nr) (1 << (nr))

// types of pre processing modules
enum preproc_id {
    PREPROC_WITHOUT_REF,
    PREPROC_WITH_REF_INTERLEAVED,
    PREPROC_WITH_REF_SEPARATED,
    PREPROC_REF_CACHE,
    PREPROC_NUM_EFFECTS
};

#endif /* PREPROCESS_H_ */
