// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// gamePicture finds the dots of a game's picture; the first is 1. These have
// no header.
Slice<uint8_t> Game::gamePicture(uint32_t n) {
    Game* const g = this;
    uint32_t file = g->layer(gamePictures);
    return g->c->Mem.from(file + g->c->R32(file + uint32_t(4 * n)));
}

// putPicture draws one of w by h dots on the display. The original does not
// check the lines. Where it may be clear, dots of colour 0 are, and it may lie
// over the sides.
void Game::putPicture(Slice<uint8_t> dots, int x, int y, int w, int h, bool clear) {
    Game* const g = this;
    Slice<uint8_t> to = g->c->Mem.from(g->layer(pictureLayer));
    for (int row = 0, n_1 = h; row < n_1; row++) {
        {
            const auto& s_2 = dots.sub(row * w, (row * w) + w);
            for (int n_3i = 0, n_3 = go::len(s_2); n_3i < n_3; n_3i++) {
                int col = n_3i;
                (void)col;
                uint8_t dot = s_2[col];
                if (clear && (((dot == 0) || ((x + col) < 0)) || ((x + col) >= displayWidth))) {
                    continue;
                }
                to[(((y + row) * displayWidth) + x) + col] = uint8_t(dot + noDot);
            }
        }
    }
}

// held counts the frames until a held key works again, and tells whether it
// does now and is allowed to.
bool Game::held(uint32_t key, uint32_t wait, bool may) {
    Game* const g = this;
    if (g->d8(g->vars() + key) == 0) {
        g->p8(wait, 0);
        return false;
    }
    uint8_t n = g->d8(wait);
    if ((n == 0) && (!may)) {
        return false;
    }
    if (n == 0) {
        g->p8(wait, repeatFrames);
    }
    g->p8(wait, uint8_t(g->d8(wait) - 1));
    return n == 0;
}

uint32_t Choice::mine() {
    Choice c = *this;
    return c.a + uint32_t(2 * uint32_t(c.module_.game_->d16(c.module_.game_->vars() + playerBit)));
}

uint32_t Choice::now() {
    Choice c = *this;
    return uint32_t(c.module_.game_->d16(c.mine()));
}

void Choice::reset() {
    Choice c = *this;
    constexpr int players = 8;
    for (uint32_t i = 0; i < uint32_t(8); i++) {
        c.module_.game_->p16(c.a + uint32_t(2 * i), 0);
    }
    c.colours(0);
}

void Choice::colours(uint32_t n) {
    Choice c = *this;
    constexpr int size = 36;
    go::copy(c.module_.game_->mem.from(c.module_.at(choiceTo)).sub(0, size), c.module_.game_->mem.from(c.module_.game_->d32((c.a + choiceSets) + uint32_t(4 * n))));
}

void Choice::begin() {
    Choice c = *this;
    c.module_.game_->p16(c.mine(), 0);
    c.module_.game_->p8(c.a + choiceLeft, 0);
    c.module_.game_->p8(c.a + choiceRight, 0);
    c.module_.game_->p16(c.a + choiceShown, 0);
    c.module_.game_->p16(c.a + choiceTime, 6);
    c.module_.game_->p8(c.module_.game_->vars() + keyLast, 0);
}

bool Choice::step() {
    Choice c = *this;
    c.module_.game_->clearDisplay();
    uint32_t shown = c.a + choiceShown;
    c.module_.game_->putPicture(c.module_.game_->gamePicture(uint32_t(1 + uint32_t(c.module_.game_->d16(shown)))), 0, 0, displayWidth, 16, false);
    uint16_t time = uint16_t(c.module_.game_->d16(c.a + choiceTime) - 1);
    if (int16_t(time) < 0) {
        time = 4;
        c.module_.game_->p16(shown, uint16_t((uint16_t(c.module_.game_->d16(shown) + 1)) % choices));
    }
    c.module_.game_->p16(c.a + choiceTime, time);
    uint32_t n = c.now();
    if (c.module_.game_->held(leftOn, c.a + choiceLeft, n > 0)) {
        n--;
    }
    if (c.module_.game_->held(rightOn, c.a + choiceRight, n < (choices - 1))) {
        n++;
    }
    c.module_.game_->p16(c.mine(), uint16_t(n));
    c.module_.game_->print(c.module_.game_->d32((c.a + choiceTexts) + uint32_t(4 * n)));
    {
        uint32_t key = c.module_.game_->vars() + keyLast;
        if (c.module_.game_->d8(key) == keyEnter) {
            c.module_.game_->p8(key, 0);
            c.colours(n);
            c.module_.game_->show(c.module_.at(choiceMusic));
            return true;
        }
    }
    return false;
}

void Shooting::begin() {
    Shooting s = *this;
    s.module_.game_->clearDisplay();
    s.module_.game_->p8(s.a + shotEnough, 0);
    s.module_.game_->p16(s.a + shotHits, 0);
    s.module_.game_->p32((s.a + shotPoints) - 8, 0);
    s.module_.game_->p32((s.a + shotPoints) - 4, 0);
    s.module_.game_->p16(s.a + shotAim, 1);
    s.module_.game_->p16(s.a + shotLives, 4);
    s.module_.game_->p8(s.a + shotLeft, 0);
    s.module_.game_->p8(s.a + shotRight, 0);
    for (uint32_t i = 0; i < uint32_t(4); i++) {
        s.empty((s.a + shotPlaces) + (i * placeSize));
    }
}

