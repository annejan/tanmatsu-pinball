// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The video card's memory as RGB565 pictures.

#pragma once

#include <stdint.h>

#include "pb_vga.h"

// Colours and layout as they are now. With these the pictures below can be made
// while the machine goes on, as long as it does not draw in what is shown.
typedef struct {
    pb_vga_layout_t layout;
    uint16_t        colours[256];
} pb_look_t;
void pb_view_take(pb_look_t* look);

// The scrolling picture, as on the monitor. At most 336 x 350; only Illusions is
// wider than 320. The part above the split starts `pan` pixels further right in
// memory.
#define PB_SCREEN_W 336
#define PB_SCREEN_H 350
void pb_view_screen(const pb_look_t* look, uint16_t* out, int* width, int* height);
void pb_view_panned(const pb_look_t* look, uint16_t* out, int pan, int* width, int* height);

// The whole table with the dot matrix above it: the program always keeps all
// of it in the card's memory. It lies on its side, for a badge that is held
// upright. The card shows 320 x 609 pixels of it; Illusions has 336 x 632.
#define PB_TABLE_W 609
#define PB_TABLE_H 320
typedef enum {
    PB_TOP_LEFT,   // the top of the table is at the left of the panel
    PB_TOP_RIGHT,
} pb_side_t;
// `length` lines of video memory, PB_TABLE_W at most, become the width. The
// lines from `head` on are `further` words further in it.
void pb_view_table(const pb_look_t* look, uint16_t* out, int length, pb_side_t side, int head, uint32_t further);
// The same for a table that is not PB_TABLE_H pixels wide
void pb_view_table_of(const pb_look_t* look, uint16_t* out, int length, int across, pb_side_t side, int head,
                      uint32_t further);
