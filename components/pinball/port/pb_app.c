// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The app: a menu in place of the games' own menus (programs of their own), the
// settings, the high scores, and the loop around a table.

#include "pb_app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine.h"  // of components/illusions
#include "font8x8.h"
#include "pb_archive.h"
#include "pb_files.h"
#include "pb_machine.h"
#include "pb_music.h"
#include "pb_platform.h"
#include "pb_vga.h"
#include "pb_view.h"

_Static_assert(PBP_MAX_W * PBP_MAX_H >= PB_TABLE_W * PB_TABLE_H, "the whole table");
_Static_assert(PBP_MAX_W >= ILL_DISPLAY_H + ILL_TABLE_H && PBP_MAX_H >= ILL_TABLE_W, "that of Illusions");
_Static_assert(PBP_MAX_W * PBP_MAX_H >= PB_SCREEN_W * PB_SCREEN_H, "the screen");

enum {
    K_ESC   = 0x01,
    K_BACK  = 0x0E,
    K_TAB   = 0x0F,
    K_Y     = 0x15,
    K_P     = 0x19,
    K_ENTER = 0x1C,
    K_Z     = 0x2C,
    K_LEFT_FLIPPER  = 0x2A,
    K_RIGHT_FLIPPER = 0x36,
    K_SPACE = 0x39,
    K_F1    = 0x3B,
    K_UP    = 0xE048,
    K_LEFT  = 0xE04B,
    K_RIGHT = 0xE04D,
    K_DOWN  = 0xE050,
};

#define GAMES 5
#define MOST_TABLES 13

// By pb_game_t, which is also the pb_files_t of its files
typedef struct {
    const char* title;  // 12 letters at most
    int         count;  // of its tables
    const char* tables[MOST_TABLES];
    const char* highs;  // the name of its high-score file; %d: the table
} game_t;

static const game_t games[GAMES] = {
    [PB_FANTASIES] = {"FANTASIES", 4, {"Party Land", "Speed Devils", "Billion Dollar Gameshow", "Stones N Bones"}, "table%d.hi"},
    [PB_DREAMS1]   = {"DREAMS", 4, {"Ignition", "Steel Wheel", "Beat Box", "Nightmare"}, "dreams1.hi"},
    [PB_DREAMS2]   = {"DREAMS 2", 4, {"Neptune", "Safari", "Revenge of the Robot Warriors", "Stall Turn"}, "dreams2.hi"},
    [PB_EPIC]      = {"EPIC PINBALL", 13, {"Super Android", "Pot of Gold", "Excalibur", "Crash and Burn", "Magic", "Jungle Pinball",
                      "Deep Sea", "Enigma", "Cyborgirl", "Pangaea", "Space Journey", "Toy Factory", "African Safari"}, "epic%d.hi"},
    [PB_ILLUSIONS] = {"ILLUSIONS", 4, {"Law 'n Justice", "Babewatch", "Extreme Sports", "The Vikings"}, "illusions%d.hi"},
};
_Static_assert((int)PB_FILES_DREAMS1 == (int)PB_DREAMS1 && (int)PB_FILES_DREAMS2 == (int)PB_DREAMS2 &&
               (int)PB_FILES_EPIC == (int)PB_EPIC && (int)PB_FILES_ILLUSIONS == (int)PB_ILLUSIONS, "the same order");

// The files of a table are there.
static bool there[GAMES][MOST_TABLES];

static bool has_table(int game) {
    for (int i = 0; i < games[game].count; i++) {
        if (there[game][i]) {
            return true;
        }
    }
    return false;
}

// The first game, from `game` on in steps of `step`, that has a table
static int find_game(int game, int step) {
    for (int i = 0; i < GAMES && !has_table(game); i++) {
        game = (game + step + GAMES) % GAMES;
    }
    return game;
}

// Settings

typedef enum { VIEW_SCROLL, VIEW_TOP_LEFT, VIEW_TOP_RIGHT, VIEWS } view_t;

static uint8_t balls, angle, scrolling = 1, music_off, high, mono, view, bumps;

// m/s2, by the value of `bumps`. Flippers alone shake the badge with 2 at most.
static const float bump_threshold[] = {0, 6, 4};

typedef struct {
    const char* key;
    const char* title;
    uint8_t*    value;
    int         count;
    const char* names[3];
} setting_t;

static const setting_t settings[] = {
    {"view", "View", &view, VIEWS, {"Scrolling", "Whole, top left", "Whole, top right"}},
    {"balls", "Balls", &balls, 2, {"Three", "Five"}},
    {"angle", "Table angle (not Dreams)", &angle, 2, {"High", "Low"}},
    {"scrolling", "Scroll (Fantasies, Illusions)", &scrolling, 3, {"Hard", "Medium", "Soft"}},
    {"lines", "Lines (not Epic)", &high, 2, {"Normal", "350 at 70 Hz"}},
    {"music", "Music in a game", &music_off, 2, {"On", "Off"}},
    {"colour", "Colours (not Epic)", &mono, 2, {"Colour", "Grey"}},
    {"bump", "Bump the badge to nudge", &bumps, 3, {"Off", "Hard bump", "Light bump"}},
};
#define SETTINGS ((int)(sizeof(settings) / sizeof(settings[0])))

