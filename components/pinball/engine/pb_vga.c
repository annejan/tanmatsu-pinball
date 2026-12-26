// SPDX-FileCopyrightText: 2026 Pedro Catalão, Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pb_vga.h"

#include <string.h>

pb_vga_t pb_vga;
#define V pb_vga

static uint32_t spread(unsigned planes) {
    uint32_t m = 0;
    for (int p = 0; p < 4; p++) {
        if (planes & (1u << p)) {
            m |= 0xFFu << (p * 8);
        }
    }
    return m;
}

static void update(void) {
    V.mask  = spread(V.seq[2] & 0x0F);
    V.plain = (V.gc[5] & 3) == 0 && V.gc[8] == 0xFF && (V.gc[1] & 0x0F) == 0 && (V.gc[3] & 0x1F) == 0;
}

void pb_vga_reset(uint32_t* vram) {
    memset(&V, 0, sizeof(V));
    V.vram = vram;
    pb_vga_mode(0x13);
}

void pb_vga_mode(uint8_t mode) {
    // CRTC of mode 13h, from the BIOS's table
    static const uint8_t crtc13[25] = {0x5F, 0x4F, 0x50, 0x82, 0x54, 0x80, 0xBF, 0x1F, 0x00, 0x41, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x9C, 0x8E, 0x8F, 0x28, 0x40, 0x96, 0xB9, 0xA3, 0xFF};
    memset(V.vram, 0, PB_VGA_WORDS * 4);
    memset(V.gc, 0, sizeof(V.gc));
    V.gc[8]  = 0xFF;
    V.gc[5]  = mode == 0x13 ? 0x40 : 0;
    V.seq[2] = 0x0F;
    V.seq[4] = mode == 0x13 ? 0x0E : 0x06;
    memcpy(V.crtc, crtc13, sizeof(crtc13));
    update();
}

uint8_t pb_vga_read(uint32_t offset) {
    if (V.seq[4] & 8) {  // chained: an address is a pixel
        return (uint8_t)(V.vram[offset & 0xFFFC] >> ((offset & 3) * 8));
    }
    V.latch = V.vram[offset];
    if (V.gc[5] & 8) {  // read mode 1: where are the pixels of this colour?
        uint8_t result = 0xFF;
        for (int p = 0; p < 4; p++) {
            if (V.gc[7] & (1 << p)) {
                result &= (uint8_t)~((uint8_t)(V.latch >> (p * 8)) ^ ((V.gc[2] & (1 << p)) ? 0xFF : 0));
            }
        }
        return result;
    }
    return (uint8_t)(V.latch >> ((V.gc[4] & 3) * 8));
}

static uint8_t logical(uint8_t v, uint8_t latch) {
    switch ((V.gc[3] >> 3) & 3) {
        case 1: return v & latch;
        case 2: return v | latch;
        case 3: return v ^ latch;
        default: return v;
    }
}

static uint32_t slow_value(uint8_t value) {
    const int     mode    = V.gc[5] & 3;
    const int     rot     = V.gc[3] & 7;
    const uint8_t rotated = (uint8_t)((value >> rot) | (value << (8 - rot)));
    uint32_t      out     = 0;
    for (int p = 0; p < 4; p++) {
        const uint8_t latch = (uint8_t)(V.latch >> (p * 8));
        const uint8_t set   = (V.gc[0] & (1 << p)) ? 0xFF : 0;
        uint8_t       v, mask = V.gc[8];
        if (mode == 0) {
            v = logical((V.gc[1] & (1 << p)) ? set : rotated, latch);
        } else if (mode == 2) {
            v = logical((value & (1 << p)) ? 0xFF : 0, latch);
        } else {
            v = set;
            mask &= rotated;
        }
        out |= (uint32_t)(uint8_t)((v & mask) | (latch & ~mask)) << (p * 8);
    }
    return out;
}

