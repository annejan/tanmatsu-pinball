// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pb_epic_sound.h"

#include <string.h>

#include "xmp.h"

#define VOICES 6
// The front end gives each effect 100 of 127. A sample of 8 bits at that
// level is as loud as a loud voice of the music.
#define EFFECT_LEVEL 80

typedef struct {
    const int8_t* data;
    uint32_t      length;
} effect_t;

typedef struct {
    const int8_t* data;  // NULL: free
    uint32_t      length, at, fraction, step;
    int           left, right;
    uint32_t      age;
} voice_t;

static struct {
    xmp_context player;
    bool        loaded, playing;
    int         rate;
    effect_t    effects[PB_EPIC_EFFECTS];
    voice_t     voices[VOICES];
    uint32_t    count;
} e;

static uint32_t le16(const uint8_t* p) {
    return p[0] | ((uint32_t)p[1] << 8);
}

void pb_epic_sound_unload(void) {
    if (e.player != NULL) {
        if (e.playing) {
            xmp_end_player(e.player);
        }
        if (e.loaded) {
            xmp_release_module(e.player);
        }
        xmp_free_context(e.player);
    }
    memset(&e, 0, sizeof(e));
}

void pb_epic_sound_load(const uint8_t* song, size_t song_size, const uint8_t* effects, size_t effects_size, int rate) {
    pb_epic_sound_unload();
    e.rate = rate;
    if (song != NULL && (e.player = xmp_create_context()) != NULL) {
        e.loaded = xmp_load_module_from_memory(e.player, song, (long)song_size) == 0;
    }
    if (effects == NULL || effects_size < PB_EPIC_EFFECTS * 4) {
        return;
    }
    for (int i = 0; i < PB_EPIC_EFFECTS; i++) {
        const uint32_t size = le16(effects + i * 4), place = le16(effects + i * 4 + 2);
        if (place == 0) {
            break;
        }
        // In parts of 16 bytes, one more than it says; the size has 40 too many.
        const uint32_t at = (place + 1) * 16;
        if (size > 40 && at < effects_size) {
            const uint32_t left = (uint32_t)effects_size - at, length = size - 40;
            e.effects[i]        = (effect_t){(const int8_t*)effects + at, length < left ? length : left};
        }
    }
}

void pb_epic_sound_music(bool on) {
    if (!e.loaded) {
        return;
    }
    if (e.playing) {
        xmp_end_player(e.player);
        e.playing = false;
    }
    if (on) {
        e.playing = xmp_start_player(e.player, e.rate, 0) == 0;
    }
}

uint8_t pb_epic_sound_effect(int number, uint32_t hertz) {
    if (number < 0 || number >= PB_EPIC_EFFECTS || e.effects[number].data == NULL || hertz == 0) {
        return PB_EPIC_NO_VOICE;
    }
    // A free voice, or the one that began first
    int v = 0;
    for (int i = 0; i < VOICES; i++) {
        if (e.voices[i].data == NULL) {
            v = i;
            break;
        }
        if (e.voices[i].age < e.voices[v].age) {
            v = i;
        }
    }
    e.voices[v] = (voice_t){.data   = e.effects[number].data,
                            .length = e.effects[number].length,
                            .step   = (uint32_t)(((uint64_t)hertz << 16) / (uint32_t)e.rate),
                            .left   = EFFECT_LEVEL,
                            .right  = EFFECT_LEVEL,
                            .age    = ++e.count};
    return (uint8_t)v;
}

void pb_epic_sound_end(uint8_t voice) {
    if (voice < VOICES) {
        e.voices[voice].data = NULL;
    }
}

void pb_epic_sound_place(uint8_t voice, int place) {
    if (voice < VOICES) {
        place                 = place < -128 ? -128 : place > 127 ? 127 : place;
        e.voices[voice].left  = EFFECT_LEVEL * (128 - (place > 0 ? place : 0)) / 128;
        e.voices[voice].right = EFFECT_LEVEL * (128 + (place < 0 ? place : 0)) / 128;
    }
}

static int16_t limit(int v) {
    return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
}

void pb_epic_sound_render(int16_t* out, int frames) {
    if (!e.playing || xmp_play_buffer(e.player, out, frames * 4, 0) != 0) {
        memset(out, 0, (size_t)frames * 4);
    }
    for (int i = 0; i < VOICES; i++) {
        voice_t* const v = &e.voices[i];
        for (int n = 0; n < frames && v->data != NULL; n++) {
            const int a = v->data[v->at], b = v->at + 1 < v->length ? v->data[v->at + 1] : 0;
            const int s    = a * 256 + (((b - a) * (int)(v->fraction >> 8)));
            out[n * 2]     = limit(out[n * 2] + s * v->left / 256);
            out[n * 2 + 1] = limit(out[n * 2 + 1] + s * v->right / 256);
            v->fraction += v->step;
            v->at += v->fraction >> 16;
            v->fraction &= 0xFFFF;
            if (v->at >= v->length) {
                v->data = NULL;
            }
        }
    }
}
