// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// frames is how many frames some seconds are.
uint16_t Game::frames(uint16_t seconds) {
    Game* const g = this;
    return uint16_t(seconds * g->d16(g->vars() + secondTicks));
}

void Game::set(uint32_t a, uint8_t bits) {
    Game* const g = this;
    g->p8(a, uint8_t(g->d8(a) | bits));
}

void Game::off(uint32_t a, uint8_t bits) {
    Game* const g = this;
    g->p8(a, uint8_t(g->d8(a) & ~bits));
}

// lampless tells whether a goal keeps its lamp off for now.
bool Game::lampless(uint32_t goal) {
    Game* const g = this;
    return (g->d32(g->vars() + modeScript) != 0) && (uint8_t(g->d8(goal) & notInModes) != 0);
}

// darkenGoal puts the lamp of a goal out (2E82Fh).
void Game::darkenGoal(uint32_t goal) {
    Game* const g = this;
    {
        uint32_t lamp = g->d32(goal + goalLamp);
        if (lamp != 0) {
            g->darken(lamp);
            g->off(lamp + lampBlinks, 1);
        }
    }
}

// open opens a goal for some frames.
void Game::open(uint32_t goal, uint16_t frames) {
    Game* const g = this;
    g->p16(goal + goalTime, frames);
    bool listed = uint8_t(g->d8(goal) & goalListed) != 0;
    g->set(goal, goalListed);
    if (listed) {
        return;
    }
    uint32_t v = g->vars();
    g->p32(goal + goalNext, 0);
    {
        uint32_t last = g->d32(v + openTail);
        if (last != 0) {
            g->p32(last + goalNext, goal);
        } else {
            g->p32(v + openHead, goal);
        }
    }
    g->p32(v + openTail, goal);
}

// announce lights the lamp of a goal that opens, and the rest.
void Game::announce(uint32_t goal) {
    Game* const g = this;
    {
        uint32_t lamp = g->d32(goal + goalLamp);
        if ((lamp != 0) && (!g->lampless(goal))) {
            g->signal(lamp);
        }
    }
    g->effect(g->d32(goal + goalOpened));
    g->showNews(g->d32(goal + goalNews));
}

// openGoals counts the time of the open goals and closes them (2E8CDh).
void Game::openGoals() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint8_t mask = g->playerMask();
    uint32_t prev = uint32_t(0);
    {
        uint32_t goal = g->d32(v + openHead);
        while (goal != 0) {
            uint32_t next = g->d32(goal + goalNext);
            int16_t left = g->s16(goal + goalTime);
            if ((uint8_t(g->d8(goal + goalOpen) & mask) == 0) || (left == 0)) {
                g->off(goal + goalOpen, mask);
                g->p16(goal + goalTime, 0);
                g->darkenGoal(goal);
                g->off(goal, goalListed);
                g->p32(goal + goalNext, 0);
                if (prev != 0) {
                    g->p32(prev + goalNext, next);
                } else {
                    g->p32(v + openHead, next);
                }
                if (next == 0) {
                    g->p32(v + openTail, prev);
                }
                goal = next;
                continue;
            }
            bool last = false;
            if (left > 0) {
                left--;
                g->p16(goal + goalTime, uint16_t(left));
                last = uint16_t(left) <= g->d16(v + secondTicks);
            }
            if (g->lampless(goal)) {
            } else if (last) {
                g->darkenGoal(goal);
            } else if (uint8_t(g->d8(goal + goalDone) & mask) == 0) {
                {
                    uint32_t lamp = g->d32(goal + goalLamp);
                    if (lamp != 0) {
                        g->set(lamp + lampOn, mask);
                        g->set(lamp + lampBlinks, 2);
                        g->p8(lamp + lampRate, slowBlink);
                    }
                }
            }
            const uint32_t v_1 = goal;
            const uint32_t v_2 = next;
            prev = v_1;
            goal = v_2;
        }
    }
}

