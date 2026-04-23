/*
 * Copyright 2025 Rockchip Electronics Co. LTD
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
#ifndef KARAOKE_H_
#define KARAOKE_H_

#include <time.h>

struct stream_out;

int karaoke_stream_start(int card, int device, int index, struct stream_out *out);
int karaoke_stream_stop(int index, struct stream_out *out);
int karaoke_stream_send_music(const void *buffer, size_t bytes, struct stream_out *out);
int karaoke_stream_get_presentation_position(
        struct stream_out *out, uint64_t *frames, struct timespec *timestamp);

#endif
