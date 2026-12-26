// SPDX-FileCopyrightText: 2026 Pedro Catalão, Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pb_music.h"

#include <string.h>

static const uint16_t periods[16 * 36] = {
#include "pb_periods.inc"
};
static const uint8_t sine[32] = {0x00, 0x18, 0x31, 0x4a, 0x61, 0x78, 0x8d, 0xa1, 0xb4, 0xc5, 0xd4,
                                 0xe0, 0xeb, 0xf4, 0xfa, 0xfd, 0xff, 0xfd, 0xfa, 0xf4, 0xeb, 0xe0,
                                 0xd4, 0xc5, 0xb4, 0xa1, 0x8d, 0x78, 0x61, 0x4a, 0x31, 0x18};

#define CLOCK 0x361f0f  // the Amiga's: a period is so many of its beats

typedef enum { T_NONE, T_ARPEGGIO, T_PORTAMENTO, T_VIBRATO, T_VIBRATO_SLIDE, T_SLIDE, T_RETRIGGER } tick_t;

typedef struct {
    const int8_t* data;
    uint32_t      length, loop_start, loop_end;
    uint8_t       volume;
    uint16_t      table;  // where the periods of its finetune are
} sample_t;

typedef struct {
    const int8_t* data;
    uint32_t      position, fraction;  // in the sample, and 65536ths of a byte
    uint32_t      end, loop_start;
    bool          loops;
    uint16_t      volume;  // 256ths of a step of the 64
    uint16_t      note, table, offset;
    int32_t       period, portamento, target, slide;
    uint32_t      step, arpeggio1, arpeggio2;
    uint8_t       vibrato_at, vibrato_speed, vibrato_depth, retrigger, retrigger_left;
    bool          vibrated;
    tick_t        tick;
} channel_t;

static int            rate = 44100;
static const uint8_t* notes;
static uint8_t        order[128];
static int            length, restart, position, pattern, row, pending_row, speed, ticks_left, tick_frames, tick_rest;
static sample_t       samples[31];
static channel_t      ch[4];
static bool           loaded, playing, placed;
static uint32_t       ticks;
static int            master = 255, question = -1;

void pb_music_init(int output_rate) {
    rate = output_rate;
}

static uint32_t big(const uint8_t* p) {
    return ((uint32_t)p[0] << 8) | p[1];
}

bool pb_music_load(const uint8_t* mod, size_t size) {
    loaded = playing = placed = false;
    question                  = -1;
    memset(ch, 0, sizeof(ch));
    memset(samples, 0, sizeof(samples));
    // A module of 31 samples only: all of the game's are
    if (mod == NULL || size < 1084 || (memcmp(mod + 1080, "M.K.", 4) != 0 && memcmp(mod + 1080, "FLT4", 4) != 0)) {
        return false;
    }
    length  = mod[950];
    restart = mod[951] & 0x7F;
    if (length == 0 || length > 128) {
        return false;
    }
    if (restart >= length) {
        restart = 0;
    }
    memcpy(order, mod + 952, 128);
    int patterns = 0;
    for (int i = 0; i < 128; i++) {
        patterns = order[i] >= patterns ? order[i] + 1 : patterns;
    }
    notes     = mod + 1084;
    size_t at = 1084 + (size_t)patterns * 1024;
    if (at > size) {
        return false;
    }
    for (int s = 0; s < 31; s++) {
        const uint8_t* h     = mod + 20 + s * 30;
        const uint32_t bytes = big(h + 22) * 2;
        uint32_t       loop = big(h + 26) * 2, loop_bytes = big(h + 28) * 2;
        if (bytes < 3) {
            continue;
        }
        const uint32_t have = at < size ? (uint32_t)(size - at) : 0;
        sample_t*      o    = &samples[s];
        o->data             = (const int8_t*)mod + at;
        o->length           = bytes < have ? bytes : have;
        o->volume           = h[25] > 64 ? 64 : h[25];
        o->table            = (uint16_t)((h[24] & 0x0F) * 36);
        o->loop_start       = loop;
        o->loop_end         = loop + loop_bytes;
        if (loop_bytes <= 2 || loop >= o->length) {
            o->loop_start = o->loop_end = 0;
        } else if (o->loop_end > o->length) {
            o->loop_end = o->length;
        }
        if (o->length == 0) {
            o->data = NULL;
        }
        at += bytes;
    }
    position = row = pending_row = 0;
    pattern                      = order[0];
    speed                        = 6;
    ticks_left                   = 1;
    tick_frames = tick_rest = 0;
    ticks                   = 0;
    loaded                  = true;
    return true;
}

static uint32_t step_for(int period) {
    if (period <= 0) {
        return 0;
    }
    return (uint32_t)(((uint64_t)(CLOCK / (uint32_t)period) << 16) / (uint32_t)rate);
}

static int period_at(unsigned index) {
    return index < 16 * 36 ? periods[index] : 113;
}

void pb_music_start(void) {
    playing    = loaded;
    ticks_left = 1;
}

