// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// resetBalls takes all balls back to the plunger (29AB3h).
void Game::resetBalls() {
    Game* const g = this;
    Ball b = Ball{g, uint32_t(g->vars() + allBalls)};
    for (int i_1 = 0; i_1 < mostBalls; i_1++) {
        g->toPlunger(b);
        b.p8(ballStuck, 0);
        b.p8(ballGone, 0);
        b.p8(ballNew, 0);
        b.a += ballSize;
    }
    g->p32(regBall, b.a);
}

// each calls f for the entries of a list that ends with 0.
void Game::each(uint32_t list, std::function<void(uint32_t)> f) {
    Game* const g = this;
    for (; g->d32(list) != 0; list += 4) {
        f(g->d32(list));
    }
}

// resetLamps puts the lamps out, but for a ball not those of groups that stay
// (29AF9h, 29BE1h).
void Game::resetLamps(bool newGame) {
    Game* const g = this;
    constexpr int stays = 4;
    uint32_t v = g->vars();
    uint32_t list = g->d32(v + lampGroups);
    g->p32(v + lampGroup, list);
    g->p16(v + lampNo, 0xFFFF);
    uint32_t no = uint32_t(0);
    g->each(list, [&](uint32_t group) {
        uint8_t flags = g->d8(group + groupFlags);
        g->p8(group + groupFlags, uint8_t(flags & 6));
        {
            uint32_t l = g->d32(group);
            for (; l != 0; l = g->d32(l + lampNext)) {
                if (newGame || (uint8_t(flags & stays) == 0)) {
                    if (uint8_t(g->d8(l + lampBlinks) & lampNotDrawn) == 0) {
                        g->switchLamp(l, false);
                    }
                    g->p8((v + lampSeen) + no, 0);
                    g->p8(l + lampOnToo, 0);
                }
                g->p8(l + lampLeft, 0);
                g->p8(l + lampRate, 0);
                g->p8(l + lampOn, 0);
                g->p8(l + lampLit, 0xFF);
                g->off(l + lampBlinks, 3);
                no++;
            }
        }
    });
    g->p32(v + blinkTop, (v + blinkTop) + 4);
    g->p32(v + groupTop, (v + groupTop) + 4);
}

// resetGoals closes the goals, but for some that are open from the start or
// that the player has opened (29ED6h, 29CE3h), and ends the scripts.
void Game::resetGoals(bool newGame) {
    Game* const g = this;
    constexpr int keepsOpen = 0x01;
    constexpr int keepsDone = 0x20;
    uint32_t v = g->vars();
    uint8_t bit = go::shl<uint8_t>(uint8_t(1), (uint8_t(g->d8(v + playerBit) & 7)));
    g->p32(v + openHead, 0);
    g->p32(v + openTail, 0);
    g->each(g->d32(v + allGoals), [&](uint32_t goal) {
        uint8_t flags = g->d8(goal);
        if (newGame || (uint8_t(flags & keepsDone) == 0)) {
            if (newGame) {
                g->p8(goal + goalDone, 0);
            } else {
                g->off(goal + goalDone, bit);
            }
        }
        if (newGame) {
            g->p8(goal + goalOpen, 0);
        } else if (uint8_t(flags & keepsOpen) == 0) {
            g->off(goal + goalOpen, bit);
        }
        if (uint8_t(flags & staysLit) != 0) {
            g->p8(goal + goalOpen, 0xFF);
        }
        bool open = uint8_t(g->d8(goal + goalOpen) & bit) != 0;
        if ((!newGame) || (!open)) {
            g->p32(goal + goalNext, 0);
        }
        if (!open) {
            g->off(goal, goalListed);
            return;
        }
        g->p16(goal + goalTime, forever);
        {
            uint32_t lamp = g->d32(goal + goalLamp);
            if (lamp != 0) {
                g->signal(lamp);
                g->p8(lamp + lampLit, 0xFF);
            }
        }
        g->set(goal, goalListed);
        {
            uint32_t last = g->d32(v + openTail);
            if (last != 0) {
                g->p32(last + goalNext, goal);
            } else {
                g->p32(v + openHead, goal);
            }
        }
        g->p32(v + openTail, goal);
    });
    g->resetScripts();
}

// resetScripts forgets scripts and modes (29E45h).
void Game::resetScripts() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p32(v + scriptNow, 0);
    g->p32(v + showList, showRing);
    g->p32(showRing, 0);
    g->p16(v + port::showNext, 0);
    g->p16(v + showNow, 0);
    g->p32(v + modeScript, 0);
    g->p16(v + modeTime, 0);
    g->p16((v + modeTime) + 2, 0);
    g->p32(v + modeGoal, 0);
    g->p16(v + modeLate, 0);
    g->p8(v + modeRuns, 0);
    g->p8(v + modeWaits, 0);
    g->p8(v + modeEnds, 0);
    g->p32(v + backAnimation, 0);
    g->p32(v + background, 0);
}