// reach is called when what a goal is for happens (2D916h).
void Game::reach(uint32_t goal) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint8_t mask = g->playerMask();
    if ((uint8_t(g->d8(goal + goalDone) & mask) != 0) || (uint8_t(g->d8(goal + goalOpen) & mask) == 0)) {
        return;
    }
    g->off(goal + goalOpen, mask);
    g->addPoints(goal + goalPoints);
    if (uint8_t(g->d8(goal) & staysOpen) != 0) {
        g->set(goal + goalOpen, mask);
    } else {
        g->darkenGoal(goal);
    }
    g->showNews(g->d32(goal + goalText));
    {
        uint32_t lamp = g->d32(goal + goalOther);
        if (lamp != 0) {
            g->set(lamp + lampOnToo, mask);
        }
    }
    g->effect(g->d32(goal + goalEffect));
    uint32_t rec = g->record();
    uint32_t arg = g->d32(goal + goalArg);
    const uint16_t on_1 = g->d16(goal + goalKind);
    if (on_1 == giveBall) {
        {
            uint32_t lamp = g->d32(g->d32(v + againLamp));
            if (lamp != 0) {
                g->p8(lamp + lampOnToo, 0xFF);
            }
        }
        g->p8(rec + extraBalls, uint8_t(g->d8(rec + extraBalls) + 1));
    } else if (on_1 == holdBonus) {
        if (arg != 0) {
            g->p8(arg, 0xFF);
        }
        {
            uint32_t lamp = g->d32(goal + goalOther);
            if (lamp != 0) {
                g->set(lamp + lampOn, mask);
            }
        }
        g->p8(rec + bonusHeld, 0xFF);
    } else if (on_1 == collectBonus) {
        g->addScore(rec + bonusEnd);
    } else if (on_1 == multiplyBonus) {
        g->p16(rec + bonusTimes, uint16_t(arg));
    } else if (on_1 == port::countUp) {
        g->countUp(goal, arg);
    } else if (on_1 == giveAmount) {
        g->addScore(arg + counterStep);
    } else if (on_1 == keepBonus) {
        g->p8(rec + bonusKept, 0xFF);
    } else if (on_1 == doubleScore) {
        g->addScore(rec + 8);
    } else if (on_1 == port::giveEach) {
        g->giveEach(arg, g->d16(goal + goalArg2));
    } else if (on_1 == raiseAmount) {
        g->raise(arg);
    } else if (on_1 == doubleBonus) {
        g->addDecimal(rec + bonusEnd, rec + bonusEnd);
        g->p8(scoreMade, 0xFF);
    } else if (on_1 == giveRaised) {
        g->addScore(arg + counterMore);
    } else if (on_1 == addAmount) {
        g->addDecimal(arg + counterMore, goal + goalAmount);
    } else if (on_1 == countAndGive) {
        g->raise(arg);
        g->addScore(g->d32(g->countUp(goal, arg) + goalArg) + counterStep);
    } else if (on_1 == runScript) {
        g->show(arg);
    } else if (on_1 == raiseAndCount) {
        g->raise(arg);
        g->countUp(goal, arg);
    } else if (on_1 == giveTimed) {
        g->p32(arg + slideFrom, g->d32(arg + slideValue));
        g->p32((arg + slideFrom) + 4, g->d32((arg + slideValue) + 4));
        g->addScore((arg + slideValue) + 8);
    } else if (on_1 == restartTime) {
        g->p16(arg + raisedTime, g->frames(g->d16(goal + goalArg2)));
    } else if (on_1 == port::count) {
        g->count(goal, arg);
    } else if (on_1 == port::showCount) {
        g->showCount(arg);
    } else if (on_1 == moreTime) {
        {
            int16_t left = g->s16(v + modeTime);
            if ((g->d8(v + modeWaits) != 0) && (left >= 0)) {
                g->p16(v + modeTime, go::min<uint16_t>(g->frames(g->d16(goal + goalArg)), g->frames(g->d16((goal + goalArg) + 2))));
            }
        }
    } else if (on_1 == port::countDown) {
        uint32_t p = uint32_t(g->player()) * 2;
        {
            uint16_t n = g->d16((arg + counterAll) + p);
            if (n != 0) {
                g->p16((arg + counterAll) + p, uint16_t(n - 1));
                g->p16((arg + counterNow) + p, uint16_t(g->d16((arg + counterNow) + p) - 1));
            }
        }
    } else if (on_1 == takeAmount) {
        g->subDecimal(arg + counterMore, goal + goalAmount);
    } else if (on_1 == port::pickOne) {
        g->pickOne(arg);
    } else if (on_1 == addOther) {
        g->addDecimal(arg + counterMore, g->d32(goal + goalArg2) + 8);
    }
}

int16_t Game::player() {
    Game* const g = this;
    return g->s16(g->vars() + playerBit);
}

