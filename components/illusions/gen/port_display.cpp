// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

Array<uint16_t, 27> commandSizes = Array<uint16_t, 27>{{{}, uint16_t(16), uint16_t(2), uint16_t(6), uint16_t(6), uint16_t(14), uint16_t(14), uint16_t(4), uint16_t(10), uint16_t(14), uint16_t(4), uint16_t(6), uint16_t(16), uint16_t(2), uint16_t(10), uint16_t(2), uint16_t(6), uint16_t(2), uint16_t(10), uint16_t(4), uint16_t(4), uint16_t(6), uint16_t(6), uint16_t(6), uint16_t(2), uint16_t(2), uint16_t(8)}};

// runDisplay goes on with the display's program (2F35Ch).
void Game::runDisplay() {
    Game* const g = this;
    uint32_t v = g->vars();
    {
        uint16_t n = g->d16(v + displayDelay);
        if (n != 0) {
            g->p16(v + displayDelay, uint16_t(n - 1));
            g->p8(scoreMade, 0xFF);
            return;
        }
    }
    if (g->d8(v + waiting) != 0) {
        if (g->d32(v + animations) != 0) {
            return;
        }
        {
            uint16_t n = g->d16(v + waitFrames);
            if (n != 0) {
                g->p16(v + waitFrames, uint16_t(n - 1));
                g->p8(scoreMade, 0xFF);
                return;
            }
        }
        g->p8(v + waiting, 0);
    }
    uint32_t program = g->d32(v + displayNow);
    if (program == 0) {
        uint32_t next = index(g->d32(v + displayAll), int(g->s16(v + displayAt)), 4);
        {
            program = g->d32(next);
            if (program == 0) {
                g->idleDisplay();
                return;
            }
        }
        g->p32(next, 0);
        g->p16(v + displayAt, uint16_t((uint16_t(g->d16(v + displayAt) + 1)) & 63));
        g->p32(v + displayNow, program);
        g->p16(program + programAt, 0);
        g->clearDisplay();
    }
    if (!g->displayStep(program)) {
        g->endProgram();
        g->clearDisplay();
    }
    g->p8(scoreMade, 0xFF);
}

// endProgram forgets the one that runs.
void Game::endProgram() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p32(v + displayNow, 0);
    g->p16(v + displayDelay, 0);
    g->p16(v + waitFrames, 0);
    g->p32(v + animations, 0);
}

// idleDisplay shows the background, or the score.
void Game::idleDisplay() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p16(v + priority, 0);
    if (g->d32(v + animations) != 0) {
        return;
    }
    {
        uint32_t program = g->d32(v + background);
        if (program != 0) {
            while (g->displayStep(program)) {
            }
            g->p8(scoreMade, 0xFF);
            return;
        }
    }
    if (((g->d16(v + gameState) != stateAttract) && (g->d8(v + port::displayBusy) == 0)) && (g->d8(scoreMade) == 0xFF)) {
        g->p8(scoreMade, 0);
        g->clearDisplay();
        g->writeScore();
    }
}

