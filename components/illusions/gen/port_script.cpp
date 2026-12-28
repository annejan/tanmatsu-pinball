// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// scripts runs a command of the script that is next (2D080h).
void Game::scripts() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t s = g->d32(v + scriptNow);
    if (s == 0) {
        uint16_t n = g->d16(v + showNow);
        uint32_t at = index(g->d32(v + showList), int(int16_t(n)), 4);
        {
            s = g->d32(at);
            if (s == 0) {
                return;
            }
        }
        g->p32(at, 0);
        g->p16(v + showNow, uint16_t((uint16_t(n + 1)) & 63));
        g->p32(v + scriptNow, s);
        g->p16(s + scriptAt, 0);
    }
    if (!g->command(s)) {
        g->p32(v + scriptNow, 0);
    }
}

// mode goes on with the script of the mode that runs (2CD3Ch).
void Game::mode() {
    Game* const g = this;
    uint32_t v = g->vars();
    if (g->d8(v + gameRuns) != 0) {
        g->videoGame();
        return;
    }
    if ((g->d8(v + multiball) != 0) && (uint16_t(g->d16(v + ballsToCome) + g->d16(v + ballCount)) <= 1)) {
        g->p8(v + multiball, 0);
        g->p8(v + modeEnds, 0xFF);
    }
    uint32_t s = g->d32(v + modeScript);
    if (g->d8(v + modeWaits) != 0) {
        uint32_t to = uint32_t(0);
        int16_t left = g->s16(v + modeTime);
        {
            uint16_t over = g->d16(v + modeOver);
            if ((g->d8(v + modeEnds) != 0) && (over != 0)) {
                to = modeOver;
            } else if ((g->d8(v + modeEnds) != 0) || (left == 0)) {
                to = modeLate;
            } else {
                if (left > 0) {
                    left--;
                    g->p16(v + modeTime, uint16_t(left));
                    uint16_t seconds = uint16_t(uint16_t(left) / g->d16(v + secondTicks));
                    g->p8(v + clockSeconds, uint8_t(uint16_t(seconds >> 8)));
                    g->p8((v + clockSeconds) + 1, uint8_t(seconds));
                }
                uint32_t goal = g->d32(v + modeGoal);
                if ((goal == 0) || (uint8_t(g->d8(goal + goalOpen) & g->playerMask()) != 0)) {
                    return;
                }
            }
        }
        if ((to != 0) && (s != 0)) {
            g->p16(s + scriptAt, g->d16(v + to));
            g->p16(v + to, 0);
        }
    }
    if (s != 0) {
        g->p8(v + modeWaits, 0);
        g->p32(v + modeGoal, 0);
        if (g->command(s)) {
            return;
        }
        g->p32(v + modeScript, 0);
        g->p32(v + backAnimation, 0);
        g->p32(v + background, 0);
    }
    g->p32(v + modeGoal, 0);
    g->p16(v + modeTime, 0);
    g->p16(v + modeLate, 0);
    g->p8(v + modeWaits, 0);
    g->p8(v + modeRuns, 0);
    g->p8(v + modeEnds, 0);
}

// videoGame runs one on the display once that shows nothing else.
void Game::videoGame() {
    Game* const g = this;
    uint32_t v = g->vars();
    const auto next = [&](uint32_t list, uint32_t at) -> uint32_t { return g->d32(index(g->d32(v + list), int(g->s16(v + at)), 4)); };
    g->p8(v + gameOver, 0);
    if ((((g->d32(v + scriptNow) != 0) || (next(showList, showNow) != 0)) || (g->d32(v + displayNow) != 0)) || (next(displayAll, displayAt) != 0)) {
        return;
    }
    uint32_t game = g->d32(v + gameNow);
    g->p32(regA0, game);
    g->p32(regBall, gameHelp);
    g->run(g->d32(game + 4));
    if (g->c->ZF) {
        return;
    }
    g->p8(v + gameOver, 0xFF);
    g->p8(v + gameRuns, 0);
    g->p32(v + gameNow, 0);
}

// commandSize is how far each is from the next.
Array<uint16_t, 32> commandSize = Array<uint16_t, 32>{{uint16_t(0), uint16_t(6), uint16_t(8), uint16_t(6), uint16_t(8), uint16_t(6), uint16_t(6), uint16_t(14), uint16_t(6), uint16_t(6), uint16_t(4), uint16_t(4), uint16_t(6), uint16_t(6), uint16_t(6), uint16_t(6), uint16_t(6), uint16_t(6), uint16_t(14), uint16_t(6), uint16_t(6), uint16_t(8), uint16_t(6), uint16_t(8), uint16_t(10), uint16_t(2), uint16_t(6), uint16_t(4), uint16_t(10), uint16_t(4), uint16_t(4), uint16_t(4)}};