// raise adds the counter's step to its amount, up to the limit (2E13Dh).
void Game::raise(uint32_t c) {
    Game* const g = this;
    constexpr int limit = 0x40;
    g->addDecimal(c + counterStep, c + counterMore);
    {
        uint32_t high = g->d32(c + limit);
        if (((int32_t(high) >= 0) && (g->d32((c + limit) - 8) >= high)) && (g->d32((c + limit) - 4) >= g->d32((c + limit) + 4))) {
            g->p32((c + limit) - 8, high);
            g->p32((c + limit) - 4, g->d32((c + limit) + 4));
        }
    }
}

// count counts one more and returns the step that is reached with it, or 0,
// and the record that the original used last (2E08Ch).
std::tuple<uint32_t, uint32_t> Game::count(uint32_t goal, uint32_t c) {
    Game* const g = this;
    uint32_t step{};
    uint32_t used{};
    uint32_t p = uint32_t(int32_t(g->player()) * 2);
    uint16_t n = g->d16((c + counterAll) + p);
    uint16_t most = g->d16(c + counterMax);
    if ((most != 0) && (n == most)) {
        return {uint32_t(0), uint32_t(goal)};
    }
    n++;
    g->p16((c + counterAll) + p, n);
    g->p16((c + counterNow) + p, uint16_t(g->d16((c + counterNow) + p) + 1));
    {
        uint32_t script = g->d32(c + counterFull);
        if (((most != 0) && (n >= most)) && (script != 0)) {
            g->show(script);
            goal = c;
        }
    }
    return g->nextStep(goal, c);
}

// countUp counts and runs the script of the step (2DCA1h).
uint32_t Game::countUp(uint32_t goal, uint32_t c) {
    Game* const g = this;
    uint32_t used{};
    const auto r_1 = g->count(goal, c);
    uint32_t step = std::get<0>(r_1);
    used = std::get<1>(r_1);
    if (step != 0) {
        if (uint8_t(g->d8(c) & stepOnce) != 0) {
            g->set(step + stepDone, g->playerMask());
        }
        g->show(g->d32(step + stepScript));
    }
    return used;
}

// nextStep looks for the step for the count. Steps that the player had count
// by themselves (2DD8Ah).
std::tuple<uint32_t, uint32_t> Game::nextStep(uint32_t used, uint32_t c) {
    Game* const g = this;
    uint8_t mask = g->playerMask();
    uint32_t now = (c + counterNow) + uint32_t(int32_t(g->player()) * 2);
    bool lamps = uint8_t(g->d8(c) & stepLamps) != 0;
    for (;;) {
        uint16_t n = g->d16(now);
        bool left = false;
        uint32_t step = c + counterSteps;
        while (g->s16(step) >= 0) {
            bool done = uint8_t(g->d8(step + stepDone) & mask) != 0;
            left = left || (!done);
            uint16_t at = g->d16(step);
            uint32_t lamp = uint32_t(0);
            if (lamps) {
                lamp = g->d32(step + stepLamp);
            }
            if (n < at) {
                return {uint32_t(0), uint32_t(used)};
            } else if (n > at) {
                if (lamp != 0) {
                    g->darken(lamp);
                    used = lamp;
                }
                step += stepSize;
            } else if (!done) {
                if (lamp != 0) {
                    g->signal(lamp);
                    used = lamp;
                }
                return {uint32_t(step), uint32_t(used)};
            } else {
                n++;
                g->p16(now, uint16_t(g->d16(now) + 1));
            }
        }
        if (g->d16(step) != stepsWrap) {
            return {uint32_t(0), uint32_t(used)};
        }
        g->p16(now, uint16_t(g->d16(now) - g->d16(step + 2)));
        if (left) {
            continue;
        }
        {
            uint32_t script = g->d32(c + counterAgain);
            if (script != 0) {
                g->show(script);
                used = c;
            }
        }
        g->resetCounter(c);
        {
            step = c + counterSteps;
            for (; g->s16(step) >= 0; step += stepSize) {
                g->off(step + stepDone, mask);
            }
        }
        return {uint32_t(0), uint32_t(used)};
    }
}

// resetCounter puts a counter back to its start, but not the steps.
void Game::resetCounter(uint32_t c) {
    Game* const g = this;
    g->resetAmount(c);
    g->setCount(c, g->d16(c + counterStart));
    g->p32(c + counterMore, 0);
    g->p32((c + counterMore) + 4, 0);
}

void Game::resetAmount(uint32_t c) {
    Game* const g = this;
    g->p32(c + counterSum, g->d32(c + counterFirst));
    g->p32((c + counterSum) + 4, g->d32((c + counterFirst) + 4));
}

