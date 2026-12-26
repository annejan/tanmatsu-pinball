// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pb_view.h"

#include "pb_vga.h"

static const uint16_t* colours(void) {
    static uint16_t table[256];
    static uint32_t seen = UINT32_MAX;
    if (seen != pb_vga.dac_count) {
        seen = pb_vga.dac_count;
        for (int i = 0; i < 256; i++) {
            const uint8_t* c = &pb_vga.dac[i * 3];
            table[i]         = (uint16_t)(((c[0] >> 1) << 11) | (c[1] << 5) | (c[2] >> 1));
        }
    }
    return table;
}

void pb_view_screen(uint16_t* out, int* width, int* height) {
    const uint16_t* const pal = colours();
    pb_vga_layout_t       v;
    pb_vga_layout(&v);
    const int w = v.width > PB_SCREEN_W ? PB_SCREEN_W : v.width & ~3;
    const int h = v.height > PB_SCREEN_H ? PB_SCREEN_H : v.height;
    uint32_t* to = (uint32_t*)out;
    uint32_t  at = v.start;
    for (int y = 0; y < h; y++) {
        if (y == v.split) {
            at = 0;
        }
        for (int x = 0; x < w / 4; x++) {
            const uint32_t p = pb_vga.vram[(at + (uint32_t)x) & (PB_VGA_WORDS - 1)];
            *to++            = pal[p & 0xFF] | ((uint32_t)pal[(p >> 8) & 0xFF] << 16);
            *to++            = pal[(p >> 16) & 0xFF] | ((uint32_t)pal[p >> 24] << 16);
        }
        at += v.pitch;
    }
    *width  = w;
    *height = h;
}

// In blocks, so that both sides stay in the cache.
#define BLOCK 64

void pb_view_table(uint16_t* out, pb_side_t side) {
    const uint16_t* const pal = colours();
    pb_vga_layout_t       v;
    pb_vga_layout(&v);
    for (int from = 0; from < PB_TABLE_W; from += BLOCK) {
        const int to = from + BLOCK < PB_TABLE_W ? from + BLOCK : PB_TABLE_W;
        for (int x = 0; x < PB_TABLE_H / 4; x++) {
            const uint32_t* in = &pb_vga.vram[(uint32_t)from * v.pitch + (uint32_t)x];
            uint16_t*       o;
            int             next, line;
            if (side == PB_TOP_LEFT) {
                o    = out + (PB_TABLE_H - 1 - x * 4) * PB_TABLE_W + from;
                next = 1;
                line = -PB_TABLE_W;
            } else {
                o    = out + x * 4 * PB_TABLE_W + (PB_TABLE_W - 1 - from);
                next = -1;
                line = PB_TABLE_W;
            }
            for (int y = from; y < to; y++, in += v.pitch, o += next) {
                const uint32_t p = *in;
                o[0]             = pal[p & 0xFF];
                o[line]          = pal[(p >> 8) & 0xFF];
                o[line * 2]      = pal[(p >> 16) & 0xFF];
                o[line * 3]      = pal[p >> 24];
            }
        }
    }
}