void pb_music_stop(void) {
    playing = false;
    for (int i = 0; i < 4; i++) {
        ch[i].volume = 0;
        ch[i].end    = 0;
        ch[i].loops  = false;
    }
}

void pb_music_volume(uint16_t level) {
    // To the card's mixer as a byte: 0x100 becomes 0xFF
    master = (uint8_t)(level - (level >> 8));
}

int pb_music_position(void) {
    return position;
}

uint32_t pb_music_ticks(void) {
    return ticks;
}

uint8_t pb_music_jump(uint16_t to) {
    // The row that is due is played first, then the music goes there.
    const uint8_t was = (uint8_t)position;
    position          = (int)to - 1;
    pending_row       = 1;
    placed            = true;
    ticks_left        = 1;
    question          = -1;
    return was;
}

static void trigger(channel_t* c, uint8_t sample, uint8_t note, uint8_t effect, uint8_t param) {
    if (effect != 3 && effect != 5) {
        if (sample != 0 && sample <= 31) {
            const sample_t* s = &samples[sample - 1];
            c->data           = s->data;
            c->volume         = (uint16_t)(s->volume << 8);
            c->table          = s->table;
            c->offset         = 0;
            c->loops          = s->loop_end != 0;
            c->loop_start     = s->loop_start;
            c->end            = c->loops ? s->loop_end : s->length;
        }
        if (note != 0) {
            c->note       = (uint16_t)(c->table + note - 1);
            c->period     = period_at(c->note);
            c->step       = step_for(c->period);
            c->position   = c->offset;
            c->vibrato_at = 0;
        }
    }
    if (c->vibrated) {
        c->step = step_for(c->period);
    }
    c->vibrated     = false;
    c->tick         = T_NONE;
    const int slide = ((param >> 4) ? (param >> 4) : -(param & 0x0F)) * 256;
    switch (effect) {
        case 0x0:
            if (param != 0) {
                c->arpeggio1 = step_for(period_at(c->note + (param >> 4)));
                c->arpeggio2 = step_for(period_at(c->note + (param & 0x0F)));
                c->tick      = T_ARPEGGIO;
            }
            break;
        case 0x1:
            c->target     = 0x71;
            c->portamento = -param;
            c->tick       = T_PORTAMENTO;
            break;
        case 0x2:
            c->target     = 0x358;
            c->portamento = param;
            c->tick       = T_PORTAMENTO;
            break;
        case 0x3:
            if (param != 0) {
                c->portamento = param;
            }
            if (note != 0) {
                c->note   = (uint16_t)(c->table + note - 1);
                c->target = period_at(c->note);
                if (sample != 0 && sample <= 31) {
                    c->volume = (uint16_t)(samples[sample - 1].volume << 8);
                }
            }
            if (c->period >= c->target) {
                c->portamento = -c->portamento;
            }
            c->tick = T_PORTAMENTO;
            break;
        case 0x4:
            c->vibrated = true;
            if (param & 0xF0) {
                c->vibrato_speed = (uint8_t)((param & 0xF0) >> 2);
            }
            if (param & 0x0F) {
                c->vibrato_depth = param & 0x0F;
            }
            c->tick = T_VIBRATO;
            break;
        case 0x6:
            c->tick  = T_VIBRATO_SLIDE;
            c->slide = slide;
            break;
        case 0x9:
            c->offset = (uint16_t)(param << 8);
            if (sample != 0) {
                c->position = c->offset;
            }
            break;
        case 0xA:
            c->tick  = T_SLIDE;
            c->slide = slide;
            break;
        case 0xB:
            if (pending_row == 0) {
                // The driver asks the table here. This one asks the game's
                // task, which answers before the next row (pb_music_answer).
                question    = param;
                position    = param - 1;
                pending_row = 1;
                placed      = true;
            }
            break;
        case 0xC: c->volume = (uint16_t)((param > 0x40 ? 0x40 : param) << 8); break;
        case 0xD: pending_row = param + 1; break;
        case 0xE:
            if ((param >> 4) == 9 && (param & 0x0F) != 0) {
                c->retrigger = c->retrigger_left = param & 0x0F;
                c->tick                          = T_RETRIGGER;
            }
            break;
        case 0xF:
            if (param != 0) {
                speed = ticks_left = param;
            }
            break;
        default: break;
    }
}

void pb_music_effect(uint8_t sample, uint8_t note, uint8_t volume, uint8_t channel) {
    if (loaded && channel >= 1 && channel <= 4) {
        trigger(&ch[channel - 1], sample, note, volume ? 0xC : 0, volume);
    }
}

static void go_to(int place, int to_row) {
    position = place < length ? place : restart;
    pattern  = order[position];
    row      = to_row & 63;
}

