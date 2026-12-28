// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/sound of pinball-illusions-native 66ea378. Do not change it here.

#include "sound.h"

namespace sound {

// Start starts the player (function 1).
void Driver::Start() {
    Driver* const d = this;
    if (d->started) {
        return;
    }
    const bool v_1 = true;
    const bool v_2 = false;
    const bool v_3 = false;
    const bool v_4 = false;
    d->started = v_1;
    d->paused = v_2;
    d->halted = v_3;
    d->ended = v_4;
    const int v_5 = 0;
    const int v_6 = int(-1);
    const uint8_t v_7 = 0;
    d->brk = v_5;
    d->jumpRow = v_6;
    d->delayRows = v_7;
}

// Stop ends all sound (function 3).
void Driver::Stop() {
    Driver* const d = this;
    d->started = false;
    d->silence();
}

// Pause holds the sound, or goes on with it (function 2).
void Driver::Pause() {
    Driver* const d = this;
    if (d->started) {
        d->paused = !d->paused;
    }
}

// SetVolume sets the music's volume, 0 to 256 (function 0Ch).
void Driver::SetVolume(int v) {
    Driver* const d = this;
    d->volume = go::max<int>(0, go::min<int>(v, 256));
}

// Busy tells whether an effect plays on voice n, from 1 (function 12h).
bool Driver::Busy(int n) {
    Driver* const d = this;
    return ((n >= 1) && (n <= int(4))) && d->voices[n - 1].effect;
}

// Halted tells whether the music has come to a stop by itself, with a speed
// of 0.
bool Driver::Halted() {
    Driver* const d = this;
    return d->started && d->halted;
}

// Ended tells, once, that a jingle has reached its end (the callback of
// function 11h).
bool Driver::Ended() {
    Driver* const d = this;
    bool e = d->ended;
    d->ended = false;
    return e;
}

Module* Driver::module(int slot) {
    Driver* const d = this;
    if ((slot < 0) || (slot >= int(2))) {
        return {};
    }
    return d->modules[slot];
}

// Play goes to a position of a module (function 8). While a jingle plays it
// only changes where the jingle returns.
void Driver::Play(int slot, int order) {
    Driver* const d = this;
    Module* m = d->module(slot);
    if (m == nullptr) {
        return;
    }
    order &= 0x7F;
    d->halted = false;
    if (d->started && d->jingle) {
        d->back = sound::Position{slot, order, int(m->orders[order]) * 64, uint8_t(d->at.speed)};
        return;
    }
    d->jingle = false;
    d->play(m, slot, order);
}

// Jingle plays a position of a module and returns to the music when the
// module jumps onto itself (function 0Ah).
void Driver::Jingle(int slot, int order) {
    Driver* const d = this;
    Module* m = d->module(slot);
    if (m == nullptr) {
        return;
    }
    d->halted = false;
    if (!d->jingle) {
        d->back = d->at;
    }
    d->jingle = true;
    d->play(m, slot, order & 0x7F);
}

void Driver::play(Module* m, int slot, int order) {
    Driver* const d = this;
    d->at = sound::Position{slot, order, int(m->orders[order]) * 64, uint8_t(6)};
    const int v_1 = 0;
    const uint8_t v_2 = 1;
    d->brk = v_1;
    d->tick = v_2;
}

void Driver::silence() {
    Driver* const d = this;
    {
        const auto& s_1 = d->voices;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            Voice* v = &d->voices[i];
            if (!d->started) {
                v->effect = false;
            }
            if (!v->effect) {
                const Source v_3 = Source{};
                const int v_4 = 0;
                const int v_5 = 0;
                const int v_6 = 0;
                v->source_ = v_3;
                v->volume = v_4;
                v->offset = v_5;
                v->fine = v_6;
            }
        }
    }
    d->brk = 0;
}

