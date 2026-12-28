// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The parts of the sound driver that are not made by go2cpp: loading a module
// and mixing.

#include "sound.h"

namespace sound {

const int32_t* Smooth::fading() {
    static int32_t table[FADE];
    if (table[0] == 0) {
        for (int i = 0; i < FADE; i++) {
            const double x = (double)(FADE - i) / FADE;
            table[i]       = (int32_t)(x * x * (3 - 2 * x) * (1 << 16));
        }
    }
    return table;
}

Module* decode(const uint8_t* d, size_t size) {
    constexpr size_t HEADER = 1084;
    if (size < HEADER || memcmp(d + 1080, "M.K.", 4) != 0 || d[950] == 0 || d[950] > 128) {
        return nullptr;
    }
    int patterns = 0;
    for (int i = 0; i < 128; i++) {
        patterns = std::max(patterns, d[952 + i] + 1);
    }
    size_t at = HEADER + (size_t)patterns * 1024;
    if (at > size) {
        return nullptr;
    }
    Module* const m = new Module{};
    m->length       = d[950];
    m->restart      = (d[951] & 0x7F) < m->length ? d[951] & 0x7F : 0;
    memcpy(m->orders.v, d + 952, 128);
    m->cells = make<Cell>(patterns * 256);
    for (int i = 0; i < m->cells.n; i++) {
        const uint8_t* const q      = d + HEADER + i * 4;
        const int            period = (q[0] & 15) << 8 | q[1];
        Cell                 c      = {0, (uint8_t)((q[0] & 0xF0) | q[2] >> 4), (uint8_t)(q[2] & 15), q[3]};
        for (int n = 0; n < notes; n++) {
            if (periods[n] == period) {
                c.note = (uint8_t)(n + 1);
                break;
            }
        }
        if ((period != 0 && c.note == 0) || c.sample > 31) {
            c = {};
        }
        m->cells[i] = c;
    }
    for (int i = 0; i < 31; i++) {
        const uint8_t* const h    = d + 20 + i * 30;
        const auto           word = [&](int w) { return (h[w] << 8 | h[w + 1]) * 2; };
        const int            n    = word(22);
        if ((size_t)n > size - at) {
            delete m;
            return nullptr;
        }
        Sample& s = m->samples[i];
        if (n >= 3) {
            s.pcm = make<int8_t>(n);
            memcpy(s.pcm.p, d + at, (size_t)n);
            s.volume = std::min<int>(h[25], 64);
            s.fine   = (h[24] & 15) * notes;
            if (word(28) > 2 && word(26) + word(28) <= n) {
                s.start = word(26);
                s.end   = s.start + word(28);
            }
        }
        at += (size_t)n;
    }
    return m;
}

Driver* create() {
    Driver* const d = new Driver{};
    d->volume       = 256;
    d->jumpRow      = -1;
    d->left         = tick;
    d->at.speed = d->back.speed = 6;
    d->tick                     = 1;
    for (int i = 0; i < 4; i++) {
        d->voices[i].loops = -1;
    }
    return d;
}

bool load(Driver* d, int slot, Module* m) {
    if (slot < 0 || slot >= 2 || m == nullptr) {
        delete m;
        return false;
    }
    unload(d, slot);
    d->modules[slot] = m;
    d->jingle        = false;
    d->at            = {slot, 0, m->orders[0] * 64, 6};
    return true;
}

void unload(Driver* d, int slot) {
    if (slot >= 0 && slot < 2) {
        delete d->modules[slot];
        d->modules[slot] = nullptr;
    }
}

void render(Driver* d, int16_t* out, int frames) {
    const bool on = d->started && !d->paused;
    if (!on && d->quiet()) {
        memset(out, 0, (size_t)frames * 4);
        return;
    }
    int volume = d->musicVolume();
    for (int i = 0; i < frames; i++) {
        if (on) {
            if (d->left == 0) {
                d->left = tick;
                d->nextTick();
                volume = d->musicVolume();
            }
            d->left--;
        }
        int left = 0, right = 0;
        for (int k = 0; k < 4; k++) {
            const auto [l, r] = d->tone(k, volume, on);
            left += l;
            right += r;
        }
        out[i * 2]     = clip(left);
        out[i * 2 + 1] = clip(right);
    }
}

}  // namespace sound
