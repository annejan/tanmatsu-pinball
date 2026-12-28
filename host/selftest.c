// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Tests that need no game file: a small program and a small module, made here.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu_addr_space.h"
#include "pb_archive.h"
#include "pb_bump.h"
#include "pb_files.h"
#include "pb_epic_sound.h"
#include "pb_machine.h"
#include "pb_music.h"
#include "pb_vga.h"
#include "pb_view.h"

static int bad;
#define CHECK(x) \
    do { \
        if (!(x)) { \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #x); \
            bad++; \
        } \
    } while (0)

static const char* dir;
const char* pbp_data_dir(void) {
    return dir;
}
void* pbp_alloc(size_t n) {
    return calloc(1, n);
}

static uint8_t mod[1084 + 2 * 1024 + 2000];

static void make_module(void) {
    mod[20 + 22] = 1000 >> 8;  // sample 1: 1000 words, volume 64, a loop of all
    mod[20 + 23] = 1000 & 255;
    mod[20 + 25] = 64;
    mod[20 + 28] = 1000 >> 8;
    mod[20 + 29] = 1000 & 255;
    mod[950]     = 2;
    mod[953]     = 1;
    memcpy(mod + 1080, "M.K.", 4);
    for (int p = 0; p < 2; p++) {
        uint8_t* note = mod + 1084 + p * 1024;
        note[0]       = 428 >> 8;
        note[1]       = 428 & 255;
        note[2]       = 0x10;
    }
    for (int i = 0; i < 2000; i++) {
        mod[1084 + 2048 + i] = (uint8_t)(i % 32 < 16 ? 60 : -60);
    }
}

// Puts AL into the video memory, then ends with code 7 at the first frame.
static const uint8_t code[] = {
    0xB8, 0x13, 0x00,        // mov ax, 13
    0xCD, 0x10,              // int 10: set the video mode
    0xBA, 0xC4, 0x03,        // mov dx, 3C4
    0xB8, 0x02, 0x0F,        // mov ax, 0F02: write to all planes
    0xEF,                    // out dx, ax
    0xB8, 0x00, 0xA0,        // mov ax, A000
    0x8E, 0xC0,              // mov es, ax
    0xB0, 0x2A,              // mov al, 2A
    0x26, 0xA2, 0x05, 0x00,  // mov es:[5], al
    0xB8, 0x07, 0x4C,        // mov ax, 4C07
    0xCD, 0x21,              // int 21
};

// A program file around `length` bytes of code: 32 bytes of header, a stack
static size_t make_program(uint8_t* out, const uint8_t* from, size_t length) {
    const size_t size = 32 + length + 256;
    memset(out, 0, size);
    out[0]  = 'M';
    out[1]  = 'Z';
    out[2]  = (uint8_t)(size % 512);
    out[4]  = (uint8_t)((size + 511) / 512);
    out[8]  = 2;  // paragraphs of header
    out[12] = out[13] = 0xFF;
    out[16]           = 0x00;  // sp
    out[17]           = 0x02;
    out[24]           = 28;
    memcpy(out + 32, from, length);
    return size;
}

static void machine(void) {
    uint8_t      program[32 + sizeof(code) + 256];
    const size_t size = make_program(program, code, sizeof(code));
    pb_start_t s = {.table = 1, .program = program, .program_size = size, .module = mod, .module_size = sizeof(mod)};
    CHECK(pb_machine_start(&s));
    bool on = true;
    for (int i = 0; i < 3 && on; i++) {
        on = pb_machine_frame();
    }
    CHECK(!on);
    CHECK(pb_vga.vram[4] == 0x2A00);  // mode 13h: address 5 is pixel 5
    pb_counts_t c;
    pb_machine_counts(&c);
    CHECK(c.unknown == 0 && c.instructions >= 6);
    pb_machine_end();
    s.program_size = 10;  // cut off
    CHECK(!pb_machine_start(&s));
    pb_machine_end();
}