// take gives voice n, from 1, to an effect.
Voice* Driver::take(int n) {
    Driver* const d = this;
    if ((n < 1) || (n > int(4))) {
        return {};
    }
    Voice* v = &d->voices[n - 1];
    if (!v->effect) {
        d->saved = v->source_;
    }
    v->effect = false;
    return v;
}

// Sample plays a module's sample as an effect; volume 0 is the sample's own
// (function 7).
void Driver::Sample(int n, int slot, int sample, int note, int volume) {
    Driver* const d = this;
    Module* m = d->module(slot);
    if (((((m == nullptr) || (sample < 1)) || (sample > int(31))) || (note < 1)) || (note > notes)) {
        return;
    }
    Voice* v = d->take(n);
    if (v == nullptr) {
        return;
    }
    Cell c = Cell{uint8_t(uint8_t(note)), uint8_t(uint8_t(sample)), {}, {}};
    if (volume != 0) {
        const uint8_t v_1 = 0xC;
        const uint8_t v_2 = uint8_t(volume);
        c.effect = v_1;
        c.param = v_2;
    }
    d->cell(v, m, c);
    v->effect = true;
}

// Raw plays 8-bit signed samples as an effect (function 9).
void Driver::Raw(int n, Slice<uint8_t> pcm, int note, int volume) {
    Driver* const d = this;
    if ((note < 1) || (note > notes)) {
        return;
    }
    Voice* v = d->take(n);
    if (v == nullptr) {
        return;
    }
    v->source_ = Source{go::make<int8_t>(go::len(pcm)), {}, {}, {}, uint64_t(sound::step(int(periods[note - 1])))};
    {
        const auto& s_1 = pcm;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            uint8_t b = s_1[i];
            v->source_.pcm[i] = int8_t(b);
        }
    }
    const int v_3 = 0;
    const int v_4 = 0;
    const Handler v_5 = idle;
    const bool v_6 = false;
    v->fine = v_3;
    v->offset = v_4;
    v->do_ = v_5;
    v->vibrato.on = v_6;
    v->volume = go::min<int>(volume, 64) << 8;
    v->effect = true;
}

uint64_t step(int period) {
    if (period <= 0) {
        return 0;
    }
    return uint64_t(uint64_t(15233798027345920LL) / uint64_t(period)) / Rate;
}

int periodAt(int i) {
    return int(periods[go::max<int>(0, go::min<int>(i, int(575)))]);
}