void Game::setCount(uint32_t c, uint16_t n) {
    Game* const g = this;
    uint32_t p = uint32_t(int32_t(g->player()) * 2);
    g->p16((c + counterAll) + p, n);
    g->p16((c + counterNow) + p, n);
}

// showCount runs the script of the step that the counter is at (2E5B7h).
void Game::showCount(uint32_t c) {
    Game* const g = this;
    uint16_t n = g->d16((c + counterNow) + uint32_t(int32_t(g->player()) * 2));
    uint32_t step = c + counterSteps;
    while ((g->s16(step) >= 0) && (n > g->d16(step))) {
        step += stepSize;
    }
    if ((g->s16(step) < 0) || (n != g->d16(step))) {
        return;
    }
    if (uint8_t(g->d8(c) & stepOnce) != 0) {
        g->set(step + stepDone, g->playerMask());
    }
    {
        uint32_t lamp = g->d32(step + stepLamp);
        if ((uint8_t(g->d8(c) & stepLamps) != 0) && (lamp != 0)) {
            g->darken(lamp);
        }
    }
    g->show(g->d32(step + stepScript));
}

// giveEach gives the counter's amount for each of the last most counts
// (2E6EAh). It takes only the last ones off the counter: of more, all stay.
void Game::giveEach(uint32_t c, uint16_t most) {
    Game* const g = this;
    uint32_t all = (c + counterAll) + uint32_t(int32_t(g->player()) * 2);
    {
        uint16_t n = g->d16(all);
        if (int16_t(uint16_t(n - most)) < 0) {
            most = n;
            g->p16(all, 0);
        }
    }
    if (int16_t(uint16_t(most - 1)) < 0) {
        return;
    }
    for (uint16_t i_1 = 0, n_2 = most; i_1 < n_2; i_1++) {
        g->addScore(c + counterStep);
    }
}

// pickOne runs one of the scripts of a list by chance (2E51Dh). Each has its
// flags, the number up to which it is taken, and the script. Those that can be
// taken once are free again with the next ball. On The Vikings that is all of
// them, and the original hangs when a ball takes them all and one more; here
// they are free again then too.
void Game::pickOne(uint32_t list) {
    Game* const g = this;
    constexpr int once = 1;
    constexpr int was = 2;
    constexpr int again = 0x5D;
    {
        uint16_t n = g->d16(randomNumber);
        int tries = 0;
        for (;; [&] { const uint16_t v_1 = uint16_t(n + again); const int v_2 = tries + 1; n = v_1; tries = v_2; }()) {
            n &= 0xFF;
            if (tries == 0x100) {
                g->freePicks(list);
            }
            uint32_t e = list;
            while (n >= g->d16(e + 2)) {
                e += 8;
            }
            uint8_t flags = g->d8(e);
            if (uint8_t(flags & once) != 0) {
                g->p8(e, uint8_t(flags | was));
                if (uint8_t(flags & was) != 0) {
                    continue;
                }
            }
            g->show(g->d32(e + 4));
            return;
        }
    }
}

// slides moves the values that change by themselves (2EAC9h).
void Game::slides() {
    Game* const g = this;
    {
        uint32_t p = g->d32(g->vars() + slideList);
        for (; g->d32(p) != 0; p += 4) {
            uint32_t s = g->d32(p);
            if (g->d8(s + slideMoves) == 0) {
                continue;
            }
            uint32_t at = s + slideValue;
            uint32_t end = s + slideEnd;
            uint32_t high = g->d32(end);
            uint32_t low = g->d32(end + 4);
            if (uint8_t(g->d8(s + slideDown) & 1) == 0) {
                g->addDecimal(at + 8, s + slideStep);
                if ((g->d32(at) < high) || (g->d32(at + 4) < low)) {
                    continue;
                }
            } else if ((!g->subDecimal(at + 8, s + slideStep)) && ((g->d32(at) > high) || (g->d32(at + 4) > low))) {
                continue;
            }
            g->p32(at, high);
            g->p32(at + 4, low);
            g->p8(s + slideMoves, 0);
        }
    }
}

// freePicks lets pickOne take all of a list's scripts again.
void Game::freePicks(uint32_t list) {
    Game* const g = this;
    constexpr int last = 0x100;
    {
        g->off(list, 2);
        for (; g->d16(list + 2) < last; g->off(list, 2)) {
            list += 8;
        }
    }
}

}  // namespace port
