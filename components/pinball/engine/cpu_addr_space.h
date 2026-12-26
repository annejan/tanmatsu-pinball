// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The memory below Fake86 (fake86/cpu.c includes this file by this name): one
// flat block for the 640 KB of DOS, the video card above it, and the services
// that the machine answers (pb_machine.c) at F000:0000.
//
// pbf-table has a table of functions for each kilobyte here, so that its
// chips can keep the program in flash. The badge has the memory.

#pragma once

#include <stdint.h>

#if ESP_PLATFORM
#include "esp_attr.h"
#else
#define IRAM_ATTR
#endif

#define PB_RAM_SIZE 0xA0000u

extern uint8_t* pb_ram;  // PB_RAM_SIZE bytes, and some spare ones

uint8_t pb_high_read(uint32_t address);  // the video card and the services
void    pb_high_write(uint32_t address, uint8_t value);

// Segment and offset can give 1 MB and a little more; an 8086 starts again at 0.
static inline uint8_t read86(uint32_t a) {
    if (a < PB_RAM_SIZE) {
        return pb_ram[a];
    }
    return pb_high_read(a & 0xFFFFF);
}

static inline uint16_t readw86(uint32_t a) {
    if (a < PB_RAM_SIZE - 1) {
        return (uint16_t)(pb_ram[a] | (pb_ram[a + 1] << 8));
    }
    const uint8_t low = read86(a);
    return (uint16_t)(low | (read86(a + 1) << 8));
}

static inline void write86(uint32_t a, uint8_t v) {
    if (a < PB_RAM_SIZE) {
        pb_ram[a] = v;
    } else {
        pb_high_write(a & 0xFFFFF, v);
    }
}

static inline void writew86(uint32_t a, uint16_t v) {
    write86(a, (uint8_t)v);
    write86(a + 1, (uint8_t)(v >> 8));
}