// cell starts a note and its effect on a voice.
void Driver::cell(Voice* v, Module* m, Cell c) {
    Driver* const d = this;
    if (((!v->effect) && (c.effect != 3)) && (c.effect != 5)) {
        if (c.sample > 0) {
            sound::Sample* s = &m->samples[uint8_t(c.sample - 1)];
            const Slice<int8_t> v_1 = s->pcm;
            const int v_2 = s->start;
            const int v_3 = s->end;
            v->source_.pcm = v_1;
            v->source_.start = v_2;
            v->source_.end = v_3;
            const int v_4 = s->volume << 8;
            const int v_5 = s->fine;
            const int v_6 = 0;
            v->volume = v_4;
            v->fine = v_5;
            v->offset = v_6;
        }
        if (c.note > 0) {
            v->note = (int(c.note) - 1) + v->fine;
            v->period = periodAt(v->note);
            v->source_.step = sound::step(v->period);
            v->source_.pos = uint64_t(v->offset) << 32;
            v->vibrato.phase = 0;
        }
    }
    if ((!v->effect) && v->vibrato.on) {
        v->vibrato.on = false;
        v->source_.step = sound::step(v->period);
    }
    v->do_ = idle;
    int p = int(c.param);
    if (v->effect) {
        const uint8_t on_7 = c.effect;
        if (on_7 == 0xB || on_7 == 0xD || on_7 == 0xF) {
        } else if (on_7 == 0xE) {
            if (((p >> 4) != 6) && ((p >> 4) != 0xE)) {
                return;
            }
        } else {
            return;
        }
    }
    const uint8_t on_8 = c.effect;
    if (on_8 == 0) {
        if (p != 0) {
            v->arp = Array<uint64_t, 2>{{uint64_t(sound::step(periodAt(v->note + (p >> 4)))), uint64_t(sound::step(periodAt(v->note + (p & 15))))}};
            v->do_ = arpeggio;
        }
    } else if (on_8 == 1) {
        const int v_9 = 113;
        const int v_10 = int(-p);
        const Handler v_11 = sound::slide;
        v->target = v_9;
        v->speed = v_10;
        v->do_ = v_11;
    } else if (on_8 == 2) {
        const int v_12 = 856;
        const int v_13 = p;
        const Handler v_14 = sound::slide;
        v->target = v_12;
        v->speed = v_13;
        v->do_ = v_14;
    } else if (on_8 == 3) {
        if (p != 0) {
            v->speed = p;
        }
        if (c.note > 0) {
            v->note = (int(c.note) - 1) + v->fine;
            v->target = periodAt(v->note);
            if (c.sample > 0) {
                v->volume = m->samples[uint8_t(c.sample - 1)].volume << 8;
            }
        }
        if (v->speed < 0) {
            v->speed = int(-v->speed);
        }
        if (v->period >= v->target) {
            v->speed = int(-v->speed);
        }
        v->do_ = sound::slide;
    } else if (on_8 == 4) {
        if ((p >> 4) != 0) {
            v->vibrato.speed = (p >> 4) << 2;
        }
        if ((p & 15) != 0) {
            v->vibrato.depth = p & 15;
        }
        const bool v_15 = true;
        const Handler v_16 = sound::vibrato;
        v->vibrato.on = v_15;
        v->do_ = v_16;
    } else if (on_8 == 6 || on_8 == 0xA) {
        v->do_ = volumeSlide;
        if (c.effect == 6) {
            v->do_ = vibratoVolume;
        }
        if ((p >> 4) != 0) {
            v->change = (p >> 4) << 8;
        } else {
            v->change = int(-p) << 8;
        }
    } else if (on_8 == 9) {
        v->offset = p << 8;
        if (c.sample > 0) {
            int end = go::len(v->source_.pcm);
            if (v->source_.end > 0) {
                end = v->source_.end;
            }
            v->source_.pos = uint64_t(go::min<int>(v->offset, end)) << 32;
        }
    } else if (on_8 == 0xB) {
        d->jump(p);
    } else if (on_8 == 0xC) {
        v->volume = go::min<int>(p, 64) << 8;
    } else if (on_8 == 0xD) {
        d->brk = p + 1;
    } else if (on_8 == 0xE) {
        d->extended(v, p >> 4, p & 15);
    } else if (on_8 == 0xF) {
        if (p == 0) {
            d->halted = true;
            p = 1;
        }
        const uint8_t v_17 = uint8_t(p);
        const uint8_t v_18 = uint8_t(p);
        d->at.speed = v_17;
        d->tick = v_18;
    }
}

void Driver::jump(int order) {
    Driver* const d = this;
    if (d->brk != 0) {
    } else if (d->jingle && (order == d->at.order)) {
        const bool v_1 = true;
        const bool v_2 = true;
        d->ending = v_1;
        d->ended = v_2;
    } else {
        d->at.order = order - 1;
        d->brk = 1;
    }
}