static void settings_path(char* path, size_t size) {
    snprintf(path, size, "%s/settings.txt", pbp_save_dir());
}

static void load_settings(void) {
    char path[96], line[64], key[16];
    settings_path(path, sizeof(path));
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        int value;
        if (sscanf(line, "%15[a-z]=%d", key, &value) != 2) {
            continue;
        }
        for (int i = 0; i < SETTINGS; i++) {
            if (strcmp(key, settings[i].key) == 0 && value >= 0 && value < settings[i].count) {
                *settings[i].value = (uint8_t)value;
            }
        }
    }
    fclose(f);
}

static void save_settings(void) {
    char path[96], text[256];
    int  n = 0;
    for (int i = 0; i < SETTINGS; i++) {
        n += snprintf(text + n, sizeof(text) - (size_t)n, "%s=%d\n", settings[i].key, *settings[i].value);
    }
    settings_path(path, sizeof(path));
    if (!pb_file_save(path, text, (size_t)n)) {
        pbp_log("the settings could not be saved");
    }
}

// High scores, in the form of the games' own files. Fantasies: a file for each
// table, four times 12 decimal digits, one a byte, then three letters and a
// zero. Dreams: a file for its four tables, for each four times three
// letters and six bytes of two digits. Epic: this app's own, as Fantasies.
// Illusions: for each table its 50 bytes of the game's own record, five scores.

static void highs_path(char* path, size_t size, pb_game_t game, int table) {
    const int n = snprintf(path, size, "%s/", pbp_save_dir());
    snprintf(path + n, size - (size_t)n, games[game].highs, table);
}

static bool own_files(pb_game_t game) {  // each table has one
    return game == PB_FANTASIES || game == PB_EPIC || game == PB_ILLUSIONS;
}

static int score_count(pb_game_t game) {  // of a table
    return game == PB_ILLUSIONS ? 5 : 4;
}

typedef struct {
    uint8_t digits[12];
    char    name[4];
} high_t;

// The nth score of a table (from 1). False: not a score
static bool get_high(pb_game_t game, const uint8_t* file, int table, int n, high_t* out) {
    if (game == PB_ILLUSIONS) {
        return ill_get_high(file, n, out->digits, out->name);
    }
    const uint8_t* const p = own_files(game) ? file + n * 16 : file + (table - 1) * 36 + n * 9;
    bool                 good = true;
    for (int d = 0; d < 12; d++) {
        out->digits[d] = own_files(game) ? p[d] : (uint8_t)((p[3 + d / 2] >> (d % 2 == 0 ? 4 : 0)) & 15);
        good           = good && out->digits[d] <= 9;
    }
    memcpy(out->name, own_files(game) ? p + 12 : p, 3);
    out->name[3] = '\0';
    return good;
}

static bool load_highs(pb_game_t game, int table, uint8_t* out) {
    char path[96];
    highs_path(path, sizeof(path), game, table);
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    bool good = fread(out, 1, pb_highs_size(game), f) == pb_highs_size(game);
    fclose(f);
    const int count = score_count(game);
    for (int i = 0; good && i < (own_files(game) ? count : 4 * count); i++) {
        high_t high;
        good = get_high(game, out, 1 + i / count, i % count, &high);
    }
    if (!good) {
        pbp_log("a high-score file with other contents: not used");
    }
    return good;
}

static void save_highs(pb_game_t game, int table, const uint8_t* highs) {
    char path[96];
    highs_path(path, sizeof(path), game, table);
    pbp_log(pb_file_save(path, highs, pb_highs_size(game)) ? "high scores saved" : "the high scores could not be saved");
}

// Input: the pad becomes keys

static uint32_t pad_was;

typedef struct {
    uint32_t buttons;
    uint16_t key;
} pad_map_t;

static const pad_map_t pad_play[] = {
    {PBP_PAD_LB | PBP_PAD_LT | PBP_PAD_LEFT, K_LEFT_FLIPPER},
    {PBP_PAD_RB | PBP_PAD_RT | PBP_PAD_RIGHT | PBP_PAD_B, K_RIGHT_FLIPPER},
    {PBP_PAD_A | PBP_PAD_DOWN, K_DOWN},
    {PBP_PAD_X | PBP_PAD_UP, K_SPACE},
    {PBP_PAD_Y, K_Y},
    {PBP_PAD_START, K_F1},
    {PBP_PAD_BACK, K_ESC},
};
static const pad_map_t pad_menu[] = {
    {PBP_PAD_UP, K_UP},     {PBP_PAD_DOWN, K_DOWN},   {PBP_PAD_LEFT | PBP_PAD_LB, K_LEFT},
    {PBP_PAD_RIGHT | PBP_PAD_RB, K_RIGHT}, {PBP_PAD_A | PBP_PAD_START, K_ENTER}, {PBP_PAD_B | PBP_PAD_BACK, K_ESC},
};

