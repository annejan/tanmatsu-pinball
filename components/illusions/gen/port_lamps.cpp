// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// blink lets a lamp blink for some frames, unless it does already (2ECCEh).
void Game::blink(uint32_t lamp, uint16_t frames) {
    Game* const g = this;
    uint8_t flags = g->d8(lamp + lampBlinks);
    g->p8(lamp + lampBlinks, uint8_t(flags | 1));
    if (uint8_t(flags & 1) != 0) {
        return;
    }
    uint32_t v = g->vars();
    uint32_t top = g->d32(v + blinkTop);
    g->p16(top, frames);
    g->p32(top + 2, lamp);
    g->p32(v + blinkTop, top + blinkSize);
}

// blinkLamps goes on with it, one lamp after the other (2ED20h).
void Game::blinkLamps() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t lamp = g->d32(v + blinkLamp);
    if (lamp == 0) {
        {
            uint32_t top = g->d32(v + blinkTop) - blinkSize;
            if (top != (blinkBottom - blinkSize)) {
                g->p32(v + blinkLamp, g->d32(top + 2));
                g->p16(v + blinkCount, g->d16(top));
                g->p32(v + blinkTop, top);
            }
        }
        return;
    }
    uint16_t n = g->d16(v + blinkCount);
    if (n == 0) {
        g->p32(v + blinkLamp, 0);
        g->p8(lamp + lampBlinks, uint8_t(g->d8(lamp + lampBlinks) & ~1));
        return;
    }
    uint8_t lit = uint8_t(255);
    if (uint16_t(n & 2) != 0) {
        lit = 0;
    }
    g->p8(lamp + lampLit, lit);
    g->p16(v + blinkCount, uint16_t(n - 1));
}

// light switches the player's bit of a lamp on and tells whether it was.
bool Game::light(uint32_t lamp) {
    Game* const g = this;
    uint8_t bit = g->playerMask();
    uint8_t was = g->d8(lamp + lampOn);
    g->p8(lamp + lampOn, uint8_t(was | bit));
    return uint8_t(was & bit) != 0;
}

// blinkGroups does what blinkLamps does for lamps that blink together. They go
// out in the end (2EDD8h).
void Game::blinkGroups() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t group = g->d32(v + groupBlink);
    if (group == 0) {
        {
            uint32_t top = g->d32(v + groupTop) - blinkSize;
            if (top != (groupBottom - blinkSize)) {
                g->p32(v + groupBlink, g->d32(top + 2));
                g->p16(v + groupCount, g->d16(top));
                g->p32(v + groupTop, top);
            }
        }
        return;
    }
    uint16_t n = g->d16(v + groupCount);
    if (n == 0) {
        constexpr int blinking = 0x04;
        g->p32(v + groupBlink, 0);
        g->p8(group + blinking, uint8_t(g->d8(group + blinking) & ~1));
        uint8_t mask = g->playerMask();
        {
            uint32_t l = g->d32(group);
            for (; l != 0; l = g->d32(l + lampNext)) {
                g->p8(l + lampOn, uint8_t(g->d8(l + lampOn) & ~mask));
                g->p8(l + lampOnToo, uint8_t(g->d8(l + lampOnToo) & ~mask));
                g->p8(l + lampBlinks, uint8_t(g->d8(l + lampBlinks) & ~1));
            }
        }
        return;
    }
    uint8_t lit = uint8_t(255);
    if (uint16_t(n & 2) != 0) {
        lit = 0;
    }
    {
        uint32_t l = g->d32(group);
        for (; l != 0; l = g->d32(l + lampNext)) {
            g->p8(l + lampLit, lit);
        }
    }
    g->p16(v + groupCount, uint16_t(n - 1));
}

// signal lets a lamp blink until darken puts it out.
void Game::signal(uint32_t lamp) {
    Game* const g = this;
    g->p8(lamp + lampOn, uint8_t(g->d8(lamp + lampOn) | g->playerMask()));
    g->p8(lamp + lampBlinks, uint8_t(g->d8(lamp + lampBlinks) | 2));
    g->p8(lamp + lampLeft, 0);
    g->p8(lamp + lampRate, slowBlink);
}

void Game::darken(uint32_t lamp) {
    Game* const g = this;
    g->p8(lamp + lampOn, uint8_t(g->d8(lamp + lampOn) & ~g->playerMask()));
    g->p8(lamp + lampBlinks, uint8_t(g->d8(lamp + lampBlinks) & ~2));
    g->p8(lamp + lampLit, 0xFF);
    g->p8(lamp + lampLeft, 0);
    g->p8(lamp + lampRate, 0);
}

// playerMask is the bit of the player whose turn it is.
uint8_t Game::playerMask() {
    Game* const g = this;
    return g->d8(g->vars() + port::playerMask);
}