void Driver::extended(Voice* v, int effect, int p) {
    Driver* const d = this;
    const int on_1 = effect;
    if (on_1 == 1) {
        const int v_2 = 113;
        const int v_3 = int(-p);
        v->target = v_2;
        v->speed = v_3;
        v->slide();
    } else if (on_1 == 2) {
        const int v_4 = 856;
        const int v_5 = p;
        v->target = v_4;
        v->speed = v_5;
        v->slide();
    } else if (on_1 == 6) {
        if (p == 0) {
            v->loop = d->at.row;
            return;
        }
        if (v->loops < 0) {
            v->loops = p;
        }
        {
            v->loops--;
            if (v->loops >= 0) {
                d->jumpRow = v->loop;
            }
        }
    } else if (on_1 == 9) {
        const uint8_t v_6 = uint8_t(p);
        const uint8_t v_7 = uint8_t(p);
        const Handler v_8 = retrigger;
        v->every = v_6;
        v->count = v_7;
        v->do_ = v_8;
    } else if (on_1 == 0xA) {
        v->change = p << 8;
        v->slideVolume();
    } else if (on_1 == 0xB) {
        v->change = int(-p) << 8;
        v->slideVolume();
    } else if (on_1 == 0xC) {
        const uint8_t v_9 = uint8_t(p);
        const Handler v_10 = cut;
        v->count = v_9;
        v->do_ = v_10;
    } else if (on_1 == 0xD) {
        const uint8_t v_11 = uint8_t(p);
        const Handler v_12 = delay;
        v->count = v_11;
        v->do_ = v_12;
    } else if (on_1 == 0xE) {
        d->delayRows = uint8_t(p);
    }
}

void Voice::slide() {
    Voice* const v = this;
    if (v->target == 0) {
        return;
    }
    int p = (v->period + v->speed) & 0xFFFF;
    if (v->speed < 0) {
        p = go::max<int>(p, v->target);
    } else {
        p = go::min<int>(p, v->target);
    }
    const int v_1 = p;
    const uint64_t v_2 = sound::step(p);
    v->period = v_1;
    v->source_.step = v_2;
    v->arp = Array<uint64_t, 2>{{uint64_t(v->source_.step), uint64_t(v->source_.step)}};
}

void Voice::slideVolume() {
    Voice* const v = this;
    v->volume = go::max<int>(0, go::min<int>(v->volume + v->change, maxVolume));
}

Array<int, 32> sine = Array<int, 32>{{0, 24, 49, 74, 97, 120, 141, 161, 180, 197, 212, 224, 235, 244, 250, 253, 255, 253, 250, 244, 235, 224, 212, 197, 180, 161, 141, 120, 97, 74, 49, 24}};

void Voice::wave() {
    Voice* const v = this;
    OfPhaseSpeedDepthOn* b = &v->vibrato;
    b->phase += uint8_t(b->speed);
    int p = (sine[uint8_t(uint8_t(b->phase >> 2) & 31)] * b->depth) >> 7;
    if (uint8_t(b->phase & 0x80) != 0) {
        p = int(-p);
    }
    v->source_.step = sound::step(v->period + p);
}

// between is a voice's tick between rows.
void Voice::between() {
    Voice* const v = this;
    const Handler on_1 = v->do_;
    if (on_1 == arpeggio) {
        const uint64_t v_2 = v->arp[1];
        const uint64_t v_3 = v->source_.step;
        const uint64_t v_4 = v->arp[0];
        v->source_.step = v_2;
        v->arp[0] = v_3;
        v->arp[1] = v_4;
    } else if (on_1 == sound::slide) {
        v->slide();
    } else if (on_1 == sound::vibrato) {
        v->wave();
    } else if (on_1 == vibratoVolume) {
        v->wave();
        v->slideVolume();
    } else if (on_1 == volumeSlide) {
        v->slideVolume();
    } else if (on_1 == retrigger) {
        {
            v->count--;
            if (v->count == 0) {
                const uint8_t v_5 = v->every;
                const uint64_t v_6 = 0;
                v->count = v_5;
                v->source_.pos = v_6;
            }
        }
    } else if (on_1 == cut) {
        {
            v->count--;
            if (v->count == 0) {
                const uint64_t v_7 = 0;
                const Handler v_8 = idle;
                v->source_.step = v_7;
                v->do_ = v_8;
            }
        }
    } else if (on_1 == delay) {
        {
            v->count--;
            if (v->count == 0) {
                v->do_ = idle;
            }
        }
    }
}