// The loop of Pinball Dreams: work, then a wait for the flag that the driver's
// callback sets. The work takes one instruction more every second time, so the
// wait is stopped at each of its instructions in turn. No frame may be lost.
static const uint8_t waiter[] = {
    0x8C, 0xC8,                          //  0: mov ax, cs
    0x8E, 0xD8,                          //  2: mov ds, ax
    0x8E, 0xC0,                          //  4: mov es, ax
    0xBA, 0x34, 0x00,                    //  6: mov dx, callback
    0xB8, 0x0B, 0x00,                    //  9: mov ax, 0B
    0xB3, 0xFF,                          //  C: mov bl, FF
    0xCD, 0x66,                          //  E: int 66: call it once a frame
    0xFF, 0x06, 0x3C, 0x00,              // 10: again: inc word [count]
    0xF6, 0x06, 0x3C, 0x00, 0x01,        // 14: test byte [count], 1
    0x74, 0x01,                          // 19: je +1
    0x90,                                // 1B: nop
    0xC6, 0x06, 0x3E, 0x00, 0x00,        // 1C: mov byte [flag], 0
    0xF6, 0x06, 0x3E, 0x00, 0xFF,        // 21: wait: test byte [flag], FF
    0x74, 0xF9,                          // 26: je wait
    0xEB, 0xE6,                          // 28: jmp again
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,        // 2A
    0x2E, 0xC6, 0x06, 0x3E, 0x00, 0xFF,  // 34: callback: mov byte cs:[flag], FF
    0xCB,                                // 3A: retf
    0,                                   // 3B
    0, 0, 0,                             // 3C: count, 3E: flag
};

static void no_frame_lost(void) {
    uint8_t    program[32 + sizeof(waiter) + 256];
    pb_start_t s = {.game = PB_DREAMS1, .table = 1, .program = program};
    s.program_size = make_program(program, waiter, sizeof(waiter));
    CHECK(pb_machine_start(&s));
    CHECK(pb_machine_frame());  // the start
    const uint8_t* const count = pb_ram + 0x8100 + 0x3C;
    const int            first = count[0] | (count[1] << 8);
    pb_counts_t          c;
    pb_machine_counts(&c);
    for (int i = 0; i < 1000; i++) {
        CHECK(pb_machine_frame());
    }
    pb_machine_counts(&c);
    CHECK((count[0] | (count[1] << 8)) - first == 1000);
    CHECK(c.instructions < 1000 * 1000);  // and the wait is not run to the end of the budget
    CHECK(c.unknown == 0);
    pb_machine_end();
}

// A program that keeps time as Epic Pinball does: its timer interrupt comes
// three times a picture, and the third waits for the retrace.
static const uint8_t keeper[] = {
    0xB8, 0x08, 0x25,  // mov ax, 2508h
    0xBA, 0x30, 0x00,  // mov dx, isr
    0x0E, 0x1F,  // push cs; pop ds
    0xCD, 0x21,  // int 21h
    0xB0, 0x34, 0xE6, 0x43,  // mov al, 34h; out 43h, al
    0xB8, 0x00, 0x19,  // mov ax, 1900h
    0xE6, 0x40, 0x88, 0xE0, 0xE6, 0x40,  // out 40h: 6400 ticks
    0x2E, 0xFF, 0x06, 0x62, 0x00,  // again: inc word cs:[count]
    0xBA, 0xDA, 0x03, 0xEC,  // wait: mov dx, 3DAh; in al, dx
    0x2E, 0x80, 0x3E, 0x66, 0x00, 0x00,  // cmp byte cs:[flag], 0
    0x74, 0xF4,  // je wait
    0x2E, 0xC6, 0x06, 0x66, 0x00, 0x00,  // mov byte cs:[flag], 0
    0xEB, 0xE7,  // jmp again
    0x50, 0x52,  // isr: push ax; push dx
    0x2E, 0xFF, 0x06, 0x64, 0x00,  // inc word cs:[tick]
    0x2E, 0xFE, 0x0E, 0x67, 0x00,  // dec byte cs:[left]
    0x75, 0x21,  // jne done
    0x2E, 0xC6, 0x06, 0x67, 0x00, 0x03,  // mov byte cs:[left], 3
    0xBA, 0xDA, 0x03,  // mov dx, 3DAh
    0xEC, 0xA8, 0x08,  // look: in al, dx; test al, 8
    0x74, 0xFB,  // je look
    0x2E, 0xC6, 0x06, 0x66, 0x00, 0x01,  // mov byte cs:[flag], 1
    0xB0, 0x34, 0xE6, 0x43, 0xB8, 0x00, 0x19, 0xE6, 0x40, 0x88, 0xE0, 0xE6, 0x40,  // the timer again
    0x5A, 0x58, 0xCF,  // done: pop dx; pop ax; iret
    0x00, 0x00,  // count
    0x00, 0x00,  // tick
    0x00,  // flag
    0x03,  // left
};