// command runs the next command of a script, unless that is over. Then the
// script starts from the beginning the next time.
bool Game::command(uint32_t s) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint8_t mask = g->playerMask();
    uint16_t pos = g->d16(s + scriptAt);
    uint32_t at = index(s + scriptCode, int(int16_t(pos)), 1);
    uint16_t c = g->d16(at);
    if (c == 0) {
        g->p16(s + scriptAt, 0);
        return false;
    }
    g->p16(s + scriptAt, uint16_t(pos + commandSize[c]));
    uint16_t word = g->d16(at + 2);
    uint32_t a = g->d32(at + 2);
    const uint16_t on_1 = c;
    if (on_1 == cmdOpen) {
        uint8_t was = uint8_t(g->d8(a + goalOpen) & mask);
        g->set(a + goalOpen, mask);
        if ((was == 0) && (uint8_t(g->d8(a + goalDone) & mask) == 0)) {
            g->announce(a);
        }
        g->open(a, forever);
    } else if (on_1 == cmdOpenFor) {
        if (uint8_t(g->d8(a + goalDone) & mask) == 0) {
            g->set(a + goalOpen, mask);
            g->announce(a);
            g->open(a, g->frames(g->d16(at + 6)));
        }
    } else if (on_1 == cmdFinish) {
        g->darkenGoal(a);
        g->set(a + goalDone, mask);
        if ((g->s16(a + goalTime) >= 0) && (uint8_t(g->d8(a) & staysLit) == 0)) {
            g->off(a + goalOpen, mask);
        }
        g->p16(a + goalTime, forever);
    } else if (on_1 == cmdRaiseTarget) {
        if (g->d16(a) == triggerDrop) {
            g->p8(a + dropDown, 0);
            g->setDrop(a, g->d8(at + 6));
        }
    } else if (on_1 == cmdReach) {
        g->reach(a);
    } else if (on_1 == cmdResetAmount) {
        g->resetAmount(a);
    } else if (on_1 == cmdSetAmount) {
        g->p32(a + counterSum, g->d32(at + 6));
        g->p32((a + counterSum) + 4, g->d32(at + 10));
    } else if (on_1 == cmdOpenHole) {
        g->holeEvent(a, 0, 0);
    } else if (on_1 == cmdMode) {
        g->startMode(a);
    } else if (on_1 == cmdJump) {
        g->p16(s + scriptAt, word);
    } else if (on_1 == cmdSaveBall) {
        g->p16(v + saveTime, g->frames(word));
    } else if (on_1 == cmdReopen) {
        g->off(a + goalDone, mask);
    } else if (on_1 == cmdResetCounter) {
        g->resetCounter(a);
        {
            uint32_t step = a + counterSteps;
            for (; g->s16(step) >= 0; step += stepSize) {
                g->off(step + stepDone, mask);
                {
                    uint32_t lamp = g->d32(step + stepLamp);
                    if (lamp != 0) {
                        g->darken(lamp);
                    }
                }
            }
        }
    } else if (on_1 == cmdClose) {
        if (uint8_t(g->d8(a) & staysLit) == 0) {
            g->off(a + goalOpen, mask);
            g->darkenGoal(a);
        }
    } else if (on_1 == cmdStartSlide) {
        constexpr int start = 0x0A;
        g->p32(a + slideValue, g->d32(a + start));
        g->p32((a + slideValue) + 4, g->d32((a + start) + 4));
        g->p8(a + slideMoves, 0xFF);
    } else if (on_1 == cmdStopSlide) {
        g->p8(a + slideMoves, 0);
    } else if (on_1 == cmdNews) {
        g->showNews(a);
    } else if (on_1 == cmdSetMore) {
        g->p32(a + counterMore, g->d32(at + 6));
        g->p32((a + counterMore) + 4, g->d32(at + 10));
    } else if (on_1 == cmdMusic) {
        g->music(a);
    } else if (on_1 == cmdVideoGame) {
        g->p32(v + gameNow, a);
        g->p8(v + gameRuns, 0xFF);
        g->p32(regA0, a);
        g->p32(regBall, gameHelp);
        g->run(g->d32(a));
    } else if (on_1 == cmdSetCount) {
        g->setCount(a, g->d16(at + 6));
    } else if (on_1 == cmdRestartCount) {
        g->setCount(a, g->d16(a + counterStart));
    } else if (on_1 == cmdUnless) {
        if ((uint8_t(g->d8(a + goalDone) & mask) != 0) || (uint8_t(g->d8(a + goalOpen) & mask) == 0)) {
            g->p16(s + scriptAt, g->d16(at + 6));
        }
    } else if (on_1 == cmdShutHole) {
        g->holeEvent(a, 2, g->d32(at + 6));
    } else if (on_1 == cmdQuiet) {
    } else if (on_1 == cmdFreeBall) {
        g->freeBall(a);
    } else if (on_1 == cmdBalls) {
        g->addBalls(word);
    } else if (on_1 == cmdWait) {
        if ((a != 0) && (uint8_t(g->d8(a + goalOpen) & mask) == 0)) {
            a = 0;
        }
        g->p32(v + modeGoal, a);
        {
            int16_t t = g->s16(at + 6);
            if (t > 0) {
                g->p16(v + modeTime, g->frames(uint16_t(t)));
            } else if (t < 0) {
                g->p16(v + modeTime, uint16_t(t));
            }
        }
        g->p16(v + modeLate, g->d16(at + 8));
        g->p8(v + modeWaits, 0xFF);
    } else if (on_1 == cmdLoop) {
        {
            uint16_t n = g->d16(v + loopCount);
            if (n != 0) {
                g->p16(v + loopCount, uint16_t(n - 1));
                g->p16(s + scriptAt, word);
            }
        }
    } else if (on_1 == cmdOnLost) {
        g->p16(v + modeOver, word);
    } else if (on_1 == cmdLoopCount) {
        g->p16(v + loopCount, word);
    }
    return true;
}