// The next event of the keyboard or the pad. `pad_now` is the pad's state for
// this frame; map entries that changed come one at a time.
static bool next_event(pbp_event_t* ev, uint32_t pad_now, const pad_map_t* map, int count) {
    if (pbp_poll(ev)) {
        return true;
    }
    for (int i = 0; i < count; i++) {
        const bool is = pad_now & map[i].buttons, was = pad_was & map[i].buttons;
        if (is != was) {
            pad_was = (pad_was & ~map[i].buttons) | (pad_now & map[i].buttons);
            *ev     = (pbp_event_t){PBP_KEY, map[i].key, is};
            return true;
        }
    }
    pad_was = pad_now;
    return false;
}

// The menu's picture: 400 x 240, two panel pixels for one

#define W 400
#define H 240
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

static const uint16_t BLACK = RGB(8, 8, 12), DIM = RGB(44, 34, 20), AMBER = RGB(255, 176, 40),
                      WHITE = RGB(240, 236, 224), GREY = RGB(130, 126, 118);

static void text_at(uint16_t* p, int x, int y, const char* text, uint16_t colour) {
    for (; *text != '\0' && x + 8 <= W; text++, x += 8) {
        const char c = *text >= ' ' && *text <= '~' ? *text : '?';
        for (int row = 0; row < 8; row++) {
            for (int bit = 0; bit < 8; bit++) {
                if (font8x8[c - ' '][row] & (1 << bit)) {
                    p[(y + row) * W + x + bit] = colour;
                }
            }
        }
    }
}

static void text_right(uint16_t* p, int x, int y, const char* text, uint16_t colour) {
    text_at(p, x - 8 * (int)strlen(text), y, text, colour);
}

// The title on a dot matrix, as the tables have one: 100 x 12 dots
static void matrix(uint16_t* p, const char* title) {
    const int start = (100 - 8 * (int)strlen(title)) / 2;
    for (int y = 0; y < 12; y++) {
        for (int x = 0; x < 100; x++) {
            const int  at = x - start, row = y - 2;
            const bool on = at >= 0 && row >= 0 && row < 8 && at / 8 < (int)strlen(title) &&
                            (font8x8[title[at / 8] - ' '][row] & (1 << (at % 8)));
            for (int i = 0; i < 9; i++) {
                p[(8 + y * 4 + i / 3) * W + x * 4 + i % 3] = on ? AMBER : DIM;
            }
        }
    }
}

static uint16_t* menu_begin(const char* title) {
    uint16_t* p = pbp_picture();
    for (int i = 0; i < W * H; i++) {
        p[i] = BLACK;
    }
    matrix(p, title);
    return p;
}

#define FRAME_US 16667

// Waits for the next key of a menu, some 60 looks a second. 0: leave the app.
static uint16_t menu_key(uint16_t* picture) {
    pbp_present(picture, W, H, 1.0f);
    for (;;) {
        const uint32_t pad = pbp_pad();
        pbp_event_t    ev;
        while (next_event(&ev, pad, pad_menu, sizeof(pad_menu) / sizeof(pad_menu[0]))) {
            if (ev.type == PBP_QUIT) {
                return 0;
            }
            if (ev.down) {
                return ev.code;
            }
        }
        pbp_wait_until(pbp_micros() + FRAME_US);
    }
}

// False: leave the app
static bool settings_menu(void) {
    int at = 0;
    for (;;) {
        uint16_t* p = menu_begin("SETTINGS");
        for (int i = 0; i < SETTINGS; i++) {
            const int      y = 76 + i * 18;
            const uint16_t c = i == at ? AMBER : WHITE;
            text_at(p, 48, y, settings[i].title, c);
            text_right(p, 352, y, settings[i].names[*settings[i].value], c);
            if (i == at) {
                text_at(p, 32, y, ">", c);
            }
        }
        text_at(p, 48, 220, "Left, right: change   Esc: back", GREY);
        const uint16_t key = menu_key(p);
        const setting_t* s = &settings[at];
        switch (key) {
            case 0: save_settings(); return false;
            case K_ESC:
            case K_BACK: save_settings(); return true;
            case K_UP: at = (at + SETTINGS - 1) % SETTINGS; break;
            case K_DOWN: at = (at + 1) % SETTINGS; break;
            case K_LEFT: *s->value = (uint8_t)((*s->value + s->count - 1) % s->count); break;
            case K_RIGHT:
            case K_SPACE:
            case K_ENTER: *s->value = (uint8_t)((*s->value + 1) % s->count); break;
            default: break;
        }
    }
}

