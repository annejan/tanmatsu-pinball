// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Runs one table on a PC with keys from a script; pictures go to PPM files,
// the sound to a WAV file, the numbers to stdout. As fast as it goes.
//
// A line of the script is "<frame> key|down|up <scancode, hex, E0xx for the
// arrows>", "<frame> shot [name]" (the screen) or "<frame> table [name]" (the
// whole table). "key" is down and, 4 frames later, up.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "cpu.h"
#include "cpu_addr_space.h"
#include "pb_machine.h"
#include "pb_music.h"
#include "pb_vga.h"
#include "pb_view.h"

#define RATE 44100

static const char* out_dir;

static void* take(size_t n) {
    return calloc(1, n);
}

static void log_line(const char* line) {
    printf("[machine] %s\n", line);
}

static uint8_t* load(const char* dir, const char* name, size_t* size) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    *size = (size_t)ftell(f);
    rewind(f);
    uint8_t* p = malloc(*size + 1);
    if (fread(p, 1, *size, f) != *size) {
        *size = 0;
    }
    fclose(f);
    return p;
}

static void picture(const char* name, const uint16_t* p, int w, int h) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", out_dir, name);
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
}

static const char* data_dir;

// The names in the program are in small letters, those of the CD in capitals.
static uint8_t* load_named(const char* name, size_t* size) {
    char big[32];
    int  n = 0;
    for (; name[n] != '\0' && n < 31; n++) {
        big[n] = (char)(name[n] >= 'a' && name[n] <= 'z' ? name[n] - 32 : name[n]);
    }
    big[n] = '\0';
    return load(data_dir, big, size);
}

