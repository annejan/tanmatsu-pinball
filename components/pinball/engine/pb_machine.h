// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Just enough of a PC of 1994 for one table program of Pinball Fantasies, or
// for one of the two programs of Pinball Dreams Deluxe:
// memory, the video card, the files, the services of the game's launcher
// (int 65h) and of its sound driver (int 66h). The table is the player's own
// TABLEn.PRG, unchanged.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    PB_FANTASIES,  // a program for each table: TABLE1.PRG ...
    PB_DREAMS1,    // DREAMS1/PD.EXE, four tables
    PB_DREAMS2,    // DREAMS2/PD2.EXE, four more by Spidersoft
    PB_EPIC,       // Epic Pinball, a program for each table: EP1.EXE to EP13.EXE
    PB_ILLUSIONS,  // not for this machine: components/illusions
} pb_game_t;

// The six bytes of PINBALL.CFG of Pinball Fantasies. For Dreams they are put
// into its own form.
typedef struct {
    uint8_t balls;      // 0: three, 1: five
    uint8_t angle;      // 0: high, 1: low
    uint8_t scrolling;  // 0: hard, 1: medium, 2: soft
    uint8_t music_off;
    uint8_t high;       // 0: 320x240 at 60 Hz, 1: 320x350 at 70 Hz
    uint8_t mono;
} pb_options_t;

typedef struct {
    pb_game_t       game;
    int             table;  // 1 to 4, Epic: 1 to 13
    const uint8_t*  program;
    size_t          program_size;
    const uint8_t*  module;  // stays in memory while the table runs; not for Dreams
    size_t          module_size;
    // Dreams asks for its files by name. free() ends what this gives.
    uint8_t* (*load)(const char* name, size_t* size);
    pb_options_t    options;
    const uint8_t*  highs;  // pb_highs_size() bytes, or NULL: the program's own list
    // Epic only
    const uint8_t*  effects;  // stays in memory while the table runs
    size_t          effects_size;
    int             players;  // 1 to 4
    int             rate;     // of the sound
} pb_start_t;

// The size of a high-score file: one a table, or one for the four of Dreams
#define PB_HIGHS_MOST 144
size_t pb_highs_size(pb_game_t game);

// Memory of the machine: 640 KB and the card's 256 KB. False: none left.
bool pb_machine_init(void* (*allocate)(size_t bytes));
uint32_t* pb_machine_vram(void);  // the card's, for a game that is not on this machine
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
int  pb_machine_table_lines(void);  // the dot matrix and the table, in video memory

// The program's own loop between two interrupts ends after so many rounds, and
// has at most so many instructions in a frame.
extern int pb_loop_rounds, pb_loop_budget;
extern int pb_dreams_budget;  // Dreams moves its ball in that loop
extern int pb_epic_budget;

// Where the table starts in video memory: the dot matrix, so many lines, is at
// 0; the table follows it, or is so many words further. Epic has two pictures of
// its table and shows them in turn.
void pb_machine_table_place(int* lines, uint32_t* further);

// Stereo, signed 16 bit. On the sound task; the caller holds the lock.
void pb_machine_sound(int16_t* out, int frames);

// Epic has no list of high scores: its front end did. What each player has at
// the end of a game; false while the program runs, or when it was stopped.
#define PB_EPIC_PLAYERS 4
bool pb_machine_scores(uint32_t scores[PB_EPIC_PLAYERS]);

// The high scores, as they are now in the program; NULL when it has none yet
// or they did not change since the last call.
const uint8_t* pb_machine_highs(void);

// For the port's log
typedef struct {
    uint32_t frames, instructions, callbacks;  // instructions: all; callbacks: those in the interrupts
    uint32_t unknown;                          // calls that nothing answered
} pb_counts_t;
void pb_machine_counts(pb_counts_t* out);  // and sets them to zero
