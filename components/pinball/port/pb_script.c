// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "pb_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t ms;
    char     what[8];
    uint32_t value;
} line_t;

static line_t*  lines;
static size_t   count, next;
static bool     shot, bump, ended, releasing;
static uint32_t pad, release_at;
static uint16_t release_key;

bool pb_script_load(const char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char   text[120];
    size_t room = 0;
    while (fgets(text, sizeof(text), f) != NULL) {
        line_t   l  = {0};
        unsigned ms = 0, value = 0;
        if (text[0] == '#' || sscanf(text, "%u %7s %x", &ms, l.what, &value) < 2) {
            continue;
        }
        l.ms    = ms;
        l.value = value;
        if (count == room) {
            line_t* more = realloc(lines, (room ? room * 2 : 64) * sizeof(*lines));
            if (more == NULL) {
                break;
            }
            room  = room ? room * 2 : 64;
            lines = more;
        }
        lines[count++] = l;
    }
    fclose(f);
    return count > 0;
}

bool pb_script_poll(uint32_t now_ms, pbp_event_t* ev) {
    if (releasing && (int32_t)(now_ms - release_at) >= 0) {
        *ev       = (pbp_event_t){PBP_KEY, release_key, false};
        releasing = false;
        return true;
    }
    while (!releasing && next < count && lines[next].ms <= now_ms) {
        const line_t* l = &lines[next++];
        if (strcmp(l->what, "key") == 0) {
            *ev         = (pbp_event_t){PBP_KEY, (uint16_t)l->value, true};
            release_key = (uint16_t)l->value;
            release_at  = now_ms + 80;
            releasing   = true;
            return true;
        } else if (strcmp(l->what, "down") == 0 || strcmp(l->what, "up") == 0) {
            *ev = (pbp_event_t){PBP_KEY, (uint16_t)l->value, l->what[0] == 'd'};
            return true;
        } else if (strcmp(l->what, "quit") == 0) {
            *ev = (pbp_event_t){PBP_QUIT, 0, true};
            return true;
        } else if (strcmp(l->what, "pad") == 0) {
            pad = l->value;
        } else if (strcmp(l->what, "shot") == 0) {
            shot = true;
        } else if (strcmp(l->what, "bump") == 0) {
            bump = true;
        } else if (strcmp(l->what, "end") == 0) {
            ended = true;
        }
    }
    return false;
}

bool pb_script_take_shot(void) {
    const bool s = shot;
    shot         = false;
    return s;
}

bool pb_script_take_bump(void) {
    const bool b = bump;
    bump         = false;
    return b;
}

bool pb_script_ended(void) {
    return ended;
}

uint32_t pb_script_pad(void) {
    return pad;
}
