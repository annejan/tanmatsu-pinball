// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// targets does what targets and holes need in each frame (30784h).
void Game::targets() {
    Game* const g = this;
    g->redrawTarget();
    g->targetLights();
    g->holes();
    g->raiseBanks();
}

// redrawTarget has the next drop target drawn that went down or came up
// (3086Dh).
void Game::redrawTarget() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t top = g->d32(v + redrawTop);
    if (top == redrawBottom) {
        return;
    }
    g->p32(v + redrawTop, top + 6);
    {
        uint32_t t = g->d32(top + 2);
        if (g->d16(top) == 1) {
            g->setDrop(t, g->d8(t + dropDown));
        }
    }
}

// targetLights lights the targets that were hit for some frames (308E7h).
void Game::targetLights() {
    Game* const g = this;
    constexpr int lights = 0x28DA;
    constexpr int lightAt = 0x16;
    constexpr int lightAfter = 2;
    uint32_t base = g->d32(g->vars() + lights);
    uint32_t at = base;
    for (;;) {
        int16_t offset = g->s16(at);
        at += 2;
        if (offset == 0) {
            break;
        }
        uint32_t t = index(base, int(offset), 1);
        uint8_t n = g->d8(t);
        if (n == 0) {
            continue;
        } else if (n > 0x7F) {
            g->p8(t, lightAfter);
        } else {
            n--;
            {
                g->p8(t, n);
                if (n != 0) {
                    continue;
                }
            }
        }
        {
            uint32_t light = g->d32(t + lightAt);
            if (light != 0) {
                g->setTarget(light, n);
            }
        }
    }
    g->p32(regBall, at);
}

// holes lets the balls out that are in holes, one after the other. A ball can
// come out of another hole than it went into (30996h).
void Game::holes() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t h = g->d32(v + holeNow);
    if (h == 0) {
        uint32_t top = g->d32(v + holeEvents);
        if (top == holesBottom) {
            return;
        }
        g->p32(v + holeEvents, top + 4);
        h = g->d32(top);
        uint16_t wait = uint16_t(76);
        if (g->d32(g->holeOut(h) + holeLight) == 0) {
            wait = 0xFFCE;
        }
        g->p16(h + holeTimer, wait);
        g->p32(v + holeNow, h);
        return;
    }
    bool other = uint8_t(g->d8(h + holeFlags) & 2) != 0;
    uint32_t out = g->holeOut(h);
    const auto free = [&]() -> Ball {
        g->p32(v + holeNow, 0);
        Ball b = g->holeBall(h);
        b.p8(ballStuck, uint8_t(b.d8(ballStuck) & ~0x80));
        if (other) {
            g->off(h + holeFlags, 2);
        }
        g->p8(h + port::holeBall, 0);
        return b;
    };
    int16_t n = g->s16(h + holeTimer);
    if (n < 0) {
        n++;
        g->p16(h + holeTimer, uint16_t(n));
        if (n == 0) {
            g->throwOut(free(), out);
        }
        return;
    }
    n--;
    g->p16(h + holeTimer, uint16_t(n));
    if (n == 0) {
        if (!other) {
            g->effect(holeOpens);
        }
        free();
    }
    constexpr int throws = 60;
    constexpr int blinks = 50;
    if (n == throws) {
        g->throwOut(g->holeBall(h), out);
    } else if ((n >= 0) && (n < blinks)) {
        {
            uint32_t s = g->d32(out + holeSound);
            if (((int16_t(n & 7) == 0) && other) && (s != 0)) {
                g->sound(s);
            }
        }
        g->setTarget(g->d32(out + holeLight), uint8_t(int16_t(n & 4)));
    }
}

// holeOut is the hole that a ball in h comes out of.
uint32_t Game::holeOut(uint32_t h) {
    Game* const g = this;
    if (uint8_t(g->d8(h + holeFlags) & 2) != 0) {
        return g->d32(h + holeTarget);
    }
    return h;
}

Ball Game::holeBall(uint32_t h) {
    Game* const g = this;
    Ball b = Ball{g, uint32_t(g->d32(index(g->vars() + ballByID, int(g->d8(h + port::holeBall)), 4)))};
    g->p32(regBall, b.a);
    return b;
}

// throwOut puts a ball where it comes out of a hole.
void Game::throwOut(Ball b, uint32_t h) {
    Game* const g = this;
    int16_t x = g->s16(h + holeX);
    int16_t y = g->s16(h + holeY);
    b.p16(ballX, x);
    b.p16(ballY, y);
    b.p32(ballExactX, uint32_t(int32_t(x) << 10));
    b.p32(ballExactY, uint32_t(int32_t(y) << 10));
    b.p16(ballSpeedX, int16_t(int16_t(b.s16(ballSpeedX) & 0xFF) + g->s16(h + holeSpeedX)));
    b.p16(ballSpeedY, int16_t(int16_t(b.s16(ballSpeedY) & 0xFF) + g->s16(h + holeSpeedY)));
    g->toLayer(b, g->d16(h + holeLayer) == 1);
}

// raiseBanks brings banks of drop targets up again after a while, one bank
// after the other (30799h).
void Game::raiseBanks() {
    Game* const g = this;
    constexpr int raiseBank = 0x2AD4;
    constexpr int raiseWait = 0x2AD8;
    constexpr int raiseAfter = 100;
    uint32_t v = g->vars();
    uint16_t n = g->d16(v + raiseWait);
    if (n == 0) {
        {
            uint32_t top = g->d32(v + raiseTop);
            if (top != raiseBottom) {
                g->p16(v + raiseWait, raiseAfter);
                g->p32(v + raiseBank, g->d32(top));
                g->p32(v + raiseTop, top + 4);
            }
        }
        return;
    }
    n--;
    {
        g->p16(v + raiseWait, n);
        if (n != 0) {
            return;
        }
    }
    {
        uint32_t t = g->d32(g->d32(v + raiseBank));
        for (; t != 0; t = g->d32(t + dropNext)) {
            g->p8(t + dropDown, 0);
            g->redraw(t);
        }
    }
}

// redraw puts a drop target onto the stack of redrawTarget.
void Game::redraw(uint32_t t) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t top = g->d32(v + redrawTop) - 6;
    g->p32(top + 2, t);
    g->p16(top, 1);
    g->p32(v + redrawTop, top);
}

}  // namespace port