static void epic_keeps_time(void) {
    uint8_t    program[32 + sizeof(keeper) + 256];
    pb_start_t s   = {.game = PB_EPIC, .table = 1, .program = program, .rate = 44100};
    s.program_size = make_program(program, keeper, sizeof(keeper));
    CHECK(pb_machine_start(&s));
    for (int i = 0; i < 10; i++) {
        CHECK(pb_machine_frame());
    }
    const uint8_t* const at    = pb_ram + 0x8100 + 98;
    const int            count = at[0] | (at[1] << 8), ticks = at[2] | (at[3] << 8);
    pb_counts_t          c;
    pb_machine_counts(&c);
    for (int i = 0; i < 1000; i++) {
        CHECK(pb_machine_frame());
    }
    pb_machine_counts(&c);
    CHECK((at[0] | (at[1] << 8)) - count == 1000);
    CHECK((at[2] | (at[3] << 8)) - ticks == 3000);
    CHECK(c.instructions < 1000 * 1000);
    uint32_t scores[PB_EPIC_PLAYERS];
    CHECK(!pb_machine_scores(scores));  // it did not end
    pb_machine_end();
}

static void epic_effects(void) {
    static uint8_t file[4096];
    static int16_t block[2 * 4410];
    file[0] = 1000 & 255;  // one effect of 1000 - 40 samples
    file[1] = 1000 >> 8;
    file[2] = 6;           // it starts at (6 + 1) * 16
    memset(file + 112, 100, 960);
    pb_epic_sound_load(NULL, 0, file, sizeof(file), 44100);
    CHECK(pb_epic_sound_effect(1, 11025) == PB_EPIC_NO_VOICE);
    const uint8_t v = pb_epic_sound_effect(0, 11025);
    CHECK(v != PB_EPIC_NO_VOICE);
    pb_epic_sound_place(v, -128);  // all left
    pb_epic_sound_render(block, 4410);
    CHECK(block[2000] > 1000 && block[2001] == 0);
    CHECK(block[2 * 3830] > 0 && block[2 * 3850] == 0);  // four times as long at a quarter of the rate
    pb_epic_sound_unload();
}

static void views(void) {
    static uint16_t left[PB_TABLE_W * PB_TABLE_H], right[PB_TABLE_W * PB_TABLE_H];
    for (int i = 0; i < 256; i++) {
        pb_vga.dac[i * 3]     = (uint8_t)(i & 63);
        pb_vga.dac[i * 3 + 1] = (uint8_t)(i >> 2);
    }
    pb_vga.dac_count++;
    for (uint32_t i = 0; i < PB_VGA_WORDS; i++) {
        pb_vga.vram[i] = i * 2654435761u;
    }
    static pb_look_t look;
    pb_view_take(&look);
    pb_view_table(&look, left, PB_TABLE_W, PB_TOP_LEFT, 0, 0);
    pb_view_table(&look, right, PB_TABLE_W, PB_TOP_RIGHT, 0, 0);
    int differ = 0, first = 0;
    for (int i = 0; i < PB_TABLE_W * PB_TABLE_H; i++) {
        differ += left[i] != right[PB_TABLE_W * PB_TABLE_H - 1 - i];  // turned by half a turn
        first += left[i] != left[0];
    }
    CHECK(differ == 0);
    // The second picture of a table: the head stays, the rest is elsewhere
    pb_vga_layout_t v;
    pb_vga_layout(&v);
    static uint16_t split[420 * PB_TABLE_H];
    pb_view_table(&look, split, 420, PB_TOP_LEFT, 20, 100 * v.pitch);
    int wrong = 0;
    for (int y = 0; y < PB_TABLE_H; y++) {
        for (int x = 0; x < 420; x++) {
            wrong += split[y * 420 + x] != left[y * PB_TABLE_W + (x < 20 ? x : x + 100)];
        }
    }
    CHECK(wrong == 0);
    // It may go past the end of the card's memory, which goes round
    pb_view_table(&look, split, 420, PB_TOP_LEFT, 20, PB_VGA_WORDS - 400 * v.pitch);
    pb_view_table(&look, right, 420, PB_TOP_LEFT, 0, PB_VGA_WORDS - 400 * v.pitch);
    CHECK(split[419] == right[419]);
    CHECK(split[419] == left[19]);
    CHECK(first > PB_TABLE_W * PB_TABLE_H / 2);
}

static void archive(void) {
    // Damaged data must end, inside the buffers (the sanitizers look).
    static uint8_t in[3000], out[20000];
    uint32_t       r = 1;
    for (int round = 0; round < 300; round++) {
        for (size_t i = 0; i < sizeof(in); i++) {
            r     = r * 1664525 + 1013904223;
            in[i] = (uint8_t)(r >> (round % 3 == 0 ? 24 : 30));
        }
        pb_archive_unpack(in, (size_t)round * 10, out, sizeof(out));
    }
    CHECK(!pb_archive_unpack(in, 4, out, sizeof(out)));
    // Zeros are the first code of the dictionary, a byte 0, again and again.
    memset(in, 0, sizeof(in));
    memset(out, 1, sizeof(out));
    CHECK(pb_archive_unpack(in, sizeof(in), out, 1000));
    CHECK(out[0] == 0 && out[999] == 0 && out[1000] == 1);
}