// displayStep runs a program's next command, or rewinds it at its end and
// returns false.
bool Game::displayStep(uint32_t program) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t at = (program + programCode) + uint32_t(int32_t(g->s16(program + programAt)));
    uint16_t command = g->d16(at);
    if (command == 0) {
        g->p16(program + programAt, 0);
        return false;
    }
    g->p16(program + programAt, uint16_t(g->d16(program + programAt) + commandSizes[command]));
    uint16_t word = g->d16(at + 2);
    uint32_t address = g->d32(at + 2);
    const uint16_t on_1 = command;
    if (on_1 == putAnimation) {
        g->p32(v + animations, address);
        g->startAnimation(address, at + 6);
        g->p16(address + animRepeats, g->d16(at + 14));
    } else if (on_1 == putBackground) {
        if (address != g->d32(v + backAnimation)) {
            g->p32(v + backAnimation, address);
            g->startAnimation(address, at + 6);
        }
    } else if (on_1 == putNothing) {
        g->clearDisplay();
    } else if (on_1 == putNoTexts) {
        g->clearTexts();
    } else if (on_1 == putNoPictures) {
        g->clearPictures();
    } else if (on_1 == putText) {
        g->print(address);
    } else if (on_1 == putBlinking) {
        if (uint16_t(g->d16(at + 6) & g->d16(blinkPhase)) != 0) {
            g->print(address);
        }
    } else if (on_1 == putCount) {
        g->writeCount(g->style(at + 6), g->big16(address - 2));
    } else if (on_1 == putPlayersCount) {
        g->writeCount(g->style(at + 6), g->d16(index(address, int(g->s16(v + playerBit)), 2) - 2));
    } else if (on_1 == putAmount) {
        g->writeCount(g->style(at + 2), g->big16((v + countAmount) - 2));
    } else if (on_1 == putDecimal) {
        g->writeDecimal(g->style(at + 6), address);
    } else if (on_1 == putScore) {
        g->writeDecimal(g->scoreStyle(g->style(at + 2)), g->record() + 8);
    } else if (on_1 == putBonus) {
        g->writeDecimal(g->style(at + 2), g->record() + 16);
    } else if (on_1 == putFor) {
        g->p16(v + waitFrames, uint16_t(word * g->d16(v + perSecond)));
        g->p8(v + waiting, 0xFF);
    } else if (on_1 == putDelay) {
        g->p16(v + displayDelay, word);
    } else if (on_1 == putRoutine) {
        g->p32(regA0, address);
        g->p32(regA1, at);
        g->p16(regD6, g->d16(v + playerBit));
        g->p16(regD7, g->d16(v + port::playerMask));
        g->run(address);
    } else if (on_1 == putEffect) {
        g->effect(address);
    } else if (on_1 == putLoops) {
        g->p16(v + loopsLeft, word);
    } else if (on_1 == putLoop) {
        uint16_t n = uint16_t(g->d16(v + loopsLeft) - 1);
        g->p16(v + loopsLeft, n);
        if (n != 0) {
            g->p16(program + programAt, word);
        }
    } else if (on_1 == putOtherColours) {
        g->displayColours(0xBA8F);
    } else if (on_1 == putColours) {
        g->displayColours(0xBA83);
    }
    return true;
}

// displayColours gives the pictures their four colours (0BA9Bh, 0BAB6h).
void Game::displayColours(uint32_t from) {
    Game* const g = this;
    constexpr int dacIndex = 0x3C8;
    constexpr int dacData = 0x3C9;
    g->c->Out(dacIndex, noDot);
    for (uint32_t i = 0; i < uint32_t(12); i++) {
        g->c->Out(dacData, uint8_t(g->d8(from + i) >> 2));
    }
}

// showNews gives the display a program: a background, or one that takes the
// place of others that matter less and waits for those that matter as much
// (2FEDBh).
void Game::showNews(uint32_t program) {
    Game* const g = this;
    uint32_t v = g->vars();
    if (program == 0) {
        return;
    }
    if (uint16_t(g->d16(program + programFlags) & 1) != 0) {
        if (g->d32(v + displayNow) == 0) {
            g->clearDisplay();
        }
        g->p32(v + background, program);
        g->p32(v + backAnimation, 0);
        return;
    }
    uint8_t first = g->d8(program + programPriority);
    uint8_t second = g->d8((program + programPriority) + 1);
    uint8_t onFirst = g->d8(v + priority);
    uint8_t onSecond = g->d8((v + priority) + 1);
    {
        bool same = first == onFirst;
        if ((first > 0x7F) || (first > onFirst) || (same && (second == onSecond))) {
            g->p32(v + displayAll, displayRing);
            g->p32(displayRing, 0);
            g->p16(v + displayIn, 0);
            g->p16(v + displayAt, 0);
            g->clearDisplay();
            g->displayColours(0xBA83);
            g->p8(v + waiting, 0);
            g->endProgram();
        } else if ((first < onFirst) || (second < onSecond)) {
            return;
        }
    }
    uint16_t n = g->d16(v + displayIn);
    uint32_t at = index(g->d32(v + displayAll), int(int16_t(n)), 4);
    g->p32(at, program);
    g->p32(at + 4, 0);
    g->p16(v + displayIn, uint16_t((uint16_t(n + 1)) & 63));
    g->p8(v + priority, first);
    g->p8((v + priority) + 1, second);
}

