// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// Of such a number of 12 decimal digits the high four bytes come first, but
// the bytes in each half are in the PC's order. The low two are not used.
Array<uint32_t, 6> decimalBytes = Array<uint32_t, 6>{{uint32_t(4), uint32_t(3), uint32_t(2), uint32_t(1), uint32_t(8), uint32_t(7)}};

// addDecimal adds the number that ends at from to the one that ends at to.
void Game::addDecimal(uint32_t to, uint32_t from) {
    Game* const g = this;
    uint8_t carry = uint8_t(0);
    for (const auto& i_ : decimalBytes) {
        uint32_t i = i_;
        uint8_t a = g->d8(to - i);
        uint8_t b = g->d8(from - i);
        uint8_t low = uint8_t(uint8_t(uint8_t(a & 15) + uint8_t(b & 15)) + carry);
        uint8_t high = uint8_t(uint8_t(a >> 4) + uint8_t(b >> 4));
        if (low > 9) {
            low -= 10;
            high++;
        }
        carry = 0;
        if (high > 9) {
            high -= 10;
            carry = 1;
        }
        g->p8(to - i, uint8_t(uint8_t(high << 4) | low));
    }
}

// subDecimal subtracts it and tells whether that went below zero.
bool Game::subDecimal(uint32_t to, uint32_t from) {
    Game* const g = this;
    uint8_t borrow = uint8_t(0);
    for (const auto& i_ : decimalBytes) {
        uint32_t i = i_;
        uint8_t a = g->d8(to - i);
        uint8_t b = g->d8(from - i);
        uint8_t low = uint8_t(uint8_t(uint8_t(a & 15) - uint8_t(b & 15)) - borrow);
        uint8_t high = uint8_t(uint8_t(a >> 4) - uint8_t(b >> 4));
        if (low > 9) {
            low += 10;
            high--;
        }
        borrow = 0;
        if (high > 9) {
            high += 10;
            borrow = 1;
        }
        g->p8(to - i, uint8_t(uint8_t(high << 4) | low));
    }
    return borrow != 0;
}

// record is that of the player whose turn it is.
uint32_t Game::record() {
    Game* const g = this;
    return g->d32(g->vars() + playerRecord);
}

// addScore gives the player the points that end at end (2FD11h).
void Game::addScore(uint32_t end) {
    Game* const g = this;
    g->p8(scoreMade, 0xFF);
    g->addDecimal(g->record() + 8, end);
}

// addPoints gives the points before end to the bonus, and those before them to
// the score (2FBBFh).
void Game::addPoints(uint32_t end) {
    Game* const g = this;
    g->p8(scoreMade, 0xFF);
    uint32_t to = g->record();
    g->addDecimal(to + 16, end);
    g->addDecimal(to + 8, end - 8);
}

// show queues a script (2FE8Eh).
void Game::show(uint32_t script) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t n = g->d16(v + port::showNext);
    uint32_t at = g->d32(v + showList) + uint32_t(4 * uint32_t(n));
    g->p32(at, script);
    g->p32(at + 4, 0);
    g->p16(v + port::showNext, uint16_t((uint16_t(n + 1)) & 63));
}

// showAny is show, unless there is none.
void Game::showAny(uint32_t script) {
    Game* const g = this;
    if (script != 0) {
        g->show(script);
    }
}

// effect plays or starts what the record at a is about, if anything (3007Ah).
void Game::effect(uint32_t a) {
    Game* const g = this;
    if (a == 0) {
        return;
    }
    const uint8_t on_1 = uint8_t(g->d8(a) & 7);
    if (on_1 == 2) {
        g->sound(a);
    } else if (on_1 == 4) {
        g->music(a);
    } else if (on_1 == 5) {
        g->moduleSound(a);
    }
}

}  // namespace port
