// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Tests that need no game file: a small program and a small module, made here.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pb_files.h"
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

static void machine(void) {
    uint8_t program[32 + sizeof(code) + 256] = {0};
    const size_t size = sizeof(program);
    program[0] = 'M';
    program[1] = 'Z';
    program[2] = (uint8_t)(size % 512);
    program[4] = (uint8_t)((size + 511) / 512);
    program[8] = 2;               // paragraphs of header
    program[12] = program[13] = 0xFF;
    program[16] = 0x00;           // sp
    program[17] = 0x02;
    program[24] = 28;
    memcpy(program + 32, code, sizeof(code));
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
    pb_view_table(left, PB_TOP_LEFT);
    pb_view_table(right, PB_TOP_RIGHT);
    int differ = 0, first = 0;
    for (int i = 0; i < PB_TABLE_W * PB_TABLE_H; i++) {
        differ += left[i] != right[PB_TABLE_W * PB_TABLE_H - 1 - i];  // turned by half a turn
        first += left[i] != left[0];
    }
    CHECK(differ == 0);
    CHECK(first > PB_TABLE_W * PB_TABLE_H / 2);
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
    uint8_t* const got  = pb_file_load("a.hi", &size);
    CHECK(got != NULL && size == 6 && memcmp(got, "second", 6) == 0);
    free(got);
    CHECK(pb_file_load("none", &size) == NULL);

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
    CHECK(pb_file_exists("TABLE1.PRG") && !pb_file_exists("TABLE2.PRG"));
    uint8_t* const table = pb_file_load("TABLE1.PRG", &size);
    CHECK(table != NULL && size == 3000 && table[2047] == 0x11 && table[2048] == 0x22 && table[2999] == 0x22);
    free(table);
}

int main(int argc, char** argv) {
    dir = argc > 1 ? argv[1] : ".";
    make_module();
    pb_music_init(44100);
    CHECK(pb_machine_init(pbp_alloc));
    music();
    machine();
    views();  // needs the memory that the machine gave the card
    files();
    printf(bad ? "%d checks failed\n" : "all good\n", bad);
    return bad != 0;
}