// switchLamp has a lamp drawn, lit or dark (28FBAh, 28FF8h).
void Game::switchLamp(uint32_t lamp, bool lit) {
    Game* const g = this;
    uint32_t no = uint32_t(g->d16(lamp + lampNumber));
    if (uint8_t(g->d8(lamp + lampBlinks) & lampLarge) != 0) {
        {
            no *= 2;
            if (lit) {
                no--;
            }
        }
        g->drawPicture(no, g->d32(lamp + lampX), g->d32(lamp + lampY));
        return;
    }
    uint8_t value = uint8_t(0);
    if (lit) {
        value = 0xFF;
    }
    g->p8(uint32_t(lampWanted + no), value);
}

// lamps switches lamps on and off, from group to group: a frame looks at 32
// and the rest of a group, and changes up to 8 (2EF7Ah).
void Game::lamps() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t player = uint16_t(g->d16(v + playerBit) & 31);
    uint32_t list = g->d32(v + lampGroup);
    uint16_t no = g->d16(v + lampNo);
    constexpr int lamps = 32;
    int changes = 8;
    int seen = 0;
    for (;;) {
        g->p16(v + lampNo, no);
        if (seen > lamps) {
            break;
        }
        uint32_t group = g->d32(list);
        if (group == 0) {
            const uint32_t v_1 = g->d32(v + lampGroups);
            const uint16_t v_2 = 0xFFFF;
            list = v_1;
            no = v_2;
            g->p16(v + lampNo, no);
            {
                group = g->d32(list);
                if (group == 0) {
                    break;
                }
            }
        }
        g->p32(regBall, group);
        bool all = true;
        {
            uint32_t lamp = g->d32(group + groupLamps);
            for (; lamp != 0; lamp = g->d32(lamp + lampNext)) {
                no++;
                if (uint8_t(g->d8(lamp + lampBlinks) & 2) != 0) {
                    all = false;
                    uint8_t left = uint8_t(g->d8(lamp + lampLeft) - 1);
                    if (int8_t(left) < 0) {
                        g->p8(lamp + lampLit, uint8_t(~g->d8(lamp + lampLit)));
                        left = g->d8(lamp + lampRate);
                    }
                    g->p8(lamp + lampLeft, left);
                }
                bool on = (g->d8(lamp + lampLit) != 0) && (uint8_t((go::shr<uint8_t>((uint8_t(g->d8(lamp + lampOn) | g->d8(lamp + lampOnToo))), player)) & 1) != 0);
                all = all && on;
                uint32_t at = index(v + lampSeen, int(int16_t(no)), 1);
                if (on != (g->d8(at) != 0)) {
                    if (on) {
                        g->p8(at, 0xFF);
                    } else {
                        g->p8(at, 0);
                    }
                    if (uint8_t(g->d8(lamp + lampBlinks) & lampNotDrawn) == 0) {
                        g->switchLamp(lamp, on);
                    }
                    {
                        changes--;
                        if (changes == 0) {
                            goto groups_end;
                        }
                    }
                }
                seen++;
            }
        }
        list += 4;
        {
            uint8_t flags = g->d8(group + groupFlags);
            if (all && (uint8_t(flags & 2) == 0)) {
                g->p8(group + groupFlags, uint8_t(flags | 1));
                if (uint8_t(flags & 1) == 0) {
                    g->showAny(g->d32(group + groupReward));
                    g->blinkGroup(group);
                }
            }
        }
    }
    groups_end:;
    g->p32(v + lampGroup, list);
    g->moveLamps();
}

// blinkGroup lets the lamps of a group blink together (2EF17h).
void Game::blinkGroup(uint32_t group) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t top = g->d32(v + groupTop);
    g->p16(top, groupFrames);
    g->p32(top + 2, group);
    g->p32(v + groupTop, top + blinkSize);
    {
        uint32_t l = g->d32(group);
        for (; l != 0; l = g->d32(l + lampNext)) {
            g->p8(l + lampBlinks, uint8_t(g->d8(l + lampBlinks) | 1));
        }
    }
}

// moveLamps moves the lit lamps of some groups on by one when a flipper is
// used.
void Game::moveLamps() {
    Game* const g = this;
    uint32_t v = g->vars();
    if (uint8_t(g->d8(v + moveLeft) | g->d8(v + moveRight)) == 0) {
        g->p8(v + lampsMoved, 0);
        return;
    }
    if (g->d8(v + lampsMoved) != 0) {
        return;
    }
    g->p8(v + lampsMoved, 0xFF);
    {
        uint32_t at = g->d32(v + lampGroups) - 4;
        for (; g->d32(at) != 0; at -= 4) {
            uint32_t lamp = g->d32(g->d32(at));
            uint8_t first = g->d8(lamp);
            {
                uint32_t next = g->d32(lamp + lampNext);
                for (; next != 0; next = g->d32(lamp + lampNext)) {
                    g->p8(lamp, g->d8(next));
                    lamp = next;
                }
            }
            g->p8(lamp, first);
        }
    }
}

}  // namespace port
