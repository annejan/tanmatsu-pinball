// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Pinball Illusions: the tables as native code, from
// pinball-illusions-native by voobrazimoe. It works in the memory image of the
// player's own ILLUSION.386 and with the player's own data files. This is the
// part around it: memory, files, video card, sound driver and frames.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ILL_TABLES     4
#define ILL_HIGHS_SIZE 50   // five scores of a table, as in the game's own file
#define ILL_TABLE_W    336
#define ILL_TABLE_H    600  // without the display
#define ILL_DISPLAY_H  32
#define ILL_TABLE_LINE 64   // of the video memory, where the table starts

typedef struct {
    int table;  // 1 to 4
    int rate;   // of the sound; must be the one that the driver was made for
    // The game asks for its files by their names in its archive, as
    // DATA/S001/MUSIC.MOD. free() ends what this gives; NULL: not there.
    uint8_t* (*load)(const char* name, size_t* size);
    void* (*allocate)(size_t bytes);  // zeroed, for free()
    uint8_t* pixels;                  // the card's memory, 256 KB
    // The picture is ready to be shown; and a frame ends. False: leave.
    bool (*drawn)(void);
    bool (*frame)(void);
    void (*lock)(void);  // around what the sound task reads
    void (*unlock)(void);
    void (*log)(const char* line);

    uint8_t balls;      // 0: three, 1: five
    uint8_t angle;      // 0: high, 1: low
    uint8_t scrolling;  // 0: hard, 1: medium, 2: soft
    bool    music_off;
    bool    high;  // 336x350 at 70 Hz, not 320x240 at 60 Hz
    const uint8_t* highs;  // ILL_HIGHS_SIZE bytes, or NULL: the game's own
} ill_start_t;

typedef enum { ILL_ENDED, ILL_LEFT, ILL_FAILED } ill_result_t;

// Plays a table until the player leaves it, or `drawn` or `frame` is false.
ill_result_t ill_play(const ill_start_t* start);

// These are for the callbacks and, the sound, for its task with the lock held.
int  ill_rate(void);  // frames a second
void ill_key(uint8_t code, bool down);  // scancode; 0x80 more for extended keys
// The table waits for the letters of a name. Besides the letters' own keys, the
// flippers choose one here, and Enter or the space bar takes it.
bool ill_typing(void);
bool ill_no_game(void);  // the table waits for a game to start
void ill_sound(int16_t* out, int frames);

// NULL: they did not change since the last call
const uint8_t* ill_highs(void);
// The nth (from 0) of a list: 12 digits and three letters. False: not a score
bool ill_get_high(const uint8_t* highs, int n, uint8_t digits[12], char name[4]);

typedef struct {
    const uint8_t* dac;        // 256 times three values of 6 bits
    uint32_t       dac_count;  // changes with them
    int width, height;         // of the scrolling picture
    int start, split;          // its first address, and the line where the display begins
    int pan;                   // pixels that the table is further left
} ill_video_t;
void ill_video(ill_video_t* out);

typedef struct {
    uint32_t frames, memory;  // memory: bytes that the game had at most
} ill_counts_t;
void ill_counts(ill_counts_t* out);

#ifdef __cplusplus
}
#endif
