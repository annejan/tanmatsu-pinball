// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// hit lets two balls that touch exchange speed, and moves them apart.
void Game::hit(Ball b, Ball o) {
    Game* const g = this;
    constexpr int reach = 17;
    constexpr int touch = 16;
    if ((!b.moves()) || (b.d8(ballLayer) != o.d8(ballLayer))) {
        return;
    }
    int16_t dx = int16_t(o.s16(ballX) - b.s16(ballX));
    int16_t dy = int16_t(o.s16(ballY) - b.s16(ballY));
    if ((((dx > reach) || (dx < int16_t(-reach))) || (dy > reach)) || (dy < int16_t(-reach))) {
        return;
    }
    uint32_t p = index(index(pairs, int(g->s16(index(pairRows, int(dy), 2))), 1), int(dx), 8);
    uint16_t dist = g->d16(p);
    if (dist == 0) {
        return;
    }
    if (dist < touch) {
        uint32_t x = uint32_t(int32_t(g->s16(p + 4)));
        uint32_t y = uint32_t(int32_t(g->s16(p + 6)));
        if (dy < 0) {
            o.p32(ballExactX, o.d32(ballExactX) + x);
            o.p32(ballExactY, o.d32(ballExactY) + y);
        } else {
            b.p32(ballExactX, b.d32(ballExactX) - x);
            b.p32(ballExactY, b.d32(ballExactY) - y);
        }
    }
    int16_t bx = int16_t(b.s16(ballSpeedX) >> 4);
    int16_t by = int16_t(b.s16(ballSpeedY) >> 4);
    int16_t ox = int16_t(o.s16(ballSpeedX) >> 4);
    int16_t oy = int16_t(o.s16(ballSpeedY) >> 4);
    int16_t turned{};
    bool apart{};
    bool steep{};
    bool falling{};
    {
        uint32_t kind = uint32_t(pairKinds + uint32_t(int32_t(g->s16(index(pairKinds, int(g->s16(p + 2)), 2)))));
        const uint32_t on_1 = kind;
        if (on_1 == 0x13794) {
            const int16_t v_2 = int16_t(-dy);
            const bool v_3 = ox < bx;
            turned = v_2;
            apart = v_3;
        } else if (on_1 == 0x138FC) {
            const int16_t v_4 = int16_t(-dx);
            const bool v_5 = oy <= by;
            const bool v_6 = true;
            turned = v_4;
            apart = v_5;
            steep = v_6;
        } else if (on_1 == 0x13A5E) {
            const int16_t v_7 = dy;
            const bool v_8 = ox < bx;
            const bool v_9 = true;
            turned = v_7;
            apart = v_8;
            falling = v_9;
        } else if (on_1 == 0x13BB3) {
            const int16_t v_10 = int16_t(-dx);
            const bool v_11 = oy > by;
            const bool v_12 = true;
            const bool v_13 = true;
            turned = v_10;
            apart = v_11;
            steep = v_12;
            falling = v_13;
        } else if (on_1 == 0x13D2B) {
            const int16_t v_14 = dx;
            const bool v_15 = oy <= by;
            const bool v_16 = true;
            const bool v_17 = true;
            turned = v_14;
            apart = v_15;
            steep = v_16;
            falling = v_17;
        } else if (on_1 == 0x13E9A) {
            const int16_t v_18 = int16_t(-dy);
            const bool v_19 = ox > bx;
            const bool v_20 = true;
            turned = v_18;
            apart = v_19;
            falling = v_20;
        } else if (on_1 == 0x14004) {
            const int16_t v_21 = dx;
            const bool v_22 = oy > by;
            const bool v_23 = true;
            turned = v_21;
            apart = v_22;
            steep = v_23;
        } else if (on_1 == 0x1415D) {
            const int16_t v_24 = dy;
            const bool v_25 = ox > bx;
            turned = v_24;
            apart = v_25;
        } else {
            go::fatal("hit.go:68");
        }
    }
    if (apart) {
        return;
    }
    uint32_t row = uint32_t(g->d16(index(turnedRow, int(turned), 2)));
    const auto at = [&](uint32_t table, int16_t speed) -> int16_t { return g->s16(index(table + row, int(speed), 2)); };
    const auto given = [&](int16_t x, int16_t y) -> std::tuple<int16_t, int16_t> {
        int16_t xx = at(straight, x);
        int16_t yy = at(across, y);
        int16_t xy = at(mixed, y);
        int16_t yx = at(mixed, x);
        if (steep) {
            const int16_t v_26 = at(across, x);
            const int16_t v_27 = at(straight, y);
            xx = v_26;
            yy = v_27;
        }
        if (falling) {
            return {int16_t(int16_t(xx - xy)), int16_t(int16_t(yy - yx))};
        } else if (steep) {
            return {int16_t(int16_t(xy - xx)), int16_t(int16_t(yx + yy))};
        }
        return {int16_t(int16_t(xx + xy)), int16_t(int16_t(yx - yy))};
    };
    const auto less = [&](int16_t speed, int16_t part) -> int16_t {
        if ((speed < 0) == (part < 0)) {
            return int16_t(speed - part);
        }
        return int16_t(speed + part);
    };
    const auto r_28 = given(bx, by);
    int16_t bgx = std::get<0>(r_28);
    int16_t bgy = std::get<1>(r_28);
    const auto r_29 = given(ox, oy);
    int16_t ogx = std::get<0>(r_29);
    int16_t ogy = std::get<1>(r_29);
    const int16_t v_30 = less(b.s16(ballSpeedX), bgx);
    const int16_t v_31 = less(b.s16(ballSpeedY), bgy);
    bx = v_30;
    by = v_31;
    const int16_t v_32 = less(o.s16(ballSpeedX), ogx);
    const int16_t v_33 = less(o.s16(ballSpeedY), ogy);
    ox = v_32;
    oy = v_33;
    b.p16(ballSpeedX, int16_t(bx + ogx));
    b.p16(ballSpeedY, int16_t(by + ogy));
    o.p16(ballSpeedX, int16_t(ox + bgx));
    o.p16(ballSpeedY, int16_t(oy + bgy));
}

}  // namespace port
