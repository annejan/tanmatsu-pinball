// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pb_view.h"

#include <string.h>

#include "pb_vga.h"

void pb_view_take(pb_look_t* look) {
    static uint16_t table[256];
    static uint32_t seen = UINT32_MAX;
    if (seen != pb_vga.dac_count) {
        seen = pb_vga.dac_count;
        for (int i = 0; i < 256; i++) {
            const uint8_t* c = &pb_vga.dac[i * 3];
            table[i]         = (uint16_t)(((c[0] >> 1) << 11) | (c[1] << 5) | (c[2] >> 1));
        }
    }
    memcpy(look->colours, table, sizeof(table));
    pb_vga_layout(&look->layout);
}

void pb_view_screen(const pb_look_t* look, uint16_t* out, int* width, int* height) {
    const uint16_t* const pal = look->colours;
    const pb_vga_layout_t v   = look->layout;
    const int w = v.width > 320 ? 320 : v.width & ~3;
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

void pb_view_panned(const pb_look_t* look, uint16_t* out, int pan, int* width, int* height) {
    const uint16_t* const pal    = look->colours;
    const pb_vga_layout_t v      = look->layout;
    const uint8_t* const  pixels = (const uint8_t*)pb_vga.vram;
    uint32_t              at     = v.start * 4 + (uint32_t)pan;
    for (int y = 0; y < v.height; y++) {
        if (y == v.split) {
            at = 0;
        }
        for (int x = 0; x < v.width; x++) {
            *out++ = pal[pixels[(at + (uint32_t)x) & (PB_VGA_WORDS * 4 - 1)]];
        }
        at += v.pitch * 4;
    }
    *width  = v.width;
    *height = v.height;
}

// In blocks, so that both sides stay in the cache.
#define BLOCK 64

void pb_view_table(const pb_look_t* look, uint16_t* out, int length, pb_side_t side, int head, uint32_t further) {
    pb_view_table_of(look, out, length, PB_TABLE_H, side, head, further);
}

void pb_view_table_of(const pb_look_t* look, uint16_t* out, int length, int across, pb_side_t side, int head,
                      uint32_t further) {
    const uint16_t* const pal = look->colours;
    const pb_vga_layout_t v   = look->layout;
    for (int from = 0, to; from < length; from = to) {
        const int      end  = from < head && head < length ? head : length;
        const uint32_t base = (uint32_t)from * v.pitch + (from < head ? 0 : further);
        to                  = from + BLOCK < end ? from + BLOCK : end;
        for (int x = 0; x < across / 4; x++) {
            uint32_t  at = base + (uint32_t)x;  // goes round, as in the card: Epic's second picture does
            uint16_t* o;
            int       next, line;
            if (side == PB_TOP_LEFT) {
                o    = out + (across - 1 - x * 4) * length + from;
                next = 1;
                line = -length;
            } else {
                o    = out + x * 4 * length + (length - 1 - from);
                next = -1;
                line = length;
            }
            for (int y = from; y < to; y++, at += v.pitch, o += next) {
                const uint32_t p = pb_vga.vram[at & (PB_VGA_WORDS - 1)];
                o[0]             = pal[p & 0xFF];
                o[line]          = pal[(p >> 8) & 0xFF];
                o[line * 2]      = pal[(p >> 16) & 0xFF];
                o[line * 3]      = pal[p >> 24];
            }
        }
    }
}
