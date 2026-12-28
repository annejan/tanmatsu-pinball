// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The whole app on a PC without a window: keys from a script (pb_script.h),
// pictures into PPM files, time that goes as fast as the program does.
//   pbapp <data folder> <output folder> <script>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pb_app.h"
#include "pb_platform.h"
#include "pb_script.h"

static const char*      data_dir;
static const char*      save_dir;
static uint64_t         now_us;
static uint16_t         pictures[3][PBP_MAX_W * PBP_MAX_H];
static int              number, shots, locks;
static pbp_audio_fill_t fill;
static uint64_t         sounded;
static long             loud, presented;

bool pbp_poll(pbp_event_t* ev) {
    if (pb_script_poll((uint32_t)(now_us / 1000), ev)) {
        return true;
    }
    if (pb_script_ended()) {
        *ev = (pbp_event_t){PBP_QUIT, 0, true};
        return true;
    }
    return false;
}

uint32_t pbp_pad(void) {
    return pb_script_pad();
}

bool pbp_bumped(float threshold) {
    (void)threshold;
    return pb_script_take_bump();
}

uint16_t* pbp_picture(void) {
    number = (number + 1) % 3;
    return pictures[number];
}

void pbp_present(const uint16_t* p, int w, int h, float aspect) {
    presented++;
    if (!pb_script_take_shot()) {
        return;
    }
    char path[512];
    snprintf(path, sizeof(path), "%s/app%03d.ppm", save_dir, shots++);
    FILE* f = fopen(path, "wb");
    if (f == NULL) {
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) {
        fputc((p[i] >> 11) * 255 / 31, f);
        fputc(((p[i] >> 5) & 63) * 255 / 63, f);
        fputc((p[i] & 31) * 255 / 31, f);
    }
    fclose(f);
    printf("%8.3f s: %s %dx%d aspect %.3f\n", now_us / 1e6, path, w, h, (double)aspect);
}

void pbp_background(void (*work)(void)) {
    work();
}

bool pbp_background_busy(void) {
    return false;
}

uint64_t pbp_micros(void) {
    return now_us;
}

void pbp_wait_until(uint64_t t) {
    if (t > now_us) {
        now_us = t;
    }
    static int16_t block[2 * 512];
    while (fill != NULL && (sounded + 512) * 1000000 / PBP_AUDIO_RATE <= now_us) {
        fill(block, 512);
        sounded += 512;
        for (int i = 0; i < 1024; i++) {
            loud += abs(block[i]);
        }
    }
}

void* pbp_alloc(size_t bytes) {
    return calloc(1, bytes);
}

bool pbp_audio_start(pbp_audio_fill_t f) {
    fill = f;
    return true;
}

void pbp_audio_lock(void) {
    if (locks++ != 0) {
        abort();  // never twice
    }
}

void pbp_audio_unlock(void) {
    locks--;
}

void pbp_log(const char* line) {
    printf("%8.3f s: %s\n", now_us / 1e6, line);
}

const char* pbp_data_dir(void) {
    return data_dir;
}

const char* pbp_save_dir(void) {
    return save_dir;
}

int main(int argc, char** argv) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc != 4 || !pb_script_load(argv[3])) {
        fprintf(stderr, "usage: pbapp <data folder> <output folder> <script>\n");
        return 2;
    }
    data_dir = argv[1];
    save_dir = argv[2];
    if (!pb_app_has_data()) {
        printf("no game data\n");
        return 3;
    }
    const char* error = pb_app_run();
    printf("%8.3f s: the app ends: %s; %ld pictures, mean sound level %ld\n", now_us / 1e6, error ? error : "ok",
           presented, sounded ? loud / (long)(sounded * 2) : 0);
    return error != NULL;
}