void pb_vga_write(uint32_t offset, uint8_t value) {
    if (V.seq[4] & 8) {
        if (V.seq[2] & (1 << (offset & 3))) {
            ((uint8_t*)&V.vram[offset & 0xFFFC])[offset & 3] = value;
        }
        return;
    }
    uint32_t v;
    if (V.plain) {
        v = value * 0x01010101u;
    } else if ((V.gc[5] & 3) == 1) {
        v = V.latch;
    } else {
        v = slow_value(value);
    }
    V.vram[offset] = (V.vram[offset] & ~V.mask) | (v & V.mask);
}

uint8_t pb_vga_in(uint16_t port) {
    switch (port) {
        case 0x3C4: return V.seq_index;
        case 0x3C5: return V.seq[V.seq_index & 7];
        case 0x3CE: return V.gc_index;
        case 0x3CF: return V.gc[V.gc_index & 15];
        case 0x3D4: return V.crtc_index;
        case 0x3D5: return V.crtc[V.crtc_index & 31];
        case 0x3C9: {
            const uint8_t v = V.dac[V.dac_read * 3 + V.dac_read_step];
            if (++V.dac_read_step == 3) {
                V.dac_read_step = 0;
                V.dac_read++;
            }
            return v;
        }
        case 0x3DA: {
            // A program waits for these bits: the retrace first, then lines
            // that are on and off in turn, and a retrace now and then.
            V.attr_flip      = 0;
            const uint32_t n = V.status_reads++;
            if (n < 8 || (n - 8) % 1024 >= 1000) {
                return 9;
            }
            return n & 1;
        }
        default: return 0xFF;
    }
}

void pb_vga_out(uint16_t port, uint8_t value) {
    switch (port) {
        case 0x3C0:
            if (!V.attr_flip) {
                V.attr_index = value;
            } else {
                V.attr[V.attr_index & 31] = value;
            }
            V.attr_flip = !V.attr_flip;
            break;
        case 0x3C4: V.seq_index = value; break;
        case 0x3C5:
            V.seq[V.seq_index & 7] = value;
            update();
            break;
        case 0x3CE: V.gc_index = value; break;
        case 0x3CF:
            V.gc[V.gc_index & 15] = value;
            update();
            break;
        case 0x3D4: V.crtc_index = value; break;
        case 0x3D5: V.crtc[V.crtc_index & 31] = value; break;
        case 0x3C7:
            V.dac_read      = value;
            V.dac_read_step = 0;
            break;
        case 0x3C8:
            V.dac_write      = value;
            V.dac_write_step = 0;
            break;
        case 0x3C9: {
            uint8_t* c = &V.dac[V.dac_write * 3 + V.dac_write_step];
            if (*c != (value & 0x3F)) {
                *c = value & 0x3F;
                V.dac_count++;
            }
            if (++V.dac_write_step == 3) {
                V.dac_write_step = 0;
                V.dac_write++;
            }
            break;
        }
        default: break;
    }
}

void pb_vga_layout(pb_vga_layout_t* out) {
    const uint8_t* c    = V.crtc;
    // Lines of the monitor for a line of the picture. The 240-line mode of
    // the game uses bit 7, which doubles each line.
    const int scan = ((c[9] & 0x1F) + 1) << (c[9] >> 7);
    const int end  = (c[0x12] | ((c[7] & 0x02) << 7) | ((c[7] & 0x40) << 3)) + 1;
    const int line = c[0x18] | ((c[7] & 0x10) << 4) | ((c[9] & 0x40) << 3);
    out->width          = (c[1] + 1) * 4;
    out->height         = end / scan;
    out->split          = line / scan + 1;  // the split comes after the line that is equal
    if (out->split > out->height) {
        out->split = out->height;
    }
    out->start = ((uint32_t)c[0x0C] << 8) | c[0x0D];
    out->pitch = c[0x13] ? c[0x13] * 2u : 80u;
}
