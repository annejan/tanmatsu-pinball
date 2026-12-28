// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "go.h"

namespace sound {

using namespace go;

// Takes the clicks out of a sound that is cut off, starts in the middle of a
// wave or changes its volume at once: it goes on from the last value and fades
// the difference out (trilogy/modplayer/smooth.go of pinball-fantasies-native).
struct Smooth {
    static constexpr int FADE = 220;  // frames, 5 ms
    static const int32_t* fading();

    int last, rest, at;

    bool Quiet() const { return last == 0 && at == 0; }
    int  Next(int v, bool jump) {
        if (jump) {
            rest = last - v;
            at   = 1;
        }
        if (at > 0) {
            v += (int)((int64_t)rest * fading()[at - 1] >> 16);
            if (++at > FADE) at = 0;
        }
        last = v;
        return v;
    }
};

}  // namespace sound
