// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// zones looks where the balls are (2C1DAh).
void Game::zones() {
    Game* const g = this;
    uint32_t v = g->vars();
    int n = int(g->d16(v + ballCount));
    for (int i = 0, n_1 = n; i < n_1; i++) {
        Ball b = Ball{g, uint32_t(g->d32(index(v + ballList, i, 4)))};
        g->p32(regBall, b.a);
        if ((b.d8(ballGone) != 0) || (!g->zonesOf(b))) {
            g->leaveLane(b);
        }
    }
    g->p16(v + ballsLeft, 0);
}

// zonesOf does what the first zone with the ball is for. The ball has left the
// others, which wait for the next then. It tells whether there was a zone.
bool Game::zonesOf(Ball b) {
    Game* const g = this;
    uint16_t x = uint16_t(int16_t(b.s16(ballX) + 8));
    uint16_t y = uint16_t(int16_t(b.s16(ballY) + 8));
    const auto leave = [&](uint32_t z) {
        {
            uint32_t r = g->d32(z + zoneRecord);
            if ((g->d16(z + zoneKind) <= zoneLane) && (g->d8(r) == b.d8(ballID))) {
                g->p8(r, 0);
            }
        }
    };
    uint32_t z = b.d32(ballZones);
    for (;; z += zoneSize) {
        if (g->s16(z) < 0) {
            return false;
        }
        if ((((x >= g->d16(z)) && (y >= g->d16(z + 2))) && (x <= g->d16(z + 4))) && (y <= g->d16(z + 6))) {
            break;
        }
        leave(z);
    }
    uint32_t r = g->d32(z + zoneRecord);
    const uint16_t on_1 = g->d16(z + zoneKind);
    if (on_1 == zoneStart) {
        g->enterTable(b, r);
    } else if (on_1 == zoneLane) {
        g->enterLane(b, r);
    } else if (on_1 == zoneUp) {
        g->leaveLane(b);
        g->toLayer(b, true);
    } else if (on_1 == zoneDown) {
        g->leaveLane(b);
        g->toLayer(b, false);
    } else if (on_1 == zoneHole) {
        g->enterHole(b, r);
    }
    {
        z += zoneSize;
        for (; g->s16(z) >= 0; z += zoneSize) {
            if (g->d16(z + zoneKind) != zoneHole) {
                leave(z);
            } else {
                {
                    uint32_t r = g->d32(z + zoneRecord);
                    if (g->d8(r + port::holeBall) == b.d8(ballID)) {
                        g->p8(r + port::holeBall, 0);
                    }
                }
            }
        }
    }
    return true;
}

void Game::leaveLane(Ball b) {
    Game* const g = this;
    {
        uint32_t lane = b.d32(ballLane);
        if (lane != 0) {
            g->p8(lane, 0);
            b.p32(ballLane, 0);
        }
    }
}

void Game::enterLane(Ball b, uint32_t r) {
    Game* const g = this;
    b.p32(ballLane, r);
    if (g->d8(r) != 0) {
        return;
    }
    g->p8(r, b.d8(ballID));
    g->passLane(r);
}

void Game::passLane(uint32_t r) {
    Game* const g = this;
    g->lightFor(g->d32(r + laneLamp), r + lanePoints, r + laneMore);
    g->effect(g->d32(r + laneEffect));
    g->showAny(g->d32(r + laneScript));
}

// lightFor gives the points for a lamp and lights it.
void Game::lightFor(uint32_t lamp, uint32_t points, uint32_t more) {
    Game* const g = this;
    constexpr int long_ = 12;
    constexpr int short_ = 8;
    if (lamp != 0) {
        if (g->light(lamp)) {
            g->blink(lamp, short_);
            g->addScore(more);
            return;
        }
        g->blink(lamp, long_);
    }
    g->addPoints(points);
}

// enterTable: the ball comes from the plunger and is in play now.
void Game::enterTable(Ball b, uint32_t r) {
    Game* const g = this;
    if (b.d8(ballID) != g->d8(r)) {
        uint32_t v = g->vars();
        if (g->d8(v + port::newBall) != 0) {
            uint32_t script = uint32_t(10514);
            if (g->d16(v + lastBall) != g->d16(v + ballNumber)) {
                script = lastScript;
            }
            g->show(g->d32(v + script));
        }
        g->p16(v + tiltCount, 0);
        g->p8(v + port::newBall, 0);
        g->p8(r, b.d8(ballID));
        g->p8(v + launched, 0);
        g->p8(v + relaunched, 0);
        b.p8(ballNew, 0);
        g->passLane(r);
    }
    g->leaveLane(b);
}

void Game::enterHole(Ball b, uint32_t r) {
    Game* const g = this;
    constexpr int held = 0x80;
    if ((uint8_t(b.d8(ballStuck) & held) != 0) || (g->d8(r + port::holeBall) != 0)) {
        return;
    }
    if (g->d8(r + holeKeeps) != 0) {
        uint32_t v = g->vars();
        {
            uint32_t lamp = g->d32(r + holeLamp);
            if (lamp != 0) {
                g->p8(lamp, uint8_t(g->d8(lamp) | g->playerMask()));
                r = lamp;
            }
        }
        g->p8(r + holeCount, uint8_t(g->d8(r + holeCount) + 1));
        g->p16(v + holesFull, uint16_t(g->d16(v + holesFull) + 1));
    }
    g->p8(r + port::holeBall, b.d8(ballID));
    b.p8(ballStuck, uint8_t(b.d8(ballStuck) | held));
    g->addPoints(r + holePoints);
    g->effect(holeEffect);
    g->showAny(g->d32(r + holeScript));
}