static void play_row(void) {
    const uint8_t* cell = notes + (size_t)pattern * 1024 + (size_t)row * 16;
    for (int n = 0; n < 4; n++, cell += 4) {
        const uint32_t period = big(cell) & 0x0FFF;
        uint8_t        note   = 0;
        if (period != 0) {
            while (note < 36 && periods[note] != period) {
                note++;
            }
            if (++note > 36) {
                // A period that is not in the table: the driver loses the
                // whole note, with its effect.
                trigger(&ch[n], 0, 0, 0, 0);
                continue;
            }
        }
        trigger(&ch[n], ((cell[0] & 0xF0) | (cell[2] >> 4)) & 0x1F, note, cell[2] & 0x0F, cell[3]);
    }
    if (pending_row == 0 && ++row < 64) {
        return;
    }
    go_to(position + 1, pending_row ? pending_row - 1 : 0);
    placed      = false;
    pending_row = 0;
}

int pb_music_question(void) {
    const int q = question;
    question    = -1;
    return q;
}

void pb_music_answer(uint8_t place) {
    go_to(place, 0);
}

static void vibrato(channel_t* c) {
    c->vibrato_at = (uint8_t)(c->vibrato_at + c->vibrato_speed);
    int by        = (sine[(c->vibrato_at >> 2) & 31] * c->vibrato_depth) >> 7;
    c->step       = step_for(c->period + ((c->vibrato_at & 0x80) ? -by : by));
}

static void slide_volume(channel_t* c) {
    const int v = c->volume + c->slide;
    c->volume   = (uint16_t)(v < 0 ? 0 : v > 0x4000 ? 0x4000 : v);
}

static void every_tick(channel_t* c) {
    switch (c->tick) {
        case T_ARPEGGIO: {
            const uint32_t now = c->step;
            c->step            = c->arpeggio2;
            c->arpeggio2       = c->arpeggio1;
            c->arpeggio1       = now;
            break;
        }
        case T_PORTAMENTO:
            if (c->target != 0) {
                int p = c->period + c->portamento;
                if (c->portamento >= 0 ? p >= c->target : p <= c->target) {
                    p = c->target;
                }
                c->period = p;
                c->step = c->arpeggio1 = c->arpeggio2 = step_for(p);
            }
            break;
        case T_VIBRATO_SLIDE: slide_volume(c); /* fall through */
        case T_VIBRATO: vibrato(c); break;
        case T_SLIDE: slide_volume(c); break;
        case T_RETRIGGER:
            if (--c->retrigger_left == 0) {
                c->retrigger_left = c->retrigger;
                c->position       = 0;
            }
            break;
        default: break;
    }
}

static void tick(void) {
    ticks++;
    if (--ticks_left > 0) {
        for (int i = 0; i < 4; i++) {
            every_tick(&ch[i]);
        }
        return;
    }
    ticks_left = speed;
    play_row();
}

// Channels 1 and 2 are left, 3 and 4 right, as the driver has them. All of a
// channel on one side is hard to listen to in headphones: a quarter goes to
// the other side.
static void mix(channel_t* c, bool left, int32_t* out, int frames) {
    if (c->data == NULL) {
        return;
    }
    const int32_t gain = (c->volume >> 8) * master;  // 0 to 64 * 255
    const int32_t near = gain * 3 / 4, far = gain / 4;
    const int32_t to_left = left ? near : far, to_right = left ? far : near;
    uint32_t      at = c->position, fraction = c->fraction;
    const uint32_t end = c->end, whole = c->step >> 16, part = c->step & 0xFFFF;
    for (int i = 0; i < frames; i++) {
        if (at >= end) {
            if (!c->loops) {
                // Played out. A note without a sample can start it again.
                c->position = at;
                c->fraction = fraction;
                return;
            }
            at = c->loop_start + (at - end) % (end - c->loop_start);
        }
        const uint32_t next = at + 1 < end ? at + 1 : c->loops ? c->loop_start : at;
        const int32_t  a = c->data[at], b = c->data[next];
        const int32_t  s = a * 256 + (((b - a) * (int32_t)fraction) >> 8);  // -32768 to 32512
        out[i * 2] += (s * to_left) >> 14;
        out[i * 2 + 1] += (s * to_right) >> 14;
        fraction += part;
        at += whole + (fraction >> 16);
        fraction &= 0xFFFF;
    }
    c->position = at;
    c->fraction = fraction;
}

void pb_music_render(int16_t* out, int frames) {
    static int32_t sum[2 * 128];
    while (frames > 0) {
        int n = frames < 128 ? frames : 128;
        if (playing) {
            if (tick_frames == 0) {
                tick();
                // 50 a second, without a rest that adds up
                tick_rest += rate;
                tick_frames = tick_rest / 50;
                tick_rest -= tick_frames * 50;
            }
            n = n < tick_frames ? n : tick_frames;
            tick_frames -= n;
        }
        memset(sum, 0, sizeof(sum[0]) * 2 * (size_t)n);
        if (playing) {
            for (int i = 0; i < 4; i++) {
                mix(&ch[i], i < 2, sum, n);
            }
        }
        for (int i = 0; i < n * 2; i++) {
            const int32_t v = sum[i] / 2;  // four full channels: two times too loud
            out[i]          = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
        }
        out += n * 2;
        frames -= n;
    }
}
