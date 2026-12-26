// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Just enough of a PC of 1994 for one table program of Pinball Fantasies:
// memory, the video card, the files, the services of the game's launcher
// (int 65h) and of its sound driver (int 66h). The table is the player's own
// TABLEn.PRG, unchanged.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The six bytes of the game's PINBALL.CFG
typedef struct {
    uint8_t balls;      // 0: three, 1: five
    uint8_t angle;      // 0: high, 1: low
    uint8_t scrolling;  // 0: hard, 1: medium, 2: soft
    uint8_t music_off;
    uint8_t high;       // 0: 320x240 at 60 Hz, 1: 320x350 at 70 Hz
    uint8_t mono;
} pb_options_t;

typedef struct {
    int             table;  // 1 to 4
    const uint8_t*  program;
    size_t          program_size;
    const uint8_t*  module;  // stays in memory while the table runs
    size_t          module_size;
    pb_options_t    options;
    const uint8_t*  highs;  // 64 bytes, or NULL: the program's own list
} pb_start_t;

// Memory of the machine: 640 KB and the card's 256 KB. False: none left.
bool pb_machine_init(void* (*allocate)(size_t bytes));
bool pb_machine_start(const pb_start_t* start);
void pb_machine_end(void);

// The driver's sound calls go through these, for the lock around them.
typedef struct {
    void (*lock)(void);
    void (*unlock)(void);
    void (*log)(const char* line);
} pb_host_t;
void pb_machine_host(const pb_host_t* host);

// A key as the keyboard sends it, one byte at a time: 0x80 more for up, 0xE0
// before the arrows. Heard at the next frame.
void pb_machine_key(uint8_t code);

// One refresh of the 1994 monitor. False: the program has ended.
bool pb_machine_frame(void);
int  pb_machine_rate(void);  // refreshes a second

// The program's own loop between two interrupts ends after so many rounds, and
// has at most so many instructions in a frame.
extern int pb_loop_rounds, pb_loop_budget;

// The high scores, as they are now in the program; NULL when it has none yet
// or they did not change since the last call.
const uint8_t* pb_machine_highs(void);

// For the port's log
typedef struct {
    uint32_t frames, instructions, callbacks;  // instructions: all; callbacks: those in the interrupts
    uint32_t unknown;                          // calls that nothing answered
} pb_counts_t;
void pb_machine_counts(pb_counts_t* out);  // and sets them to zero
