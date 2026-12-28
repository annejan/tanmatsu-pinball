// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/sound of pinball-illusions-native 66ea378. Do not change it here.

#include "sound.h"

namespace sound {

// tone is a voice's next frame, left and right.
std::tuple<int, int> Driver::tone(int k, int volume, bool on) {
    Driver* const d = this;
    int left{};
    int right{};
    Voice* v = &d->voices[k];
    Heard was = d->heard[k];
    Heard now = Heard{{}, uint64_t(v->source_.pos), (v->volume >> 8) * volume, v->effect, {}};
    if (v->effect) {
        now.volume = (v->volume >> 8) << 8;
    }
    if (go::len(v->source_.pcm) > 0) {
        now.pcm = &v->source_.pcm[0];
    }
    int s = 0;
    if (on) {
        const auto r_1 = d->next(v);
        s = std::get<0>(r_1);
        now.sounds = std::get<1>(r_1);
    }
    bool jump = now != was;
    now.pos = v->source_.pos;
    d->heard[k] = now;
    if (now.effect) {
        const int v_2 = s;
        const int v_3 = s;
        left = v_2;
        right = v_3;
    } else if ((k == 0) || (k == 3)) {
        left = (s * volume) >> 8;
    } else {
        right = (s * volume) >> 8;
    }
    return {int(d->smooth[k][0].Next(left, jump)), int(d->smooth[k][1].Next(right, jump))};
}

// quiet tells whether the voices have faded out.
bool Driver::quiet() {
    Driver* const d = this;
    {
        const auto& s_1 = d->smooth;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int k = n_2i;
            (void)k;
            if ((!d->smooth[k][0].Quiet()) || (!d->smooth[k][1].Quiet())) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace sound
