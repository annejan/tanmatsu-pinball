// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Pinball Illusions without the app, as fast as it goes:
//   illhost <folder with ILLUSION.386> <output folder> <table> <frames> [high] [play] [every=<frames>]
//           [trace=<seed>]
// `play` starts a game and works the flippers. The output is a picture of the
// whole table every so many frames, the sound, and a line with a checksum.
// `trace` presses keys by chance and writes four numbers for each frame into
// the file trace: hashes of the video memory, the colours and the sound, and
// whether a game is on. tools/go2cpp/compare.go does the same with the Go
// program, so the two files must be the same.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "engine.h"

static std::string          data_dir, out_dir;
static int                  most, every = 600, count;
static bool                 play;
static std::vector<uint8_t> pixels(0x40000);
static std::vector<int16_t> sound;
static uint64_t             check = 14695981039346656037ull;

static FILE*    trace;
static uint32_t chance;
static int      traced;

static uint64_t words(const void* p, size_t n) {
    uint64_t h = 1;
    for (; n >= 8; n -= 8, p = (const uint8_t*)p + 8) {
        uint64_t w;
        memcpy(&w, p, 8);
        h = (h ^ w) * 1099511628211ull;
    }
    for (size_t i = 0; i < n; i++) {
        h = (h ^ ((const uint8_t*)p)[i]) * 1099511628211ull;
    }
    return h;
}

static void trace_frame(const int16_t* block, int samples) {
    static const uint8_t keys[8] = {0x2A, 0x36, 0x2A, 0x36, 0x1C, 0x39, 0x38, 0xB8};
    static bool          held[8];
    ill_video_t          v;
    ill_video(&v);
    const uint64_t out[4] = {words(pixels.data(), pixels.size()), words(v.dac, 768), words(block, (size_t)samples * 4),
                             ill_no_game()};
    fwrite(out, sizeof(out), 1, trace);
    if (traced % 1000 == 200 || traced % 1000 == 210) {  // a new game, when none is on
        ill_key(0x3B, traced % 1000 == 200);
    }
    chance         = chance * 1664525 + 1013904223;
    const uint32_t k = chance >> 16 & 7;
    if (traced > 300 && chance >> 24 < 14) {
        held[k] = !held[k];
        ill_key(keys[k], held[k]);
    }
    traced++;
}

static void add(const void* p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        check = (check ^ ((const uint8_t*)p)[i]) * 1099511628211ull;
    }
}

static uint8_t* load(const char* name, size_t* size) {
    FILE* f = fopen((data_dir + "/" + name).c_str(), "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    *size = (size_t)ftell(f);
    rewind(f);
    uint8_t* d = (uint8_t*)malloc(*size + 1);
    *size      = fread(d, 1, *size, f);
    fclose(f);
    return d;
}

static void picture() {
    char path[300];
    snprintf(path, sizeof(path), "%s/%06d.ppm", out_dir.c_str(), count);
    FILE*       f = fopen(path, "wb");
    ill_video_t v;
    ill_video(&v);
    fprintf(f, "P6 %d %d 255\n", ILL_TABLE_W, ILL_DISPLAY_H + ILL_TABLE_H);
    for (int y = 0; y < ILL_DISPLAY_H + ILL_TABLE_H; y++) {
        const int line = y < ILL_DISPLAY_H ? y : y - ILL_DISPLAY_H + ILL_TABLE_LINE;
        for (int x = 0; x < ILL_TABLE_W; x++) {
            const uint8_t* c = v.dac + 3 * pixels[(size_t)(line * ILL_TABLE_W + x)];
            for (int i = 0; i < 3; i++) {
                fputc(c[i] << 2 | c[i] >> 4, f);
            }
        }
    }
    fclose(f);
}

static bool drawn() {
    ill_video_t v;
    ill_video(&v);
    add(&v.start, sizeof(v.start));
    if (count % 10 == 0) {
        add(pixels.data(), pixels.size());
    }
    if (count % every == every - 1) {
        picture();
    }
    return true;
}

static bool frame() {
    const int samples = 44100 / ill_rate();
    sound.resize(sound.size() + (size_t)samples * 2);
    ill_sound(sound.data() + sound.size() - samples * 2, samples);
    if (trace != NULL && (traced > 0 || ill_no_game())) {
        trace_frame(sound.data() + sound.size() - samples * 2, samples);
        return traced < most;
    }
    if (play) {
        const int t = count % 97;
        if (count == 200) ill_key(0x3B, true);
        if (count == 210) ill_key(0x3B, false);
        if (count > 300 && count % 150 == 0) ill_key(0x1C, true);
        if (count > 300 && count % 150 == 9) ill_key(0x1C, false);
        if (t == 5) ill_key(0x2A, true);
        if (t == 20) ill_key(0x2A, false);
        if (t == 40) ill_key(0x36, true);
        if (t == 55) ill_key(0x36, false);
        if (count % 701 == 700) ill_key(0x39, true);
        if (count % 701 == 10) ill_key(0x39, false);
    }
    return ++count < most;
}

static void quiet() {}
static void log(const char* line) { printf("log: %s\n", line); }

int main(int argc, char** argv) {
    if (argc < 5) {
        return 2;
    }
    data_dir      = argv[1];
    out_dir       = argv[2];
    most          = atoi(argv[4]);
    ill_start_t s = {};
    for (int i = 5; i < argc; i++) {
        s.high = s.high || strcmp(argv[i], "high") == 0;
        play   = play || strcmp(argv[i], "play") == 0;
        if (strncmp(argv[i], "every=", 6) == 0) {
            every = atoi(argv[i] + 6);
        }
        if (strncmp(argv[i], "trace=", 6) == 0) {
            chance = (uint32_t)atoi(argv[i] + 6);
            trace  = fopen((out_dir + "/trace").c_str(), "wb");
        }
    }
    s.table     = atoi(argv[3]);
    s.rate      = 44100;
    s.load      = load;
    s.allocate  = [](size_t n) { return calloc(1, n); };
    s.pixels    = pixels.data();
    s.drawn     = drawn;
    s.frame     = frame;
    s.lock      = quiet;
    s.unlock    = quiet;
    s.log       = log;
    s.scrolling = 1;
    const ill_result_t result = ill_play(&s);
    add(sound.data(), sound.size() * 2);
    FILE*          f     = fopen((out_dir + "/sound.wav").c_str(), "wb");
    const uint32_t bytes = (uint32_t)sound.size() * 2;
    uint32_t       h[11] = {0x46464952, bytes + 36, 0x45564157, 0x20746D66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, bytes};
    fwrite(h, 1, 44, f);
    fwrite(sound.data(), 1, bytes, f);
    fclose(f);
    if (trace != NULL) {
        fclose(trace);
    }
    ill_counts_t c;
    ill_counts(&c);
    printf("table %d: result %d, %d frames, %u KB, check %016llx\n", s.table, (int)result, count, c.memory / 1024,
           (unsigned long long)check);
    return result == ILL_FAILED;
}