// empty makes a place empty for a while.
void Shooting::empty(uint32_t place) {
    Shooting s = *this;
    uint16_t n = uint16_t(s.module_.game_->d16(s.a + shotRandom) & 0xFF);
    s.module_.game_->p16(place + placeTime, s.module_.game_->d16((s.a + shotTimes) + uint32_t(2 * uint32_t(n))));
    s.module_.game_->p16(place + placePhase, 0);
    s.module_.game_->p16(place + placeShows, 0);
    s.module_.game_->p16(s.a + shotRandom, uint16_t((uint16_t(n + 1)) & 0xFF));
}

bool Shooting::step() {
    Shooting s = *this;
    s.module_.game_->putPicture(s.module_.game_->gamePicture(1), 0, 0, displayWidth, 16, false);
    for (uint32_t i = 0; i < uint32_t(4); i++) {
        s.place(i);
    }
    uint32_t aim = s.a + shotAim;
    uint16_t at = s.module_.game_->d16(aim);
    {
        uint32_t v = s.module_.game_->vars();
        if (s.module_.game_->d8(v + leftOn) != 0) {
            if (s.module_.game_->d8(s.a + shotLeft) == 0) {
                s.module_.game_->p8(s.a + shotRight, 0);
            }
            if (s.module_.game_->held(leftOn, s.a + shotLeft, at != 0)) {
                s.module_.game_->p16(aim, uint16_t(at - 1));
            }
        } else if (s.module_.game_->d8(v + rightOn) != 0) {
            if (s.module_.game_->d8(s.a + shotRight) == 0) {
                s.module_.game_->p8(s.a + shotLeft, 0);
            }
            if (s.module_.game_->held(rightOn, s.a + shotRight, at != (port::places - 1))) {
                s.module_.game_->p16(aim, uint16_t(at + 1));
            }
        } else {
            s.module_.game_->p8(s.a + shotLeft, 0);
            s.module_.game_->p8(s.a + shotRight, 0);
        }
    }
    int to = int(uint16_t(s.module_.game_->d16((s.a + aimsAt) + uint32_t(2 * uint32_t(s.module_.game_->d16(aim)))) / 2));
    s.module_.game_->putPicture(s.module_.game_->gamePicture(14), to % displayWidth, to / displayWidth, 16, 15, true);
    uint16_t hits = s.module_.game_->d16(s.a + shotHits);
    if (s.module_.game_->s16(s.a + shotLives) <= 0) {
        s.module_.game_->p8(s.module_.at(hitDigits), '0');
        s.module_.game_->p8(s.module_.at(hitDigits + 1), '0');
        s.module_.game_->number(s.module_.at(hitDigits + 2), hits);
        if (s.module_.game_->d8(s.a + shotEnough) != 0) {
            s.module_.game_->show(s.module_.at(scriptMany));
        } else {
            s.module_.game_->show(s.module_.at(scriptFew));
        }
        return true;
    }
    if (hits < mostHits) {
        return false;
    }
    s.module_.game_->addDecimal(s.a + shotPoints, s.a + shotForAll);
    s.module_.game_->addDecimal(s.module_.game_->record() + 8, s.a + shotPoints);
    s.module_.game_->show(s.module_.at(scriptAll));
    return true;
}

// place moves and draws one.
void Shooting::place(uint32_t i) {
    Shooting s = *this;
    uint32_t a = (s.a + shotPlaces) + (i * placeSize);
    {
        uint16_t n = s.module_.game_->d16(a + placeTime);
        if (n != 0) {
            s.module_.game_->p16(a + placeTime, uint16_t(n - 1));
        } else {
            {
                uint16_t phase = uint16_t(s.module_.game_->d16(a + placePhase) + 1);
                if (phase >= phases) {
                    s.empty(a);
                } else {
                    s.module_.game_->p16(a + placePhase, phase);
                    uint32_t at = (s.a + shotPhases) + uint32_t(4 * uint32_t(phase));
                    uint16_t shows = s.module_.game_->d16(at + 2);
                    s.module_.game_->p16(a + placeTime, s.module_.game_->d16(at));
                    if (uint16_t(shows & shoots) != 0) {
                        shows &= ~shoots;
                        s.module_.game_->p16(s.a + shotLives, uint16_t(s.module_.game_->d16(s.a + shotLives) - 1));
                        s.module_.game_->effect(s.module_.at(soundShoots));
                    }
                    s.module_.game_->p16(a + placeShows, shows);
                }
            }
        }
    }
    uint16_t shows = s.module_.game_->d16(a + placeShows);
    if (shows == 0) {
        return;
    }
    if ((shows == badGuy) && (uint32_t(s.module_.game_->d16(s.a + shotAim)) == i)) {
        uint16_t hits = uint16_t(s.module_.game_->d16(s.a + shotHits) + 1);
        s.module_.game_->p16(s.a + shotHits, hits);
        if (hits == enough) {
            s.module_.game_->p8(s.a + shotEnough, 0xFF);
        }
        s.module_.game_->effect(s.module_.at(soundHit));
        s.module_.game_->addDecimal(s.a + shotPoints, s.a + shotForOne);
        s.empty(a);
        return;
    }
    uint32_t picture = uint32_t(1 + uint32_t(3 * i)) + uint32_t(shows);
    if (picture >= 14) {
        picture = 2;
    }
    uint16_t x = s.module_.game_->d16((s.a + placesX) + uint32_t(2 * i));
    s.module_.game_->putPicture(s.module_.game_->gamePicture(picture), int(x), 0, 32, 16, false);
}

}  // namespace port