// startAnimation rewinds one and places it: x, which must be a multiple of 16
// dots of the Amiga's screen, and three numbers that are not used.
void Game::startAnimation(uint32_t a, uint32_t place) {
    Game* const g = this;
    g->p16(a + animX, uint16_t(uint16_t(g->d16(place) >> 4) * 2));
    {
        uint32_t i = uint32_t(2);
        for (; i < 8; i += 2) {
            g->p16((a + animX) + i, g->d16(place + i));
        }
    }
    g->p8(a + animWait, 0);
    g->rewind(a);
}

void Game::rewind(uint32_t a) {
    Game* const g = this;
    g->p16(a + animLeft, g->d16(a + animCount));
    g->p32(a + animAt, 0);
}

// animate shows the next pictures of the animations, or of the background's
// when there are none (27A0Eh).
void Game::animate() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint32_t back = g->d32(v + backAnimation);
    uint32_t a = g->d32(v + animations);
    if (a == 0) {
        if (back == 0) {
            g->p16(regBall + 2, 0);
            return;
        }
        if (g->d16(v + displayNow) != 0) {
            g->rewind(back);
        } else if (g->nextPicture(back) && g->lastPicture(back)) {
            g->rewind(back);
        }
        return;
    }
    if (back != 0) {
        g->rewind(back);
    }
    {
        uint32_t before = uint32_t(0);
        while (a != 0) {
            if (!g->nextPicture(a)) {
                return;
            }
            if (g->lastPicture(a)) {
                {
                    uint16_t n = g->d16(a + animRepeats);
                    if (n != 0) {
                        g->p16(a + animRepeats, uint16_t(n - 1));
                        g->rewind(a);
                    } else {
                        uint32_t next = g->d32(a + animNext);
                        if (before != 0) {
                            g->p32(before + animNext, next);
                        } else {
                            g->p32(v + animations, next);
                        }
                        if (next == 0) {
                            g->p32(v + lastAnimation, before);
                        }
                        g->p32(a + animNext, 0);
                    }
                }
            }
            const uint32_t v_1 = a;
            const uint32_t v_2 = g->d32(a + animNext);
            before = v_1;
            a = v_2;
        }
    }
}

// lastPicture counts a picture and tells whether it was the last.
bool Game::lastPicture(uint32_t a) {
    Game* const g = this;
    uint16_t n = uint16_t(g->d16(a + animLeft) - 1);
    g->p16(a + animLeft, n);
    return n == 0;
}

// nextPicture puts an animation's next one into the picture layer, unless it
// is too early (27C2Ah). In the file it is a stream of dots 0 to 4 and, above
// that, numbers of dots to leave as they are.
bool Game::nextPicture(uint32_t a) {
    Game* const g = this;
    constexpr int mostDots = 4;
    {
        uint8_t n = g->d8(a + animWait);
        if (n != 0) {
            g->p8(a + animWait, uint8_t(n - 1));
            return false;
        }
    }
    g->p8(a + animWait, g->d8(a + animSpeed));
    Slice<uint8_t> mem = g->c->Mem;
    uint32_t file = g->layer(animFile);
    uint32_t at = g->d32(a + animAt);
    if (at == 0) {
        uint32_t n = g->d32(a + animNumber);
        if (n >= g->c->R32(file)) {
            n = 1;
        }
        at = g->c->R32(file + uint32_t(4 * n));
        g->p32(a + animWidth, uint32_t(g->c->R16(file + at)));
        g->p32(a + animHeight, uint32_t(g->c->R16((file + at) + 2)));
        g->p16(a + animCount, g->c->R16((file + at) + 4));
        g->p16(a + animLeft, g->c->R16((file + at) + 4));
        at += 6;
    }
    uint32_t to = g->layer(pictureLayer) + uint32_t(4 * uint32_t(g->d16(a + animX)));
    uint32_t width = g->d32(a + animWidth);
    for (uint32_t i_1 = 0, n_2 = g->d32(a + animHeight); i_1 < n_2; i_1++) {
        {
            uint32_t x = uint32_t(0);
            for (; x < width; at++) {
                {
                    uint8_t v = mem[file + at];
                    if (v > mostDots) {
                        x += uint32_t(uint8_t(v - mostDots));
                    } else {
                        mem[to + x] = uint8_t(noDot + v);
                        x++;
                    }
                }
            }
        }
        to += displayWidth;
    }
    g->p32(a + animAt, at);
    return true;
}