static void music(void) {
    static int16_t block[2 * 44100];
    CHECK(!pb_music_load(mod, 100));
    CHECK(pb_music_load(mod, sizeof(mod)));
    pb_music_volume(256);
    pb_music_start();
    long loud = 0;
    pb_music_render(block, 44100);
    for (int i = 0; i < 2 * 44100; i++) {
        loud += abs(block[i]);
    }
    CHECK(loud / (2 * 44100) > 100);
    pb_music_stop();
}

static void files(void) {
    char path[300];
    snprintf(path, sizeof(path), "%s/a.hi", dir);
    CHECK(pb_file_save(path, "one", 3));
    CHECK(pb_file_save(path, "second", 6));  // over the old one
    size_t         size = 0;
    uint8_t* const got  = pb_file_load(PB_FILES_FANTASIES, "a.hi", &size);
    CHECK(got != NULL && size == 6 && memcmp(got, "second", 6) == 0);
    free(got);
    CHECK(pb_file_load(PB_FILES_FANTASIES, "none", &size) == NULL);

    // A CD image: one folder "F" with TABLE1.PRG of 3000 bytes
    enum { SECTORS = 24, RAW = 2352 };
    uint8_t* const image = calloc(SECTORS, RAW);
    uint8_t*       s     = image + 16 * RAW + 24;
    memcpy(s + 1, "CD001", 5);
    s[156]          = 34;
    s[156 + 2]      = 18;
    s[156 + 10]     = 100;  // GOG's image has the real length here, not whole sectors
    s               = image + 18 * RAW + 24;
    s[0]            = 34;
    s[2]            = 19;
    s[10]           = 100;
    s[25]           = 2;
    s[32]           = 1;
    s[33]           = 'F';
    s               = image + 19 * RAW + 24;
    s[0]            = 46;
    s[2]            = 20;
    s[10]           = 3000 & 255;
    s[11]           = 3000 >> 8;
    s[32]           = 12;
    memcpy(s + 33, "TABLE1.PRG;1", 12);
    memset(image + 20 * RAW + 24, 0x11, 2048);
    memset(image + 21 * RAW + 24, 0x22, 2048);
    snprintf(path, sizeof(path), "%s/game.gog", dir);
    CHECK(pb_file_save(path, image, SECTORS * RAW));
    free(image);
    CHECK(pb_file_exists(PB_FILES_FANTASIES, "TABLE1.PRG") && !pb_file_exists(PB_FILES_FANTASIES, "TABLE2.PRG"));
    uint8_t* const table = pb_file_load(PB_FILES_FANTASIES, "TABLE1.PRG", &size);
    CHECK(table != NULL && size == 3000 && table[2047] == 0x11 && table[2048] == 0x22 && table[2999] == 0x22);
    free(table);
}

// Seconds of samples with the badge at a slant; a push of `size` for 30 ms at 1 s,
// and the swing back after it. Returns the bumps.
static int bumps(float size, float turn) {
    pb_bump_t b;
    int       n = 0;
    pb_bump_reset(&b);
    for (int i = 0; i < 3 * PB_BUMP_RATE; i++) {
        const float push = i >= 100 && i < 103 ? size : i >= 103 && i < 106 ? -size : 0;
        const float held = 6 + turn * (float)i / PB_BUMP_RATE;  // gravity along the panel
        n += pb_bump_sample(&b, push + (i % 2 ? 0.1f : -0.1f), held, 8);
    }
    return n;
}

static void bump(void) {
    CHECK(bumps(0, 0) == 0);
    CHECK(bumps(6, 0) == 0);
    CHECK(bumps(12, 0) == 1);  // the swing back is no second one
    CHECK(bumps(-12, 0) == 1);
    CHECK(bumps(0, 5) == 0);  // the badge is turned
}

int main(int argc, char** argv) {
    dir = argc > 1 ? argv[1] : ".";
    make_module();
    pb_music_init(44100);
    CHECK(pb_machine_init(pbp_alloc));
    bump();
    archive();
    music();
    machine();
    no_frame_lost();
    epic_keeps_time();
    epic_effects();
    views();  // needs the memory that the machine gave the card
    files();
    printf(bad ? "%d checks failed\n" : "all good\n", bad);
    return bad != 0;
}
