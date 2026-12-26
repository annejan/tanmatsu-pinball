// SPDX-FileCopyrightText: 2026 Pedro Catalão, Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The video card as the tables use it: unchained 256 colours, 64 KB in each of
// four planes, a split screen. After tools/oracle/Vga.cpp of Pinball Fantasies:
// Encore! (cf54291).

#pragma once

#include <stdint.h>

#define PB_VGA_WORDS 0x10000

typedef struct {
    // A word is one address of the card: byte n is the pixel in plane n. So
    // four pixels in memory are four pixels on the screen.
    uint32_t* vram;
    uint8_t   dac[768];  // 6 bits a colour
    uint32_t  dac_count; // goes up when a colour changes
    uint8_t   seq[8], gc[16], crtc[32], attr[32];
    // Worked out from the registers above
    uint32_t mask;   // bytes of the planes that a write goes to
    uint8_t  plain;  // a write is the value itself, in every plane of the mask
    uint32_t latch;
    // Index registers
    uint8_t  seq_index, gc_index, crtc_index, attr_index, attr_flip;
    uint8_t  dac_write, dac_write_step, dac_read, dac_read_step;
    uint32_t status_reads;
} pb_vga_t;

extern pb_vga_t pb_vga;

void    pb_vga_reset(uint32_t* vram);
void    pb_vga_mode(uint8_t mode);  // int 10h
uint8_t pb_vga_read(uint32_t offset);
void    pb_vga_write(uint32_t offset, uint8_t value);
uint8_t pb_vga_in(uint16_t port);
void    pb_vga_out(uint16_t port, uint8_t value);

// The picture as the registers say it
typedef struct {
    int      width, height;  // pixels
    int      split;          // the first line of the part that starts at address 0, or height
    uint32_t start, pitch;   // of the part above it, in words of vram
} pb_vga_layout_t;
void pb_vga_layout(pb_vga_layout_t* out);