static bool highs_menu(int game) {
    int table = 0;
    for (;;) {
        const char* const name = games[game].tables[table];
        uint16_t*         p    = menu_begin("HIGH SCORES");
        text_at(p, (W - 8 * (int)strlen(name)) / 2, 80, name, AMBER);
        uint8_t h[PB_HIGHS_MOST];
        if (load_highs((pb_game_t)game, table + 1, h)) {
            for (int i = 0; i < score_count((pb_game_t)game); i++) {
                high_t high;
                get_high((pb_game_t)game, h, table + 1, i, &high);
                char number[17] = "";
                int  n  = 0;
                bool on = false;
                for (int d = 0; d < 12; d++) {
                    on = on || high.digits[d] != 0 || d == 11;
                    if (on) {
                        number[n++] = (char)('0' + high.digits[d]);
                        if (d % 3 == 2 && d != 11) {
                            number[n++] = ',';
                        }
                    }
                }
                const char place[4] = {(char)('1' + i), '.', '\0'};
                text_at(p, 72, 108 + i * 20, place, GREY);
                text_at(p, 104, 108 + i * 20, high.name, WHITE);
                text_right(p, 328, 108 + i * 20, number, WHITE);
            }
        } else {
            text_at(p, (W - 27 * 8) / 2, 128, "Play the table once to see", GREY);
            text_at(p, (W - 27 * 8) / 2, 142, "its list here.", GREY);
        }
        text_at(p, 48, 220, "Left, right: table   Esc: back", GREY);
        switch (menu_key(p)) {
            case 0: return false;
            case K_LEFT:
            case K_UP:
                if (--table < 0) {
                    game  = find_game((game + GAMES - 1) % GAMES, -1);
                    table = games[game].count - 1;
                }
                break;
            case K_RIGHT:
            case K_DOWN:
                if (++table >= games[game].count) {
                    table = 0;
                    game  = find_game((game + 1) % GAMES, 1);
                }
                break;
            default: return true;
        }
    }
}

// Epic leaves the list of high scores to its front end, so it is done here.

static void number_text(uint32_t score, char out[16]) {
    char digits[12];
    int  n = 0, length = snprintf(digits, sizeof(digits), "%lu", (unsigned long)score);
    for (int i = 0; i < length; i++) {
        out[n++] = digits[i];
        if ((length - i) % 3 == 1 && i + 1 < length) {
            out[n++] = ',';
        }
    }
    out[n] = '\0';
}

// Three letters. False: leave the app
static bool ask_name(const char* table, int player, uint32_t score, char name[4]) {
    static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789";
    static const char keys[]    = "QWERTYUIOP\0\0\0\0ASDFGHJKL\0\0\0\0\0ZXCVBNM";  // from scancode 0x10
    static char       last[4]   = "AAA";
    memcpy(name, last, 4);
    for (int at = 0; at < 3;) {
        uint16_t* p = menu_begin("HIGH SCORE");
        char      line[32], number[16];
        number_text(score, number);
        text_at(p, (W - 8 * (int)strlen(table)) / 2, 80, table, AMBER);
        snprintf(line, sizeof(line), "Player %d: %s", player, number);
        text_at(p, (W - 8 * (int)strlen(line)) / 2, 104, line, WHITE);
        for (int i = 0; i < 3; i++) {
            const char letter[2] = {name[i], '\0'};
            text_at(p, 176 + i * 20, 140, letter, i == at ? AMBER : WHITE);
            text_at(p, 176 + i * 20, 150, "-", i == at ? AMBER : DIM);
        }
        text_at(p, 48, 206, "Type three letters, or choose:", GREY);
        text_at(p, 48, 220, "Up, down: letter   Enter: next", GREY);
        const uint16_t key = menu_key(p);
        const char*    was = strchr(letters, name[at]);
        const int      n = (int)sizeof(letters) - 1, now = was != NULL ? (int)(was - letters) : 0;
        if (key == 0) {
            return false;
        } else if (key == K_UP || key == K_RIGHT_FLIPPER) {
            name[at] = letters[(now + 1) % n];
        } else if (key == K_DOWN || key == K_LEFT_FLIPPER) {
            name[at] = letters[(now + n - 1) % n];
        } else if (key == K_ENTER || key == K_RIGHT) {
            at++;
        } else if (key == K_BACK || key == K_LEFT) {
            at = at > 0 ? at - 1 : 0;
        } else if (key == K_ESC) {
            break;
        } else if (key >= 0x10 && key - 0x10u < sizeof(keys) - 1 && keys[key - 0x10] != '\0') {
            name[at++] = keys[key - 0x10];
        }
    }
    memcpy(last, name, 4);
    return true;
}

static bool new_scores(int table, const uint32_t scores[PB_EPIC_PLAYERS]) {
    uint8_t file[PB_HIGHS_MOST];
    if (!load_highs(PB_EPIC, table, file)) {
        memset(file, 0, sizeof(file));
        for (int i = 0; i < 4; i++) {
            memcpy(file + i * 16 + 12, "---", 3);
        }
    }
    for (int player = 0; player < PB_EPIC_PLAYERS; player++) {
        uint8_t  entry[16] = {0};
        uint32_t rest      = scores[player];
        for (int d = 11; d >= 0; d--, rest /= 10) {
            entry[d] = (uint8_t)(rest % 10);
        }
        int place = 0;
        while (place < 4 && memcmp(entry, file + place * 16, 12) <= 0) {
            place++;
        }
        if (scores[player] == 0 || place == 4) {
            continue;
        }
        char       name[4];
        const bool stay = ask_name(games[PB_EPIC].tables[table - 1], player + 1, scores[player], name);
        memcpy(entry + 12, name, 3);
        memmove(file + (place + 1) * 16, file + place * 16, (size_t)(3 - place) * 16);
        memcpy(file + place * 16, entry, 16);
        save_highs(PB_EPIC, table, file);
        if (!stay) {
            return false;
        }
    }
    return true;
}

