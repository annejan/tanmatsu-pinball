// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// controls moves the table by nudges and the flippers by their keys, and
// counts towards a tilt (144ADh).
void Game::controls() {
    Game* const g = this;
    constexpr int away = 600;
    constexpr int home = 200;
    constexpr int far_ = 1000;
    constexpr int maxPut = 200;
    uint32_t v = g->vars();
    uint8_t fresh = uint8_t(g->d8(v + nudgeNew) | 7);
    uint8_t held = g->d8(v + nudgeHeld);
    const auto hold = [&](uint8_t bit) {
        if (uint8_t(held & bit) != 0) {
            fresh &= ~bit;
        }
        held |= bit;
    };
    const auto set = [&](uint32_t speed, uint32_t place, int16_t s, int16_t at) {
        g->p16(v + speed, uint16_t(s));
        g->p16(v + place, uint16_t(at));
    };
    int16_t at = g->s16(v + nudgeY);
    if (g->d8(v + keyNudgeUp) != 0) {
        hold(1);
        {
            at += away;
            if (at >= far_) {
                set(pushY, nudgeY, 0, far_);
                g->p8(v + keyNudgeUp, 0);
            } else {
                set(pushY, nudgeY, away, at);
            }
        }
    } else {
        held &= ~1;
        {
            at -= home;
            if (at < 0) {
                set(pushY, nudgeY, 0, 0);
            } else {
                set(pushY, nudgeY, int16_t(-home), at);
            }
        }
    }
    g->p16(v + shiftY, uint16_t(int16_t(g->s16(v + nudgeY) >> 8)));
    at = g->s16(v + nudgeX);
    bool still = false;
    if (g->d8(v + keyNudgeRight) != 0) {
        hold(2);
        {
            at -= away;
            if (at <= int16_t(-far_)) {
                set(pushX, nudgeX, 0, int16_t(-far_));
                g->p8(v + keyNudgeRight, 0);
            } else {
                set(pushX, nudgeX, int16_t(-away), at);
            }
        }
    } else if (g->d8(v + keyNudgeLeft) != 0) {
        hold(4);
        {
            at += away;
            if (at >= far_) {
                set(pushX, nudgeX, 0, far_);
                g->p8(v + keyNudgeLeft, 0);
            } else {
                set(pushX, nudgeX, away, at);
            }
        }
    } else {
        held &= ~6;
        still = at == 0;
        if ((at >= home) || ((at < 0) && (int16_t(at + home) >= 0))) {
            int16_t step = int16_t(200);
            if (at > 0) {
                step = int16_t(-home);
            }
            set(pushX, nudgeX, 0, int16_t(at + step));
        } else if (at > 0) {
            set(pushX, nudgeX, int16_t(-home), int16_t(at - home));
        } else if (at < 0) {
            set(pushX, nudgeX, home, int16_t(at + home));
        }
    }
    if (!still) {
        g->p16(v + shiftX, uint16_t(int16_t(g->s16(v + nudgeX) >> 8)));
    }
    g->p8(v + nudgeNew, fresh);
    g->p8(v + nudgeHeld, held);
    g->p8(v + leftOn, uint8_t(g->d8(v + keyLeft1) | g->d8(v + keyLeft2)));
    g->p8(v + rightOn, uint8_t(g->d8(v + keyRight1) | g->d8(v + keyRight2)));
    constexpr int unused = 3;
    {
        uint32_t f = g->d32(v + flippers);
        for (; g->d8(f) != 0; f += flipperStates) {
            if (g->d8(f) != unused) {
                g->moveFlipper(f);
            }
        }
    }
    if (g->d8(v + frozen) != 0) {
        return;
    }
    uint16_t count = g->d16(v + tiltCount);
    if (uint8_t(fresh & held) != 0) {
        {
            count += g->d16(v + tiltPerPush);
            if (count >= maxPut) {
                g->p8(v + tilted, 0xFF);
            }
        }
    }
    if (count != 0) {
        count--;
    }
    g->p16(v + tiltCount, count);
}

// moveFlipper turns a flipper towards its end or back. Left ones turn from -1
// down, right ones from 0 up.
void Game::moveFlipper(uint32_t f) {
    Game* const g = this;
    uint32_t v = g->vars();
    bool left = g->s16(f + flipperRight) != 0;
    uint32_t key = uint32_t(10876);
    uint32_t up = uint32_t(10878);
    int16_t speed = g->s16(f + flipperSpeed);
    int16_t end = g->s16(f + flipperEnd);
    int16_t at = g->s16(f + flipperTurn);
    int16_t gain = g->s16(f + flipperGain);
    int16_t most = g->s16(f + flipperFast);
    int16_t back = g->s16(f + flipperReturn);
    int16_t fall = g->s16(f + flipperFall);
    if (left) {
        const uint32_t v_1 = leftOn;
        const uint32_t v_2 = leftUp;
        key = v_1;
        up = v_2;
        const int16_t v_3 = int16_t(-speed);
        const int16_t v_4 = int16_t(~end);
        const int16_t v_5 = int16_t(~at);
        const int16_t v_6 = int16_t(-most);
        const int16_t v_7 = int16_t(-fall);
        speed = v_3;
        end = v_4;
        at = v_5;
        most = v_6;
        fall = v_7;
    }
    bool pressed = (g->d8(v + flippersOn) != 0) && (g->d8(v + key) != 0);
    if (pressed) {
        at += g->perFrame(speed);
    } else {
        at += speed;
    }
    if (at < 0) {
        const int16_t v_8 = 0;
        const int16_t v_9 = 0;
        at = v_8;
        speed = v_9;
        if (!pressed) {
            g->p8(v + up, 0);
        }
    } else if (pressed && (at >= end)) {
        const int16_t v_10 = end;
        const int16_t v_11 = 0;
        at = v_10;
        speed = v_11;
        g->p8(v + up, 0xFF);
    } else if (pressed) {
        speed = go::min<int16_t>(int16_t(speed + gain), most);
    } else if (at > end) {
        const int16_t v_12 = end;
        const int16_t v_13 = 0;
        at = v_12;
        speed = v_13;
    } else {
        speed = go::max<int16_t>(int16_t(speed - back), fall);
    }
    if (left) {
        const int16_t v_14 = int16_t(~at);
        const int16_t v_15 = int16_t(-speed);
        at = v_14;
        speed = v_15;
    }
    g->p16(f + flipperSpeed, uint16_t(speed));
    g->p16(f + flipperTurn, uint16_t(at));
    g->p16(f + flipperNow, uint16_t(int16_t(at >> 6)));
}

// flipperSounds plays an effect when a flipper reaches its end or leaves it
// (104A5h).
void Game::flipperSounds() {
    Game* const g = this;
    for (uint32_t i = 0; i < uint32_t(2); i++) {
        uint8_t was = g->d8(uint32_t(soundsMade + i));
        uint8_t is = g->d8((g->vars() + leftUp) + i);
        if (was == is) {
            continue;
        }
        if (int8_t(uint8_t(was - is)) < 0) {
            g->sound(soundDown);
        } else {
            g->sound(soundUp);
        }
        g->p8(uint32_t(soundsMade + i), is);
    }
}

// restFlippers moves the flippers while no ball is in play, four times a
// frame as with one (1048Bh).
void Game::restFlippers() {
    Game* const g = this;
    for (int i_1 = 0; i_1 < 4; i_1++) {
        g->controls();
    }
    g->flipperSounds();
}

}  // namespace port