// music asks for a piece (2F85Ch). To one that lasts the game comes back after
// jingles.
void Game::music(uint32_t record) {
    Game* const g = this;
    uint32_t v = g->vars();
    uint8_t level = g->d8(record + 10);
    if (g->d8(overlay) == 0) {
        g->p16(v + musicTrack, g->d16(record + 8));
        g->p8(v + musicLevel, level);
    } else {
        g->p8(v + musicLevel, uint8_t(level | 2));
    }
    if (g->s16(record + 2) < 0) {
        g->p8((v + musicLevel) + 1, g->d8(v + musicLevel));
        g->p16((v + musicTrack) + 2, g->d16(v + musicTrack));
    }
    g->p16(v + musicPosition, g->d16(record + 4));
    g->p16(v + musicRow, g->d16(record + 6));
    g->p16(v + musicStart, g->d16(record + 2));
}

// showLayers copies the display to the screen, on every second row (27D0Ah).
void Game::showLayers() {
    Game* const g = this;
    constexpr int rows = 16;
    Slice<uint8_t> text = g->c->Mem.from(g->layer(textLayer));
    Slice<uint8_t> picture = g->c->Mem.from(g->layer(pictureLayer));
    uint32_t at = g->d32(displayLeft);
    for (uint32_t odd = 0; odd < uint32_t(2); odd++) {
        g->screen(uint32_t(2 * odd));
        for (uint32_t y = 0; y < uint32_t(16); y++) {
            for (uint32_t x = 0; x < uint32_t(80); x++) {
                uint32_t from = ((y * displayWidth) + uint32_t(2 * x)) + odd;
                g->put((at + ((y * 2) * tableRow)) + x, uint8_t(text[from] | picture[from]));
            }
        }
    }
}

// keepDisplay puts the display aside for a pause, and restoreDisplay brings it
// back (28388h, 283A3h).
void Game::keepDisplay() {
    Game* const g = this;
    g->copyLayer(pictureLayer, pictureKept);
    g->copyLayer(textLayer, textKept);
}

void Game::restoreDisplay() {
    Game* const g = this;
    g->copyLayer(pictureKept, pictureLayer);
    g->copyLayer(textKept, textLayer);
}

void Game::copyLayer(uint32_t from, uint32_t to) {
    Game* const g = this;
    constexpr int size = 5120;
    go::copy(g->c->Mem.from(g->layer(to)).sub(0, size), g->c->Mem.from(g->layer(from)));
}

// displayRoutines are those of this file, as the original's code calls them.
std::vector<Routine> Game::displayRoutines() {
    Game* const g = this;
    return std::vector<Routine>{Routine{uint32_t(0x0BA9B), go::text("colours"), [=]() { g->displayColours(0xBA83); }, {}, {}}, Routine{uint32_t(0x0BAB6), go::text("other colours"), [=]() { g->displayColours(0xBA8F); }, {}, {}}, Routine{uint32_t(0x27D0A), go::text("showLayers"), [=]() { return g->showLayers(); }, {}, {}}, Routine{uint32_t(0x28388), go::text("keepDisplay"), [=]() { return g->keepDisplay(); }, {}, {}}, Routine{uint32_t(0x283A3), go::text("restoreDisplay"), [=]() { return g->restoreDisplay(); }, {}, {}}, Routine{uint32_t(0x27A0E), go::text("animate"), [=]() { return g->animate(); }, {}, {}}, Routine{uint32_t(0x2F35C), go::text("runDisplay"), [=]() { return g->runDisplay(); }, {}, {}}, Routine{uint32_t(0x2F85C), go::text("music"), [=]() { g->music(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x2FEDB), go::text("showNews"), [=]() { g->showNews(g->d32(regA0)); }, {}, {}}};
}

}  // namespace port