// triggers does what the surfaces that the balls hit are for (2C7FCh).
void Game::triggers() {
    Game* const g = this;
    uint32_t v = g->vars();
    int n = int(g->d16(v + ballCount));
    for (int i = 0, n_1 = n; i < n_1; i++) {
        Ball b = Ball{g, uint32_t(g->d32(index(v + ballList, i, 4)))};
        g->p32(regBall, b.a);
        int16_t no = b.s16(ballZone);
        if ((b.d8(ballGone) != 0) || (no < 0)) {
            continue;
        }
        uint32_t t = g->d32(b.d32(ballTriggers) + uint32_t(4 * uint32_t(no)));
        if (t == 0) {
            continue;
        }
        const uint16_t on_2 = g->d16(t);
        if (on_2 == triggerTarget) {
            g->hitTarget(t, no);
        } else if (on_2 == triggerDrop) {
            g->dropTarget(t);
        } else if (on_2 == triggerRamp) {
            g->throwBall(b, t);
        }
    }
    g->p16(v + ballsLeft, 0);
}

void Game::hitTarget(uint32_t t, int16_t no) {
    Game* const g = this;
    constexpr int timed = 0x20;
    constexpr int wait = 6;
    if (no < timed) {
        if (g->d8(t + targetTimer) != 0) {
            return;
        }
        g->p8(t + targetTimer, wait);
    }
    uint32_t group = g->d32(t + targetGroup);
    g->lightFor(g->d32(t + targetLamp), group + groupPoints, group + groupMore);
    g->effect(g->d32(t + targetEffect));
    g->showAny(g->d32(group + groupScript));
    g->showAny(g->d32(t + targetScript));
}

void Game::dropTarget(uint32_t t) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t bank = g->d32(t + dropBank);
    {
        uint32_t lamp = g->d32(t + dropLamp);
        if (lamp != 0) {
            g->light(lamp);
        }
    }
    g->addPoints(bank + bankPoints);
    {
        uint32_t a = g->d32(t + dropSound);
        if (a != 0) {
            g->sound(a);
        }
    }
    g->p8(t + dropDown, 0xFF);
    g->redraw(t);
    {
        uint32_t o = g->d32(bank);
        for (; o != 0; o = g->d32(o + dropNext)) {
            if (g->d8(o + dropDown) == 0) {
                return;
            }
        }
    }
    g->showAny(g->d32(bank + bankScript));
    if (uint8_t(g->d8(bank + bankFlags) & 1) == 0) {
        uint32_t top = g->d32(v + raiseTop) - 4;
        g->p32(top, bank);
        g->p32(v + raiseTop, top);
    }
}

// throwBall gives the ball a fixed speed while a goal is open.
void Game::throwBall(Ball b, uint32_t t) {
    Game* const g = this;
    uint32_t goal = g->d32(t + 2);
    if (uint8_t(g->d8(goal + goalOpen) & g->playerMask()) == 0) {
        return;
    }
    b.p32(ballSpeedX, g->d32(t + 6));
    g->reach(goal);
}

// countDown puts the values back that were raised for a time (2CB69h).
void Game::countDown() {
    Game* const g = this;
    constexpr int frames = 0x26;
    constexpr int first = 0x28;
    constexpr int now = 0x30;
    {
        uint32_t p = g->d32(g->vars() + countdowns);
        for (; g->d32(p) != 0; p += 4) {
            uint32_t r = g->d32(p);
            uint16_t left = g->d16(r + frames);
            if (left == 0) {
                continue;
            }
            g->p16(r + frames, uint16_t(left - 1));
            if (left > 1) {
                continue;
            }
            g->p32(r + now, g->d32(r + first));
            g->p32((r + now) + 4, g->d32((r + first) + 4));
            g->p32((r + now) + 8, 0);
            g->p32((r + now) + 12, 0);
            break;
        }
    }
}

// waitTimers counts the frames until bumpers, slingshots and targets can be
// hit again (2CBCFh).
void Game::waitTimers() {
    Game* const g = this;
    uint32_t v = g->vars();
    const auto tick = [&](uint32_t a) {
        {
            uint8_t n = g->d8(a);
            if (n != 0) {
                g->p8(a, uint8_t(n - 1));
            }
        }
    };
    for (const auto& list_ : Array<uint32_t, 2>{{uint32_t(bumperList), uint32_t(slingList)}}) {
        uint32_t list = list_;
        uint32_t at = g->d32(v + list);
        {
            uint32_t p = at;
            for (; g->d16(p) != 0; p += 2) {
                tick(index(at, int(g->s16(p)), 1) + hitTimer);
            }
        }
    }
    for (const auto& list_ : Array<uint32_t, 2>{{uint32_t(triggers1), uint32_t(triggers2)}}) {
        uint32_t list = list_;
        {
            uint32_t p = g->d32(v + list);
            for (; g->d32(p) != 0; p += 4) {
                {
                    uint32_t t = g->d32(p);
                    if (g->d16(t) == triggerTarget) {
                        tick(t + targetTimer);
                    }
                }
            }
        }
    }
}

}  // namespace port