// The menu shows one game at a time. From 1: a table of *game; 0: leave
static int main_menu(int* game, int* players, const char* note) {
    static int at = 0;
    const bool more = find_game((*game + 1) % GAMES, 1) != *game;
    for (;;) {
        const game_t* const g     = &games[*game];
        const int           count = g->count, items = count + 3;
        uint16_t*           p     = menu_begin(g->title);
        at                        = at < items ? at : items - 1;
        for (int i = 0; i < items; i++) {
            const int   other = i - count;
            const char* name  = other < 0 ? g->tables[i] : other == 0 ? "Settings" : other == 1 ? "High scores" : "Leave";
            int         x = 104, y = 72 + i * 18 + (other >= 0 ? 8 : 0);
            if (count > 4) {  // two columns
                const int rows = (count + 1) / 2;
                x = other >= 0 ? 104 : i < rows ? 48 : 232;
                y = other >= 0 ? 160 + other * 13 : 66 + i % rows * 13;
            }
            text_at(p, x, y, name, i == at ? AMBER : other < 0 && !there[*game][i] ? GREY : WHITE);
            if (other < 0) {
                char number[12];
                snprintf(number, sizeof(number), "%d", i + 1);
                text_right(p, x - 12, y, number, GREY);
            }
            if (i == at) {
                text_at(p, x - (count > 4 && other < 0 ? 11 : 40), y, ">", AMBER);
            }
        }
        if (more) {
            text_at(p, 24, 206, "Left, right: another game", GREY);
        }
        const char* const help = *game == PB_EPIC ? "Enter: one player. F1 to F4: 1 to 4 players."
                                                  : "F1 starts a game. Hold Esc to leave a table.";
        text_at(p, 24, 220, note != NULL ? note : help, note ? AMBER : GREY);
        note               = NULL;
        const uint16_t key = menu_key(p);
        int            go  = -1;
        *players           = 1;
        switch (key) {
            case 0: return 0;
            case K_LEFT: *game = find_game((*game + GAMES - 1) % GAMES, -1); break;
            case K_RIGHT: *game = find_game((*game + 1) % GAMES, 1); break;
            case K_UP: at = (at + items - 1) % items; break;
            case K_DOWN: at = (at + 1) % items; break;
            case K_ENTER:
            case K_SPACE: go = at; break;
            case K_ESC: at = items - 1; break;
            default:
                if (key >= 0x02 && key < 0x02 + 9 && key - 0x02 < count) {
                    go = at = key - 0x02;
                } else if (*game == PB_EPIC && key >= K_F1 && key < K_F1 + PB_EPIC_PLAYERS && at < count) {
                    *players = key - K_F1 + 1;
                    go       = at;
                }
                break;
        }
        if (go >= 0 && go < count) {
            if (there[*game][go]) {
                return go + 1;
            }
            note = "The files of this table are not on the card.";
        } else if ((go == count && !settings_menu()) || (go == count + 1 && !highs_menu(*game)) || go == count + 2) {
            return 0;
        }
    }
}

// The sound

static pbp_stats_t stats;
static pb_game_t   playing;

static void fill(int16_t* samples, int frames) {
    const uint64_t t0 = pbp_micros();
    pbp_audio_lock();
    if (playing == PB_ILLUSIONS) {
        ill_sound(samples, frames);
    } else {
        pb_machine_sound(samples, frames);
    }
    pbp_audio_unlock();
    const uint32_t us = (uint32_t)(pbp_micros() - t0);
    stats.mix_us += us;
    stats.mix_worst = us > stats.mix_worst ? us : stats.mix_worst;
}

void pb_app_stats(pbp_stats_t* out) {
    *out = stats;
    memset(&stats, 0, sizeof(stats));
}

// A table

static uint8_t* load_for_game(const char* name, size_t* size) {
    char big[16];  // names in the program are in small letters, those on the CD in capitals
    int  n = 0;
    for (; name[n] != '\0' && n < 15; n++) {
        big[n] = (char)(name[n] >= 'a' && name[n] <= 'z' ? name[n] - 32 : name[n]);
    }
    big[n] = '\0';
    return pb_file_load((pb_files_t)playing, big, size);
}

static void send_key(uint16_t code, bool down) {
    if (playing != PB_FANTASIES) {
        // Fantasies takes these for flippers too; Dreams has one key a side.
        code = code == 0x1D || code == 0x38 ? K_LEFT_FLIPPER : code == 0xE01D || code == 0xE038 ? K_RIGHT_FLIPPER : code;
    }
    if (playing == PB_ILLUSIONS) {
        // Enter launches the ball, and Enter of the number pad starts a game.
        // The Alt keys push the table sideways.
        code = code == K_DOWN ? K_ENTER : code == K_LEFT ? 0x38 : code == K_RIGHT ? 0xE038 : code;
        if (code == K_ENTER && ill_no_game()) {
            code = 0xE01C;
        }
        ill_key((uint8_t)((code & 0x7F) | (code >= 0xE000 ? 0x80 : 0)), down);
        return;
    }
    if (playing == PB_EPIC && code == K_DOWN) {
        code = 0x1D;  // Ctrl launches the ball and does nothing else. Space also nudges.
    }
    if (code >= 0xE000) {
        pb_machine_key(0xE0);
    }
    pb_machine_key((uint8_t)((code & 0x7F) | (down ? 0 : 0x80)));
}