void Driver::nextTick() {
    Driver* const d = this;
    if (d->halted) {
        return;
    }
    {
        d->tick--;
        if (d->tick != 0) {
            {
                const auto& s_1 = d->voices;
                for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
                    int i = n_2i;
                    (void)i;
                    d->voices[i].between();
                }
            }
            return;
        }
    }
    d->tick = d->at.speed;
    if (d->ending) {
        const bool v_3 = false;
        const bool v_4 = false;
        d->ending = v_3;
        d->jingle = v_4;
        d->at = d->back;
        d->silence();
    }
    d->nextRow();
}

void Driver::nextRow() {
    Driver* const d = this;
    if (d->delayRows != 0) {
        d->delayRows--;
        return;
    }
    Module* m = d->modules[d->at.slot];
    if (m == nullptr) {
        return;
    }
    Slice<Cell> row = m->cells.from(d->at.row * 4);
    {
        const auto& s_1 = d->voices;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            d->cell(&d->voices[i], m, row[i]);
        }
    }
    if (d->jumpRow >= 0) {
        const int v_3 = d->jumpRow;
        const int v_4 = int(-1);
        d->at.row = v_3;
        d->jumpRow = v_4;
        return;
    }
    d->at.row++;
    if ((d->brk == 0) && ((d->at.row % 64) != 0)) {
        return;
    }
    d->at.order++;
    if (d->at.order >= m->length) {
        d->at.order = m->restart;
    }
    d->at.row = (int(m->orders[d->at.order]) * 64) + go::min<int>(go::max<int>(d->brk - 1, 0), 63);
    d->brk = 0;
}

// musicVolume is the music's volume as it is mixed.
int Driver::musicVolume() {
    Driver* const d = this;
    if ((d->Silent != nullptr) && d->Silent(d->jingle)) {
        return 0;
    }
    return d->volume;
}

int16_t clip(int v) {
    return int16_t(go::max<int>(int(-32768), go::min<int>(v, 32767)));
}

// next is the voice's next sample, at its volume, and whether it has one.
std::tuple<int, bool> Driver::next(Voice* v) {
    Driver* const d = this;
    int end = go::len(v->source_.pcm);
    if (v->source_.end > 0) {
        end = v->source_.end;
    }
    int at = int(v->source_.pos >> 32);
    if (at >= end) {
        if (v->effect) {
            const Source v_1 = d->saved;
            const int v_2 = 0;
            const bool v_3 = false;
            v->source_ = v_1;
            v->volume = v_2;
            v->effect = v_3;
            return {int(0), bool(false)};
        } else if (v->source_.end == 0) {
            return {int(0), bool(false)};
        }
        at = v->source_.start + ((at - v->source_.start) % (v->source_.end - v->source_.start));
        v->source_.pos = (uint64_t(at) << 32) | (v->source_.pos & 0xFFFFFFFFu);
    }
    if (v->do_ == delay) {
        return {int(0), bool(false)};
    }
    int a = int(v->source_.pcm[at]);
    int b = a;
    if ((at + 1) < end) {
        b = int(v->source_.pcm[at + 1]);
    } else if (v->source_.end > 0) {
        b = int(v->source_.pcm[v->source_.start]);
    }
    int s = (((a << 16) + ((b - a) * int((v->source_.pos >> 16) & 0xFFFF))) * (v->volume >> 8)) >> 16;
    v->source_.pos += v->source_.step;
    return {int(s), bool(true)};
}

// InJingle tells whether a jingle plays.
bool Driver::InJingle() {
    Driver* const d = this;
    return d->jingle;
}

// Volume is the music's, 0 to 256.
int Driver::Volume() {
    Driver* const d = this;
    return d->volume;
}

}  // namespace sound