static void key(unsigned code, bool down) {
    if (code > 0xFF) {
        pb_machine_key(0xE0);
    }
    pb_machine_key((uint8_t)((code & 0x7F) | (down ? 0 : 0x80)));
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(int argc, char** argv) {
    if (argc < 5) {
        fprintf(stderr, "usage: pbhost <data> <output> <table> <seconds> [script] [option=value ...]\n");
        return 2;
    }
    out_dir            = argv[2];
    const int  table   = atoi(argv[3]);
    pb_start_t s       = {.table = table, .options = {.scrolling = 1}};
    FILE*      script  = NULL;
    for (int i = 5; i < argc; i++) {
        int v;
        if (sscanf(argv[i], "balls=%d", &v) == 1) s.options.balls = (uint8_t)v;
        else if (sscanf(argv[i], "angle=%d", &v) == 1) s.options.angle = (uint8_t)v;
        else if (sscanf(argv[i], "scrolling=%d", &v) == 1) s.options.scrolling = (uint8_t)v;
        else if (sscanf(argv[i], "music_off=%d", &v) == 1) s.options.music_off = (uint8_t)v;
        else if (sscanf(argv[i], "high=%d", &v) == 1) s.options.high = (uint8_t)v;
        else if (sscanf(argv[i], "mono=%d", &v) == 1) s.options.mono = (uint8_t)v;
        else if (sscanf(argv[i], "budget=%d", &v) == 1) pb_loop_budget = v;
        else if (sscanf(argv[i], "game=%d", &v) == 1) s.game = (pb_game_t)v;
        else if (sscanf(argv[i], "dreams=%d", &v) == 1) pb_dreams_budget = v;
        else if (sscanf(argv[i], "players=%d", &v) == 1) s.players = v;
        else if (sscanf(argv[i], "epic=%d", &v) == 1) pb_epic_budget = v;
        else if (sscanf(argv[i], "rounds=%d", &v) == 1) pb_loop_rounds = v;
        else if ((script = fopen(argv[i], "r")) == NULL) { perror(argv[i]); return 2; }
    }
    char name[32];
    data_dir = argv[1];
    s.load   = load_named;
    if (s.game == PB_FANTASIES) {
        snprintf(name, sizeof(name), "TABLE%d.PRG", table);
        s.program = load(argv[1], name, &s.program_size);
        snprintf(name, sizeof(name), "TABLE%d.MOD", table);
        s.module = load(argv[1], name, &s.module_size);
        snprintf(name, sizeof(name), "table%d.hi", table);
    } else if (s.game == PB_EPIC) {
        snprintf(name, sizeof(name), "EP%d.EXE", table);
        s.program = load(argv[1], name, &s.program_size);
        snprintf(name, sizeof(name), "SONG%d.PSM", table);
        s.module = load(argv[1], name, &s.module_size);
        snprintf(name, sizeof(name), "SFX%d.PIN", table);
        s.effects = load(argv[1], name, &s.effects_size);
        s.rate    = RATE;
        snprintf(name, sizeof(name), "epic%d.hi", table);
    } else {
        s.program = load(argv[1], s.game == PB_DREAMS1 ? "PD.EXE" : "PD2.EXE", &s.program_size);
        snprintf(name, sizeof(name), "dreams%d.hi", (int)s.game);
    }
    char highs_name[32];
    snprintf(highs_name, sizeof(highs_name), "%s", name);
    size_t highs_size = 0;
    s.highs           = load(out_dir, name, &highs_size);
    if (highs_size != pb_highs_size(s.game)) {
        s.highs = NULL;
    }
    pb_music_init(RATE);
    pb_machine_host(&(pb_host_t){.log = log_line});
    if (!pb_machine_init(take) || !pb_machine_start(&s)) {
        fprintf(stderr, "could not start\n");
        return 1;
    }

    char path[512];
    snprintf(path, sizeof(path), "%s/sound.wav", out_dir);
    FILE* wav = fopen(path, "wb");
    for (int i = 0; i < 44 && wav; i++) {
        fputc(0, wav);
    }
    const int        rate = pb_machine_rate(), frames = (int)(atof(argv[4]) * rate);
    static uint16_t  screen[PB_SCREEN_W * PB_SCREEN_H], whole[PB_TABLE_W * PB_TABLE_H];
    static int16_t   sound[2 * 2048];
    static unsigned  up_code[1024];
    static int       up_at[1024];
    int              head;
    static pb_look_t look;
    uint32_t         further;
    int              ups = 0, n = 0, samples = 0;
    uint32_t         worst = 0, all = 0, inside = 0, unknown = 0;
    static uint32_t  each[1 << 20], whole_frame[1 << 20];
    unsigned         next_frame = 0;
    char             line[128], what[16] = "", arg[64] = "";
    bool             have = false;
    double           t_machine = 0, t_view = 0, t_table = 0, t_sound = 0;
    for (; n < frames; n++) {
        for (int i = 0; i < ups; i++) {
            if (up_at[i] == n) {
                key(up_code[i], false);
                up_at[i] = -1;
            }
        }
        for (;;) {
            if (!have) {
                if (script == NULL || fgets(line, sizeof(line), script) == NULL) {
                    break;
                }
                arg[0] = '\0';
                if (sscanf(line, "%u %15s %63s", &next_frame, what, arg) < 2) {
                    continue;
                }
                have = true;
            }
            if (next_frame > (unsigned)n) {
                break;
            }
            have                = false;
            const unsigned code = (unsigned)strtoul(arg, NULL, 16);
            if (!strcmp(what, "key") || !strcmp(what, "down")) {
                key(code, true);
                if (what[0] == 'k' && ups < 1024) {
                    up_code[ups] = code;
                    up_at[ups++] = n + 4;
                }
            } else if (!strcmp(what, "up")) {
                key(code, false);
            } else if (!strcmp(what, "shot")) {
                int w, h;
                pb_view_take(&look);
        pb_view_screen(&look, screen, &w, &h);
                char title[96];
                snprintf(title, sizeof(title), "%s%06d", arg, n);
                picture(title, screen, w, h);
            } else if (!strcmp(what, "table")) {
                pb_machine_table_place(&head, &further);
                pb_view_take(&look);
                pb_view_table(&look, whole, pb_machine_table_lines(), PB_TOP_LEFT, head, further);
                char title[96];
                snprintf(title, sizeof(title), "%s%06d-table", arg, n);
                picture(title, whole, pb_machine_table_lines(), PB_TABLE_H);
            }
        }
        const double t0 = now();
        const bool   on = pb_machine_frame();
        const double t1 = now();
        int          w, h;
        pb_view_take(&look);
        pb_view_screen(&look, screen, &w, &h);
        const double t2 = now();
        pb_machine_table_place(&head, &further);
        pb_view_table(&look, whole, pb_machine_table_lines(), PB_TOP_RIGHT, head, further);
        const double t3 = now();
        const int    count = RATE * (n + 1) / rate - RATE * n / rate;
        pb_machine_sound(sound, count);
        const double t4 = now();
        t_machine += t1 - t0;
        t_view += t2 - t1;
        t_table += t3 - t2;
        t_sound += t4 - t3;
        if (wav) {
            fwrite(sound, 4, (size_t)count, wav);
        }
        samples += count;
        pb_counts_t c;
        pb_machine_counts(&c);
        unknown += c.unknown;
        all += c.instructions;
        inside += c.callbacks;
        each[n]        = c.callbacks;
        whole_frame[n] = c.instructions;
        if (c.callbacks > worst) {
            worst = c.callbacks;
        }
        const uint8_t* highs = pb_machine_highs();
        if (highs != NULL) {
            printf("frame %d: new high scores\n", n);
            snprintf(path, sizeof(path), "%s/%s", out_dir, highs_name);
            FILE* f = fopen(path, "wb");
            if (f) {
                fwrite(highs, 1, pb_highs_size(s.game), f);
                fclose(f);
            }
        }
        if (!on) {
            n++;
            break;
        }
    }
    if (wav) {
        const uint32_t bytes = (uint32_t)samples * 4;
        const uint32_t head[11] = {0x46464952, bytes + 36, 0x45564157, 0x20746D66, 16, 0x00020001, RATE, RATE * 4,
                                   0x00100004, 0x61746164, bytes};
        rewind(wav);
        fwrite(head, 4, 11, wav);
        fclose(wav);
    }
    int over[4] = {0};
    for (int i = 0; i < n; i++) {
        over[0] += each[i] > 10000;
        over[1] += each[i] > 20000;
        over[2] += each[i] > 40000;
        over[3] += each[i] > 80000;
    }
    const double f = n > 0 ? n : 1;
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < PB_RAM_SIZE; i++) {
        hash = (hash ^ pb_ram[i]) * 16777619u;
    }
    for (uint32_t i = 0; i < PB_VGA_WORDS; i++) {
        hash = (hash ^ pb_vga.vram[i]) * 16777619u;
    }
    printf("state %08x; %d frames at %d Hz; instructions a frame: %.0f, in interrupts %.0f, worst %u "
           "(frames over 10k %d, 20k %d, 40k %d, 80k %d); unknown calls %u\n",
           hash, n, rate, all / f, inside / f, worst, over[0], over[1], over[2], over[3], unknown);
    uint32_t scores[PB_EPIC_PLAYERS];
    if (pb_machine_scores(scores)) {
        printf("scores %u %u %u %u\n", scores[0], scores[1], scores[2], scores[3]);
    }
    uint32_t most = 0, late = 0;
    for (int i = 200; i < n; i++) {  // after the start
        most = whole_frame[i] > most ? whole_frame[i] : most;
        late += whole_frame[i] > 60000;
    }
    printf("after 200 frames: worst whole frame %u instructions, %u over 60k\n", most, late);
    printf("host time a frame: machine %.0f us, screen %.0f us, table %.0f us, sound %.0f us\n", t_machine / f * 1e6,
           t_view / f * 1e6, t_table / f * 1e6, t_sound / f * 1e6);
    return 0;
}
