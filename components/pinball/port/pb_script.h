// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input from a file, for a run with nobody at the keys: on a PC (host/) and on
// the badge (/sd/pinball/script.txt, in every build).
//
// A line is "<milliseconds since the start> <what>":
//   key <scancode>   down, and up 80 ms later; hexadecimal, PC set 1: 01 Esc,
//                    1C Enter, 2A and 36 the Shift keys, 39 space, 3B F1,
//                    E048 E050 E04B E04D the arrows
//   down <scancode>
//   up <scancode>
//   pad <buttons>    PBP_PAD_* in hexadecimal, until the next such line
//   bump             a bump of the badge
//   shot             keep the next picture
//   quit             as the power button
//   end              stop the program
// Lines that start with # are comments. The times must not go back.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "pb_platform.h"

bool     pb_script_load(const char* path);  // false: no such file, or no lines
bool     pb_script_poll(uint32_t now_ms, pbp_event_t* ev);
bool     pb_script_take_shot(void);
bool     pb_script_ended(void);
uint32_t pb_script_pad(void);
bool     pb_script_take_bump(void);