// startMode starts the script of a mode, unless one runs. The goals that do
// not count then lose their lamps (2DA7Bh).
void Game::startMode(uint32_t s) {
    Game* const g = this;
    uint32_t v = g->vars();
    if (g->d8(v + modeRuns) != 0) {
        return;
    }
    g->p16(v + modeOver, 0);
    g->p8(v + multiball, 0);
    g->p16(s + scriptAt, 0);
    g->p32(v + modeScript, s);
    g->p16(v + modeTime, 0);
    g->p32(v + modeGoal, 0);
    g->p16(v + loopCount, 0);
    g->p8(v + modeWaits, 0);
    g->p8(v + modeRuns, 0xFF);
    g->p8(v + modeEnds, 0);
    g->p32(v + backAnimation, 0);
    g->p32(v + background, 0);
    {
        uint32_t goal = g->d32(v + openHead);
        for (; goal != 0; goal = g->d32(goal + goalNext)) {
            {
                uint32_t lamp = g->d32(goal + goalLamp);
                if ((uint8_t(g->d8(goal) & notInModes) != 0) && (lamp != 0)) {
                    g->off(lamp + lampOn, g->playerMask());
                }
            }
        }
    }
}

// holeEvent opens or shuts a hole, which something else does from the stack.
void Game::holeEvent(uint32_t hole, uint8_t shut, uint32_t target) {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(hole + holeFlags, uint8_t(uint8_t(g->d8(hole + holeFlags) & ~2) | shut));
    g->p32(hole + holeTarget, target);
    uint32_t top = g->d32(v + holeEvents) - 4;
    g->p32(top, hole);
    g->p32(v + holeEvents, top);
}

// freeBall takes the ball in a hole back to the plunger (2D60Ah).
void Game::freeBall(uint32_t hole) {
    Game* const g = this;
    uint32_t v = g->vars();
    g->off(hole + holeFlags, 2);
    g->p32(hole + holeTarget, 0);
    Ball b = Ball{g, uint32_t(g->d32(index(v + ballByID, int(g->d8(hole + port::holeBall)), 4)))};
    g->p32(regBall, b.a);
    b.p8(ballStuck, uint8_t(b.d8(ballStuck) & ~0x80));
    g->p8(hole + port::holeBall, 0);
    g->eraseBall(b);
    g->p16(v + ballCount, uint16_t(g->d16(v + ballCount) - 1));
    g->toPlunger(Ball{g, uint32_t(g->d32(regBall))});
    g->p16(v + ballsToCome, uint16_t(g->d16(v + ballsToCome) + 1));
}

// addBalls has more balls launched until there are so many (2D70Eh).
void Game::addBalls(uint16_t want) {
    Game* const g = this;
    constexpr int most = 13;
    uint32_t v = g->vars();
    if (want <= most) {
        for (;;) {
            uint16_t n = uint16_t(g->d16(v + ballCount) + g->d16(v + ballsToCome));
            if (n >= want) {
                break;
            }
            g->p16(v + ballsToCome, uint16_t(g->d16(v + ballsToCome) + 1));
            Ball b = Ball{g, uint32_t(g->d32(index(v + ballList, int(n), 4)))};
            g->p32(regBall, b.a);
            b.p8(ballGone, 0);
            b.p8(ballNew, 0xFF);
        }
    }
    g->p8(v + multiball, 0xFF);
}

// launch sends the ball at the plunger off, when the player wants it or, with
// more balls to come, at once (2F2AFh).
void Game::launch() {
    Game* const g = this;
    uint32_t v = g->vars();
    if (g->d8(v + relaunched) == 0) {
        if ((g->d16(v + ballsToCome) != 0) && (g->d8(v + launched) == 0)) {
            g->p16(v + ballCount, uint16_t(g->d16(v + ballCount) + 1));
            g->p16(v + ballsToCome, uint16_t(g->d16(v + ballsToCome) - 1));
            g->p8(v + relaunched, 0xFF);
            g->p8(v + launched, 0xFF);
            g->sound(launchEffect);
            return;
        }
        if (g->d8(v + launchKey) == 0) {
            return;
        }
        g->p8(v + launchKey, 0);
    }
    uint32_t lane = g->d32(v + plungerLane);
    uint8_t id = g->d8(lane);
    if (id == 0) {
        return;
    }
    g->p8(lane, 0);
    Ball b = Ball{g, uint32_t(g->d32(index(v + ballByID, int(id), 4)))};
    b.p16(ballSpeedY, int16_t(b.s16(ballSpeedY) - launchSpeed));
}

}  // namespace port