// What show() leaves for draw()
static struct {
    pb_look_t look;
    int       lines, head;
    uint32_t  further;
    uint8_t   view;
    int       pan;
} shown;

static void draw(void) {
    uint16_t* const p  = pbp_picture();
    const uint64_t  t0 = pbp_micros();
    int             w = shown.lines, h = PB_TABLE_H;
    float           aspect = 1.0f;
    if (playing == PB_ILLUSIONS) {
        if (shown.view == VIEW_SCROLL) {
            pb_view_panned(&shown.look, p, shown.pan, &w, &h);
            aspect = (float)w * 3 / 4 / (float)h;
        } else {
            h = ILL_TABLE_W;
            pb_view_table_of(&shown.look, p, w, h, shown.view == VIEW_TOP_RIGHT ? PB_TOP_RIGHT : PB_TOP_LEFT, shown.head,
                             shown.further);
        }
    } else if (shown.view == VIEW_SCROLL && shown.look.layout.height <= PB_SCREEN_H) {
        pb_view_screen(&shown.look, p, &w, &h);
        // 4:3, as on the monitor
        aspect = h > 0 ? (float)w * 3 / 4 / (float)h : 1.0f;
    } else {
        // Also for the tables of GOG's "Full Table" mode, which never scroll
        pb_view_table(&shown.look, p, w, shown.view == VIEW_TOP_RIGHT ? PB_TOP_RIGHT : PB_TOP_LEFT, shown.head, shown.further);
        if (playing == PB_DREAMS1 || playing == PB_DREAMS2) {
            // Made for 200 lines on a 4:3 monitor: lines are 1.2 pixels apart.
            aspect = 1 / 1.2f;
        }
    }
    const uint64_t t1 = pbp_micros();
    if (w > 0 && h > 0) {
        pbp_present(p, w, h, aspect);
    }
    stats.view_us += (uint32_t)(t1 - t0);
    stats.present_us += (uint32_t)(pbp_micros() - t1);
}

static void show(void) {
    shown.view = view;
    if (playing == PB_ILLUSIONS) {
        ill_video_t v;
        ill_video(&v);
        if (pb_vga.dac_count != v.dac_count) {
            pb_vga.dac_count = v.dac_count;
            memcpy(pb_vga.dac, v.dac, sizeof(pb_vga.dac));
            for (int i = 0; mono && i < 256; i++) {
                uint8_t* const c = &pb_vga.dac[i * 3];
                c[0] = c[1] = c[2] = (uint8_t)((c[0] * 77 + c[1] * 150 + c[2] * 29) >> 8);
            }
        }
        pb_view_take(&shown.look);
        shown.look.layout = (pb_vga_layout_t){v.width, v.height, v.split, (uint32_t)v.start, ILL_TABLE_W / 4};
        shown.pan         = v.pan;
        shown.lines       = ILL_DISPLAY_H + ILL_TABLE_H;
        shown.head        = ILL_DISPLAY_H;
        shown.further     = (ILL_TABLE_LINE - ILL_DISPLAY_H) * ILL_TABLE_W / 4;
        pbp_background(draw);
        return;
    }
    pb_view_take(&shown.look);
    shown.lines = pb_machine_table_lines();
    pb_machine_table_place(&shown.head, &shown.further);
    if (playing == PB_EPIC) {
        // It draws in a hidden picture and then shows that one, so the machine
        // can go on. Only its lamps can come a picture early.
        pbp_background(draw);
    } else {
        draw();
    }
}

typedef enum { TABLE_ENDED, TABLE_LEAVE_APP, TABLE_FAILED } table_result_t;

// The loop around a table: input, the machine, the picture, the wait
static struct {
    pb_game_t      game;
    int            table, rate;
    uint64_t       next;  // the time of the next frame
    uint64_t       began, viewed;  // this frame, and what of it went into the picture
    uint32_t       frame;
    int            skipped;
    uint64_t       esc_since;
    uint64_t       nudge_ends;  // the key that a bump pressed goes up; 0: it is up
    bool           paused;
    table_result_t result;
} loop;

static void loop_start(pb_game_t game, int table, int rate) {
    memset(&loop, 0, sizeof(loop));
    loop.game  = game;
    loop.table = table;
    loop.rate  = rate;
    loop.next  = pbp_micros();
}

