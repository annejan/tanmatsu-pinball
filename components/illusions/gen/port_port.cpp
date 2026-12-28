// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// Routines lists all of them.
std::vector<Routine> Game::Routines() {
    Game* const g = this;
    const auto of = [=](std::function<void(Ball)> f) -> std::function<void()> { return [=]() { f(Ball{g, uint32_t(g->d32(regBall))}); }; };
    std::vector<Routine> list = std::vector<Routine>{Routine{uint32_t(0x0A323), go::text("playTable"), [=]() { g->playTable(g->c->AL()); }, {}, true}, Routine{uint32_t(0x1023E), go::text("moveBalls"), [=]() { return g->moveBalls(); }, {}, {}}, Routine{uint32_t(0x104A5), go::text("flipperSounds"), [=]() { return g->flipperSounds(); }, {}, {}}, Routine{uint32_t(0x10540), go::text("touch"), of([=](Ball b) { g->c->SF = !g->touch(b); }), [=](CPU* c) -> bool { return c->SF; }, {}}, Routine{uint32_t(0x12C20), go::text("bounce"), of([=](Ball a0) { return g->bounce(a0); }), {}, {}}, Routine{uint32_t(0x133BF), go::text("step"), [=]() { return g->step(); }, {}, {}}, Routine{uint32_t(0x144AD), go::text("controls"), [=]() { return g->controls(); }, {}, {}}, Routine{uint32_t(0x2A4F8), go::text("attract"), [=]() { return g->attract(); }, {}, true}, Routine{uint32_t(0x2A976), go::text("setup"), [=]() { return g->setup(); }, {}, true}, Routine{uint32_t(0x2AA90), go::text("names"), [=]() { return g->names(); }, {}, true}, Routine{uint32_t(0x2B1DC), go::text("serve"), [=]() { return g->serve(); }, {}, true}, Routine{uint32_t(0x2B716), go::text("tilt"), [=]() { return g->tilt(); }, {}, true}, Routine{uint32_t(0x2B76E), go::text("play"), [=]() { return g->play(); }, {}, true}, Routine{uint32_t(0x2BAD5), go::text("relaunch"), [=]() { return g->relaunch(); }, {}, true}, Routine{uint32_t(0x2BB3E), go::text("again"), [=]() { return g->again(); }, {}, true}, Routine{uint32_t(0x2BBC6), go::text("bonus"), [=]() { return g->bonus(); }, {}, true}, Routine{uint32_t(0x2C1DA), go::text("zones"), [=]() { return g->zones(); }, {}, {}}, Routine{uint32_t(0x2C7FC), go::text("triggers"), [=]() { return g->triggers(); }, {}, {}}, Routine{uint32_t(0x2CB69), go::text("countDown"), [=]() { return g->countDown(); }, {}, {}}, Routine{uint32_t(0x2CBCF), go::text("waitTimers"), [=]() { return g->waitTimers(); }, {}, {}}, Routine{uint32_t(0x2ECCE), go::text("blink"), [=]() { g->blink(g->d32(regA2), g->d16(regD0)); }, {}, {}}, Routine{uint32_t(0x2ED20), go::text("blinkLamps"), [=]() { return g->blinkLamps(); }, {}, {}}, Routine{uint32_t(0x2CD3C), go::text("mode"), [=]() { return g->mode(); }, {}, {}}, Routine{uint32_t(0x2D080), go::text("scripts"), [=]() { return g->scripts(); }, {}, {}}, Routine{uint32_t(0x2D916), go::text("reach"), [=]() { g->reach(g->d32(regA2)); }, {}, {}}, Routine{uint32_t(0x2E8CD), go::text("openGoals"), [=]() { return g->openGoals(); }, {}, {}}, Routine{uint32_t(0x2EAC9), go::text("slides"), [=]() { return g->slides(); }, {}, {}}, Routine{uint32_t(0x2EDD8), go::text("blinkGroups"), [=]() { return g->blinkGroups(); }, {}, {}}, Routine{uint32_t(0x2F2AF), go::text("launch"), [=]() { return g->launch(); }, {}, {}}, Routine{uint32_t(0x2FBBF), go::text("addPoints"), [=]() { g->addPoints(g->d32(regA3)); }, {}, {}}, Routine{uint32_t(0x2FD11), go::text("addScore"), [=]() { g->addScore(g->d32(regA3)); }, {}, {}}, Routine{uint32_t(0x2FE8E), go::text("show"), [=]() { g->show(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x3007A), go::text("effect"), [=]() { g->effect(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x29A5A), go::text("toPlunger"), [=]() { g->toPlunger(Ball{g, uint32_t(g->d32(0x10))}); }, {}, {}}};
    list = go::appendAll(list, g->textRoutines());
    list = go::appendAll(list, g->displayRoutines());
    list = go::appendAll(list, g->drawRoutines());
    list = go::appendAll(list, g->setupRoutines());
    return go::appendAll(list, g->soundRoutines());
}

uint32_t index(uint32_t a, int i, int size) {
    return a + uint32_t(int32_t(i * size));
}

// vars is where the variables of a table are.
uint32_t Game::vars() {
    Game* const g = this;
    return g->d32(regVars);
}

}  // namespace port
