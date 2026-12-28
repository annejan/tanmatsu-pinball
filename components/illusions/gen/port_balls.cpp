// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

uint8_t Ball::d8(uint32_t f) {
    Ball b = *this;
    return b.g->d8(b.a + f);
}

int16_t Ball::s16(uint32_t f) {
    Ball b = *this;
    return b.g->s16(b.a + f);
}

uint32_t Ball::d32(uint32_t f) {
    Ball b = *this;
    return b.g->d32(b.a + f);
}

void Ball::p8(uint32_t f, uint8_t v) {
    Ball b = *this;
    b.g->p8(b.a + f, v);
}

void Ball::p16(uint32_t f, int16_t v) {
    Ball b = *this;
    b.g->p16(b.a + f, uint16_t(v));
}

void Ball::p32(uint32_t f, uint32_t v) {
    Ball b = *this;
    b.g->p32(b.a + f, v);
}

bool Ball::moves() {
    Ball b = *this;
    return (b.d8(ballGone) == 0) && (int8_t(b.d8(ballStuck)) >= 0);
}

// balls calls f for every ball that moves, with its place in the list.
void Game::balls(std::function<void(int, Ball)> f) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t n = g->d16(v + ballCount);
    for (int i = 0, n_1 = int(n); i < n_1; i++) {
        {
            Ball b = (Ball{g, uint32_t(g->d32(index(v + ballList, i, 4)))});
            if (b.moves()) {
                f(i, b);
            }
        }
    }
    g->p16(v + ballsLeft, 0);
}

// moveBalls moves the balls and flippers for a frame, in four parts (1023Eh).
void Game::moveBalls() {
    Game* const g = this;
    uint32_t v = g->vars();
    for (int part = 0; part < 4; part++) {
        g->balls([&](int _, Ball b) {
            b.p8(ballOnFloor, 0);
            if (part == 0) {
                b.p16(ballZone, int16_t(-1));
            }
            if (g->touch(b)) {
                g->bounce(b);
            }
        });
        g->controls();
        if (g->d16(v + ballCount) == 0) {
            continue;
        }
        g->step();
        g->step();
        if ((part == 0) && (g->d8(v + frozen) != 0)) {
            break;
        }
    }
    g->flipperSounds();
}

// step moves the balls by their speed, then lets them hit each other
// (133BFh).
void Game::step() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->balls([&](int i, Ball b) {
        uint32_t x = b.d32(ballExactX);
        uint32_t y = b.d32(ballExactY);
        x += uint32_t(int32_t(int16_t(g->perFrame(b.s16(ballSpeedX)) >> 1)));
        y += uint32_t(int32_t(int16_t(g->perFrame(b.s16(ballSpeedY)) >> 1)));
        b.p32(ballExactX, x);
        b.p32(ballExactY, y);
        int16_t px = int16_t(int32_t(x) >> 10);
        int16_t py = int16_t(int32_t(y) >> 10);
        b.p16(ballX, px);
        b.p16(ballY, py);
        if (((px >= (4 * tableRow)) || (px < int16_t(-ballWidth))) || (py < int16_t(-ballWidth))) {
            g->bringBack(b);
            return;
        }
        int16_t row = g->s16(index(v + cellRows, int(int16_t((int16_t(py + 8)) >> 3)), 2));
        int16_t cell = int16_t(row + int16_t((int16_t(px + 8)) >> 3));
        uint8_t kind = g->d8(index(b.d32(ballCells), int(cell), 1));
        uint32_t slope = index(g->d32(v + slopes), int(kind), 4);
        int16_t sx = int16_t(g->s16(slope) + g->s16(v + gravityX));
        int16_t sy = int16_t(g->s16(slope + 2) + g->s16(v + gravityY));
        b.p16(ballSlopeX, sx);
        b.p16(ballSlopeY, sy);
        if (b.d8(ballOnFloor) == 0) {
            b.p16(ballSpeedX, int16_t(b.s16(ballSpeedX) + sx));
            b.p16(ballSpeedY, int16_t(b.s16(ballSpeedY) + sy));
        }
        {
            int16_t spin = b.s16(ballSpin);
            if (spin > 0) {
                b.p16(ballSpin, int16_t(spin - 1));
            } else if (spin < 0) {
                b.p16(ballSpin, int16_t(spin + 1));
            }
        }
        int n = int(g->d16(v + ballCount));
        {
            int j = i + 1;
            for (; j < n; j++) {
                g->hit(b, Ball{g, uint32_t(g->d32(index(v + ballList, j, 4)))});
            }
        }
        g->p16(v + othersLeft, 0);
    });
}

// bringBack has a ball launched again that is outside of the table. In a
// multiball one can be knocked off a ramp and fly over the side. The original
// takes what comes after the table's data for its surfaces then.
void Game::bringBack(Ball b) {
    Game* const g = this;
    g->toPlunger(b);
    {
        uint16_t s = g->d16(g->vars() + gameState);
        if ((s == stateServe) || (s == stateAgain)) {
            return;
        }
    }
    b.p8(ballGone, 0xFF);
    {
        uint32_t t = g->vars() + saveTime;
        if (g->d16(t) == 0) {
            g->p16(t, 2);
        }
    }
}

// perFrame turns a speed for 50 frames a second into one for the screen's.
int16_t Game::perFrame(int16_t speed) {
    Game* const g = this;
    return int16_t((int64_t(speed) * 50) / int64_t(g->d16(refresh)));
}

// toPlunger puts a ball back to where it waits for its launch (29A5Ah).
void Game::toPlunger(Ball b) {
    Game* const g = this;
    int16_t x = int16_t(int16_t(b.s16(ballX) & 7) + 0x11C);
    int16_t y = int16_t(int16_t(b.s16(ballY) & 7) + 0x1FE);
    b.p16(ballX, x);
    b.p16(ballY, y);
    b.p32(ballExactX, uint32_t(x) << 10);
    b.p32(ballExactY, (((uint32_t(x) << 10) & ~0xFFFF) | uint32_t(y)) << 10);
    b.p32(ballSpeedX, (b.d32(ballSpeedX) & 0xFF00FF) + 0x2000200);
    b.p8(ballStuck, 0);
    g->toLayer(b, true);
}

// toLayer moves a ball onto the ramps or down to the table (2C467h, 2C414h):
// each layer has its own shape, surfaces, slopes and triggers.
void Game::toLayer(Ball b, bool ramps) {
    Game* const g = this;
    uint32_t from = g->vars() + 0x28A6;
    uint8_t layer = uint8_t(0);
    if (ramps) {
        const uint32_t v_1 = from + 0x18;
        const uint8_t v_2 = 0xFF;
        from = v_1;
        layer = v_2;
    }
    for (uint32_t i = 0; i < uint32_t(6); i++) {
        b.p32(uint32_t(ballSurfaces + uint32_t(4 * i)), g->d32(from + uint32_t(4 * i)));
    }
    b.p8(ballLayer, layer);
}

}  // namespace port