// A bump of the badge presses the game's own key for a nudge.
static void bump(void) {
    // In Epic, Space also launches the ball.
    const uint16_t key = loop.game == PB_EPIC ? K_Z : K_SPACE;
    const uint64_t now = pbp_micros();
    if (loop.nudge_ends != 0 && now >= loop.nudge_ends) {
        loop.nudge_ends = 0;
        send_key(key, false);
    }
    if (bumps == 0 || !pbp_bumped(bump_threshold[bumps]) || loop.nudge_ends != 0) {
        return;
    }
    // Not when the player puts the badge down in a pause, nor for a letter of a name
    if (loop.paused || (loop.game == PB_ILLUSIONS && (ill_no_game() || ill_typing()))) {
        return;
    }
    loop.nudge_ends = now + 80000;
    send_key(key, true);
}

// Begins a frame. False: the player leaves. The game takes Esc in its demo,
// before a ball is launched and in a pause, not during a ball. Held for a second
// it leaves at any time.
static bool loop_input(void) {
    const uint32_t pad = pbp_pad();
    pbp_event_t    ev;
    while (next_event(&ev, pad, pad_play, sizeof(pad_play) / sizeof(pad_play[0]))) {
        if (ev.type == PBP_QUIT) {
            loop.result = TABLE_LEAVE_APP;
            return false;
        } else if (ev.code == K_TAB) {
            if (ev.down) {
                view = (uint8_t)((view + 1) % VIEWS);
            }
        } else {
            if (ev.code == K_ESC) {
                loop.esc_since = !ev.down ? 0 : loop.esc_since != 0 ? loop.esc_since : pbp_micros();
            }
            if (ev.down) {
                loop.paused = ev.code == K_P && !loop.paused;
            }
            send_key(ev.code, ev.down);
        }
    }
    bump();
    loop.began  = pbp_micros();
    loop.viewed = 0;
    return loop.esc_since == 0 || loop.began - loop.esc_since < 1000000;
}

static void loop_picture(bool drop) {
    const uint64_t t = pbp_micros();
    if (drop) {
        loop.skipped++;
        stats.skipped++;
    } else {
        loop.skipped = 0;
        show();
    }
    loop.viewed += pbp_micros() - t;
}

// Moves the time of the next frame on. False: it is past already.
static bool loop_next(void) {
    const uint32_t rate = (uint32_t)loop.rate, frame = loop.frame;
    loop.next += (uint64_t)((frame + 1) * 1000000ull / rate - frame * 1000000ull / rate);
    loop.frame = (frame + 1) % rate;
    return pbp_micros() <= loop.next;
}

// Saves the scores, twice a second at most, and waits.
static void loop_wait(bool last, const uint8_t* (*highs)(void)) {
    if (loop.frame % 30 == 0 || last) {
        const uint8_t* const h = highs();
        if (h != NULL) {
            save_highs(loop.game, loop.table, h);
        }
    }
    const uint64_t t = pbp_micros();
    stats.frames++;
    stats.worst_us = (uint32_t)(t - loop.began) > stats.worst_us ? (uint32_t)(t - loop.began) : stats.worst_us;
    if (t > loop.next) {
        stats.late++;
        if (t - loop.next > 100000) {
            loop.next = t;  // after a write to the card: do not run after it
        }
    } else {
        pbp_wait_until(loop.next);
    }
}

static void background_ends(void) {
    while (pbp_background_busy()) {
        pbp_wait_until(pbp_micros() + 500);
    }
}

// Illusions has the loop inside, and calls these.

static bool ill_drawn(void) {
    // As with Epic, only lamps can come a picture early.
    loop_picture(pbp_background_busy());
    return true;
}

static bool ill_frame(void) {
    background_ends();  // from here on the balls move
    stats.machine_us += (uint32_t)(pbp_micros() - loop.began - loop.viewed);
    loop.rate = ill_rate();
    loop_next();
    loop_wait(false, ill_highs);
    return loop_input();
}

static uint8_t* load_for_illusions(const char* name, size_t* size) {
    return pb_archive_load(name, size);
}

static table_result_t play_illusions(int table) {
    uint8_t highs[PB_HIGHS_MOST];
    playing = PB_ILLUSIONS;
    pb_vga_reset(pb_machine_vram());
    const ill_start_t s = {
        .table     = table,
        .rate      = PBP_AUDIO_RATE,
        .load      = load_for_illusions,
        .allocate  = pbp_alloc,
        .pixels    = (uint8_t*)pb_machine_vram(),
        .drawn     = ill_drawn,
        .frame     = ill_frame,
        .lock      = pbp_audio_lock,
        .unlock    = pbp_audio_unlock,
        .log       = pbp_log,
        .balls     = balls,
        .angle     = angle,
        .scrolling = scrolling,
        .music_off = music_off,
        .high      = high,
        .highs     = load_highs(PB_ILLUSIONS, table, highs) ? highs : NULL,
    };
    pbp_log(games[PB_ILLUSIONS].tables[table - 1]);
    const uint8_t was = view;
    loop_start(PB_ILLUSIONS, table, 60);
    loop.began                = loop.next;
    const ill_result_t result = ill_play(&s);
    background_ends();
    if (view != was) {
        save_settings();
    }
    return result == ILL_FAILED ? TABLE_FAILED : loop.result;
}

