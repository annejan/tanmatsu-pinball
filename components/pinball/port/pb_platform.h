// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the app (pb_app.c) needs from the machine below it: the badge
// (pb_tanmatsu.c) or a PC (host/host_app.c).

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PBP_AUDIO_RATE 44100
#define PBP_MAX_W      632
#define PBP_MAX_H      400

typedef enum { PBP_KEY, PBP_QUIT } pbp_event_type_t;
typedef struct {
    pbp_event_type_t type;
    uint16_t         code;  // PC scancode, set 1; 0xE0xx for the arrows
    bool             down;
} pbp_event_t;

// Buttons by their place on an Xbox pad
enum {
    PBP_PAD_A     = 1 << 0,
    PBP_PAD_B     = 1 << 1,
    PBP_PAD_X     = 1 << 2,
    PBP_PAD_Y     = 1 << 3,
    PBP_PAD_START = 1 << 4,
    PBP_PAD_BACK  = 1 << 5,
    PBP_PAD_LB    = 1 << 6,
    PBP_PAD_RB    = 1 << 7,
    PBP_PAD_LT    = 1 << 8,
    PBP_PAD_RT    = 1 << 9,
    PBP_PAD_UP    = 1 << 10,
    PBP_PAD_DOWN  = 1 << 11,
    PBP_PAD_LEFT  = 1 << 12,
    PBP_PAD_RIGHT = 1 << 13,
};

bool     pbp_poll(pbp_event_t* ev);
uint32_t pbp_pad(void);  // down now, or down for a moment since the last call

// The badge got a bump since the last call. `threshold` in m/s2: how hard it has
// to be. Ask in every frame; without that the sensor is not read.
bool pbp_bumped(float threshold);

// A picture of PBP_MAX_W x PBP_MAX_H RGB565 pixels that nothing reads now
uint16_t* pbp_picture(void);
// Shows its first w x h pixels, lines w pixels apart, as large as fits. A
// pixel is `aspect` times as tall as it is wide.
void pbp_present(const uint16_t* picture, int w, int h, float aspect);

// Runs `work` beside the caller, on the other core. One at a time: ask
// pbp_background_busy() first. A PC runs it at once.
void pbp_background(void (*work)(void));
bool pbp_background_busy(void);

uint64_t pbp_micros(void);
void     pbp_wait_until(uint64_t micros);  // returns at once when it has passed

void* pbp_alloc(size_t bytes);  // large and slow memory, zeroed; free() ends it

typedef void (*pbp_audio_fill_t)(int16_t* samples, int frames);
bool pbp_audio_start(pbp_audio_fill_t fill);
void pbp_audio_lock(void);
void pbp_audio_unlock(void);

void        pbp_log(const char* line);
const char* pbp_data_dir(void);
const char* pbp_save_dir(void);

// For the heartbeat line; a call takes the numbers and sets them to zero.
typedef struct {
    uint32_t frames, skipped, late;  // late: frames that began after their time
    uint32_t machine_us, view_us, present_us, worst_us;
    uint32_t instructions;
    uint32_t mix_us, mix_worst;
} pbp_stats_t;
void pb_app_stats(pbp_stats_t* out);
