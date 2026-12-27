// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The sound of Epic Pinball, in place of its MASI drivers: a table's music
// (SONGn.PSM, played by libxmp) and its effects (SFXn.PIN: 25 pairs of a size
// and a place, then samples of 8 bits with a sign).
//
// pb_epic_sound_render() runs on the sound task, the rest on the game's task.
// The caller holds a lock around each call, but not around load and unload:
// nothing plays then.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PB_EPIC_EFFECTS 25
#define PB_EPIC_NO_VOICE 0xFF

// Both files stay the caller's; the effects must stay in memory. Either may be
// NULL: a table plays without it.
void pb_epic_sound_load(const uint8_t* song, size_t song_size, const uint8_t* effects, size_t effects_size, int rate);
void pb_epic_sound_unload(void);

void    pb_epic_sound_music(bool on);  // from the start of the song
uint8_t pb_epic_sound_effect(int number, uint32_t hertz);  // the voice, or PB_EPIC_NO_VOICE
void    pb_epic_sound_end(uint8_t voice);
void    pb_epic_sound_place(uint8_t voice, int place);  // -128: left, 127: right

// Stereo, signed 16 bit
void pb_epic_sound_render(int16_t* out, int frames);