static table_result_t play(pb_game_t game, int table, int players) {
    if (game == PB_ILLUSIONS) {
        return play_illusions(table);
    }
    char       name[24];
    pb_start_t s = {.game    = game,
                    .table   = table,
                    .load    = load_for_game,
                    .players = players,
                    .rate    = PBP_AUDIO_RATE,
                    .options = {balls, angle, scrolling, music_off, high, mono}};
    playing      = game;
    if (game == PB_FANTASIES) {
        snprintf(name, sizeof(name), "TABLE%d.PRG", table);
    } else if (game == PB_EPIC) {
        snprintf(name, sizeof(name), "EP%d.EXE", table);
    } else {
        snprintf(name, sizeof(name), "%s", game == PB_DREAMS1 ? "PD.EXE" : "PD2.EXE");
    }
    uint8_t* const program = pb_file_load((pb_files_t)game, name, &s.program_size);
    uint8_t*       module  = NULL;
    if (game == PB_FANTASIES) {
        snprintf(name, sizeof(name), "TABLE%d.MOD", table);
        module = pb_file_load((pb_files_t)game, name, &s.module_size);
    }
    uint8_t* effects = NULL;
    if (game == PB_EPIC) {
        snprintf(name, sizeof(name), "SONG%d.PSM", table);
        module = pb_file_load(PB_FILES_EPIC, name, &s.module_size);
        snprintf(name, sizeof(name), "SFX%d.PIN", table);
        effects = pb_file_load(PB_FILES_EPIC, name, &s.effects_size);
    }
    uint8_t highs[PB_HIGHS_MOST];
    s.program = program;
    s.module  = module;
    s.effects = effects;
    s.highs   = game != PB_EPIC && load_highs(game, table, highs) ? highs : NULL;

    table_result_t result = TABLE_FAILED;
    if (program != NULL && (module != NULL || game != PB_FANTASIES) && pb_machine_start(&s)) {
        pbp_log(games[game].tables[table - 1]);
        const uint8_t was = view;
        loop_start(game, table, pb_machine_rate());
        for (bool on = true; on;) {
            const bool stay = loop_input();
            on              = pb_machine_frame() && stay;
            const uint64_t t = pbp_micros();
            pb_counts_t    c;
            pb_machine_counts(&c);
            stats.instructions += c.instructions;
            stats.machine_us += (uint32_t)(t - loop.began);
            // A picture is left out when it is late already; the table itself
            // never skips.
            const bool late = !loop_next();
            loop_picture(game == PB_EPIC ? pbp_background_busy() : late && loop.skipped < 3);
            loop_wait(!on, pb_machine_highs);
        }
        result = loop.result;
        if (view != was) {
            save_settings();
        }
    }
    background_ends();
    uint32_t   scores[PB_EPIC_PLAYERS];
    const bool scored = result == TABLE_ENDED && pb_machine_scores(scores);
    pb_machine_end();  // the sound no longer reads the module
    free(program);
    free(module);
    free(effects);
    if (scored && !new_scores(table, scores)) {
        result = TABLE_LEAVE_APP;
    }
    return result;
}

static void look_for_files(void) {
    for (int g = 0; g < GAMES; g++) {
        const pb_files_t set = (pb_files_t)g;
        for (int i = 0; i < games[g].count; i++) {
            char program[24], module[24];
            if (g == PB_ILLUSIONS) {
                snprintf(program, sizeof(program), "SOURCE/T%03d.BPC", i + 1);
                there[g][i] = pb_archive_has("ILLUSION.386") && pb_archive_has(program);
                continue;
            }
            if (g == PB_FANTASIES) {
                snprintf(program, sizeof(program), "TABLE%d.PRG", i + 1);
                snprintf(module, sizeof(module), "TABLE%d.MOD", i + 1);
            } else if (g == PB_EPIC) {
                snprintf(program, sizeof(program), "EP%d.EXE", i + 1);
                snprintf(module, sizeof(module), "SFX%d.PIN", i + 1);
            } else {
                snprintf(program, sizeof(program), "%s", g == PB_DREAMS1 ? "PD.EXE" : "PD2.EXE");
                snprintf(module, sizeof(module), "LEVEL%d.MOD", i + 1);
            }
            there[g][i] = pb_file_exists(set, program) && pb_file_exists(set, module);
        }
    }
}

bool pb_app_has_data(void) {
    look_for_files();
    return has_table(find_game(0, 1));
}

const char* pb_app_run(void) {
    pb_music_init(PBP_AUDIO_RATE);
    pb_machine_host(&(pb_host_t){pbp_audio_lock, pbp_audio_unlock, pbp_log});
    if (!pb_machine_init(pbp_alloc)) {
        return "Not enough memory.";
    }
    load_settings();
    look_for_files();
    int game = find_game(0, 1);
    if (!pbp_audio_start(fill)) {
        pbp_log("no sound");
    }
    const char* note = NULL;
    for (;;) {
        int       players;
        const int table = main_menu(&game, &players, note);
        if (table == 0) {
            return NULL;
        }
        note = NULL;
        switch (play((pb_game_t)game, table, players)) {
            case TABLE_LEAVE_APP: return NULL;
            case TABLE_FAILED: note = "This table does not start. See the README."; break;
            default: break;
        }
    }
}
