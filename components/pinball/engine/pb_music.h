// SPDX-FileCopyrightText: 2026 Pedro Catalão, Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The game's sound driver as a table knows it through int 66h: it plays the
// table's module and, on its channels, the table's effects. When the music
// comes to a jump it asks the table where to go. After MusicDriver.cpp of
// Pinball Fantasies: Encore! (cf54291), in C and with whole numbers.
//
// The driver is not a ProTracker: a tick is always 1/50 s, the tempo command
// only sets the ticks of a row, and only 0 1 2 3 4 6 9 A B C D E9 and F do
// something.
//
// pb_music_render() runs on the sound task, the rest on the game's task. The
// caller holds a lock around each call.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void pb_music_init(int rate);
// The module stays the caller's, and must stay in memory while it plays.
// NULL ends it. False: not a module.
bool    pb_music_load(const uint8_t* mod, size_t size);
void    pb_music_start(void);
void    pb_music_stop(void);
void    pb_music_volume(uint16_t level);  // 0x100 is all of it
uint8_t pb_music_jump(uint16_t position);
void    pb_music_effect(uint8_t sample, uint8_t note, uint8_t volume, uint8_t channel);
int     pb_music_position(void);
uint32_t pb_music_ticks(void);

// The music came to a jump to a place, and has a row (some 120 ms) until it
// must know where to go: the place, once, or -1.
int  pb_music_question(void);
void pb_music_answer(uint8_t place);

// Stereo, signed 16 bit
void pb_music_render(int16_t* out, int frames);