// resetCounters starts the counters again. For a ball, those that stay keep
// their count, and what that has added to their amount (29FFAh, 2A113h).
void Game::resetCounters(bool newGame) {
    Game* const g = this;
    constexpr int stays = 1;
    constexpr int staysCount = 8;
    uint32_t v = g->vars();
    uint32_t player = uint32_t(g->d16(v + playerBit));
    g->each(g->d32(v + countdowns), [&](uint32_t c) {
        uint8_t flags = g->d8(c);
        if (newGame) {
            flags = 0;
        }
        g->p32(c + counterMore, 0);
        g->p32((c + counterMore) + 4, 0);
        g->p16(c + raisedTime, 0);
        if (uint8_t(flags & stays) != 0) {
            {
                int16_t n = g->s16((c + counterAll) + uint32_t(2 * player));
                for (; n > 0; n--) {
                    g->addDecimal(c + counterStep, c + counterMore);
                }
            }
            return;
        }
        g->p32(c + counterSum, g->d32(c + counterFirst));
        g->p32((c + counterSum) + 4, g->d32((c + counterFirst) + 4));
        if (uint8_t(flags & staysCount) != 0) {
            return;
        }
        uint16_t n = g->d16(c + counterStart);
        uint32_t from = player;
        uint32_t to = player;
        if (newGame) {
            const uint32_t v_1 = 0;
            const uint32_t v_2 = 7;
            from = v_1;
            to = v_2;
        }
        {
            uint32_t p = from;
            for (; p <= to; p++) {
                g->p16((c + counterNow) + uint32_t(2 * p), n);
                g->p16((c + counterAll) + uint32_t(2 * p), n);
            }
        }
        {
            uint32_t step = c + counterSteps;
            for (; g->s16(step) >= 0; step += stepSize) {
                g->p8(step + stepDone, 0);
            }
        }
    });
    g->each(g->d32(v + pickLists), [&](uint32_t a0) { return g->freePicks(a0); });
}

// resetDisplay forgets what the display shows (2A30Eh).
void Game::resetDisplay() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->endProgram();
    g->p16(v + priority, 0);
    g->p8(v + waiting, 0);
    g->p16(v + loopsLeft, 0);
    g->p32(v + background, 0);
    g->p32(v + backAnimation, 0);
    g->p32(v + displayAll, displayRing);
    g->p32(displayRing, 0);
    g->p16(v + displayIn, 0);
    g->p16(v + displayAt, 0);
    g->clearDisplay();
}

// resetTargets brings the drop targets up and empties the stacks (2A39Ah,
// 2A421h).
void Game::resetTargets(bool newGame) {
    Game* const g = this;
    constexpr int surfaces = 0xC0;
    uint32_t v = g->vars();
    uint32_t list = g->d32(v + triggers1);
    for (int i_1 = 0; i_1 < surfaces; i_1++) {
        uint32_t t = g->d32(list);
        list += 4;
        if (((t != 0) && (g->d16(t) == triggerDrop)) && (newGame || (uint8_t(g->d8(t + 4) & 1) == 0))) {
            g->p8(t + dropDown, 0);
            g->setDrop(t, 0);
        }
    }
    g->p32(regBall, list);
    g->p32(v + raiseTop, raiseBottom);
    g->p32(v + redrawTop, redrawBottom);
    g->p32(v + holeEvents, holesBottom);
}

// setupRoutines are those of this file, as the original's code calls them.
std::vector<Routine> Game::setupRoutines() {
    Game* const g = this;
    const auto with = [=](std::function<void(bool)> f, bool newGame) -> std::function<void()> { return [=]() { f(newGame); }; };
    return std::vector<Routine>{Routine{uint32_t(0x29AB3), go::text("resetBalls"), [=]() { return g->resetBalls(); }, {}, {}}, Routine{uint32_t(0x29AF9), go::text("resetLamps (game)"), with([=](bool a0) { return g->resetLamps(a0); }, true), {}, {}}, Routine{uint32_t(0x29BE1), go::text("resetLamps (ball)"), with([=](bool a0) { return g->resetLamps(a0); }, false), {}, {}}, Routine{uint32_t(0x29CE3), go::text("resetGoals (ball)"), with([=](bool a0) { return g->resetGoals(a0); }, false), {}, {}}, Routine{uint32_t(0x29ED6), go::text("resetGoals (game)"), with([=](bool a0) { return g->resetGoals(a0); }, true), {}, {}}, Routine{uint32_t(0x29FFA), go::text("resetCounters (game)"), with([=](bool a0) { return g->resetCounters(a0); }, true), {}, {}}, Routine{uint32_t(0x2A113), go::text("resetCounters (ball)"), with([=](bool a0) { return g->resetCounters(a0); }, false), {}, {}}, Routine{uint32_t(0x2A30E), go::text("resetDisplay"), [=]() { return g->resetDisplay(); }, {}, {}}, Routine{uint32_t(0x2A39A), go::text("resetTargets (game)"), with([=](bool a0) { return g->resetTargets(a0); }, true), {}, {}}, Routine{uint32_t(0x2A421), go::text("resetTargets (ball)"), with([=](bool a0) { return g->resetTargets(a0); }, false), {}, {}}};
}

}  // namespace port
