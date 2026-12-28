// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

int32_t Game::sin(int16_t angle) {
    Game* const g = this;
    return int32_t(g->s16(index(sines, int(angle), 2)));
}

int32_t Game::cos(int16_t angle) {
    Game* const g = this;
    return int32_t(g->s16(index(cosines, int(angle), 2)));
}

// bounce sends a ball away from what it touches (12C20h).
void Game::bounce(Ball b) {
    Game* const g = this;
    uint32_t v = g->vars();
    const auto limit = [&](int16_t speed) -> int16_t { return go::min<int16_t>(go::max<int16_t>(speed, int16_t(-topSpeed)), topSpeed); };
    int32_t x = int32_t(limit(int16_t(b.s16(ballSpeedX) + g->s16(v + pushX))));
    int32_t y = int32_t(limit(int16_t(b.s16(ballSpeedY) + g->s16(v + pushY))));
    int16_t back = int16_t((int16_t(0x800 - b.s16(ballAngle))) & 0x7FF);
    int32_t sin = g->sin(back);
    int32_t cos = g->cos(back);
    int16_t in = int16_t((((x * cos) - (y * sin)) << 3) >> 16);
    int16_t along = int16_t((((x * sin) + (y * cos)) << 3) >> 16);
    {
        int16_t push = b.s16(ballFlipY);
        if (push != 0) {
            if (uint16_t(abs(int16_t(push - in))) <= 4000) {
                along += b.s16(ballFlipX);
            }
            in += push;
        }
    }
    b.p32(ballFlipX, 0);
    if (in > 0) {
        const auto r_1 = g->reflect(b, in, along);
        in = std::get<0>(r_1);
        along = std::get<1>(r_1);
    }
    const int32_t v_2 = g->sin(b.s16(ballAngle));
    const int32_t v_3 = g->cos(b.s16(ballAngle));
    sin = v_2;
    cos = v_3;
    const int32_t v_4 = (int32_t(in) * cos) - (int32_t(along) * sin);
    const int32_t v_5 = (int32_t(in) * sin) + (int32_t(along) * cos);
    x = v_4;
    y = v_5;
    b.p16(ballSpeedX, limit(int16_t(int16_t(x >> 15) - g->s16(v + pushX))));
    b.p16(ballSpeedY, limit(int16_t(int16_t(y >> 15) - g->s16(v + pushY))));
    if (b.s16(ballTouching) >= 6) {
        constexpr int out = int(-0x200);
        b.p32(ballExactX, b.d32(ballExactX) + uint32_t(int32_t(out * cos) >> 14));
        b.p32(ballExactY, b.d32(ballExactY) + uint32_t(int32_t(out * sin) >> 14));
    }
}

// reflect turns the speed of a ball that hits a surface, and spins it.
std::tuple<int16_t, int16_t> Game::reflect(Ball b, int16_t in, int16_t along) {
    Game* const g = this;
    in = int16_t(-in);
    int32_t wide = int32_t(along) << 4;
    if ((int16_t(int16_t(in >> 1) + 1) >= int16_t(-abs(int16_t(wide >> 16)))) || (abs(int16_t(wide / int32_t(in))) >= b.s16(glance)) || (in >= b.s16(deadStop))) {
        in = 0;
    } else {
        {
            uint8_t n = b.d8(ballBumper);
            if ((n != 0) && (in <= int16_t(-50))) {
                in -= 5500;
                g->hitBumper(n);
            } else {
                {
                    uint8_t n = b.d8(ballSling);
                    if ((n != 0) && (in <= int16_t(-100))) {
                        in -= 3500;
                        along += b.s16(ballKick);
                        g->hitSling(n);
                    }
                }
            }
        }
        in = int16_t((int32_t(in) * int32_t(b.s16(spring))) >> 8);
    }
    int16_t spin = int16_t((int32_t(int16_t(b.s16(ballSpin) - along)) << 8) / int32_t(b.s16(grip)));
    along += int16_t(int16_t(spin * 5) >> 3);
    b.p16(ballSpin, int16_t(b.s16(ballSpin) - spin));
    {
        int16_t drag = int16_t(uint16_t(uint16_t(uint16_t(abs(along)) >> 12) + 1));
        if (along > 0) {
            along -= drag;
        } else if (along < 0) {
            along += drag;
        }
    }
    return {int16_t(in), int16_t(along)};
}

// hitRecord finds record n, from 1, of a list, and tells whether it is ready.
std::tuple<uint32_t, bool> Game::hitRecord(uint32_t list, uint8_t n) {
    Game* const g = this;
    uint32_t rec{};
    bool ready{};
    uint32_t at = g->d32(g->vars() + list);
    rec = index(at, int(g->s16((at + uint32_t(2 * uint32_t(n))) - 2)), 1);
    return {uint32_t(rec), bool(g->d8(rec + hitTimer) == 0)};
}

// hitPay gives the points of a record.
void Game::hitPay(uint32_t rec) {
    Game* const g = this;
    g->p8(rec + hitTimer, hitFrames);
    g->addScore(rec + hitPoints);
}

void Game::hitBumper(uint8_t n) {
    Game* const g = this;
    const auto r_1 = g->hitRecord(bumperList, n);
    uint32_t rec = std::get<0>(r_1);
    bool ready = std::get<1>(r_1);
    if (!ready) {
        return;
    }
    g->hitPay(rec);
    g->showAny(g->d32(rec + hitScript));
    {
        uint32_t a = g->d32(rec + hitSound);
        if (a != 0) {
            g->keep([&]() { g->sound(a); });
        }
    }
}

void Game::hitSling(uint8_t n) {
    Game* const g = this;
    const auto r_1 = g->hitRecord(slingList, n);
    uint32_t rec = std::get<0>(r_1);
    bool ready = std::get<1>(r_1);
    g->p8(rec + hitNow, 0xFF);
    if (!ready) {
        return;
    }
    g->hitPay(rec);
    {
        uint32_t a = g->d32(rec + hitSound);
        if (a != 0) {
            g->keep([&]() { g->sound(a); });
        }
    }
}

// keep leaves the ball where the original expects it, whatever f does.
void Game::keep(std::function<void()> f) {
    Game* const g = this;
    uint32_t b = g->d32(regBall);
    f();
    g->p32(regBall, b);
}

}  // namespace port
