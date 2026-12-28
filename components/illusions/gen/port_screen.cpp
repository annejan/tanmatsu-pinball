// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

void Game::register_(uint16_t port, uint8_t index, uint8_t value) {
    Game* const g = this;
    g->c->Out(port, index);
    g->c->Out(uint16_t(port + 1), value);
}

void Game::registers(uint16_t port, Slice<Array<uint8_t, 2>> of) {
    Game* const g = this;
    for (const auto& r_ : of) {
        Array<uint8_t, 2> r = r_;
        g->register_(port, r[0], r[1]);
    }
}

// change writes a register with the bits of keep left as they are.
void Game::change(uint16_t port, uint8_t index, uint8_t keep, uint8_t value) {
    Game* const g = this;
    g->c->Out(port, index);
    g->c->Out(uint16_t(port + 1), uint8_t(uint8_t(g->c->In(uint16_t(port + 1)) & keep) | value));
}

// attribute writes a register of the attribute controller, which takes the
// index and the value at one port.
void Game::attribute(uint8_t index, uint8_t value) {
    Game* const g = this;
    constexpr int pictureOn = 0x20;
    g->c->In(statusPort);
    g->c->Out(attributePort, uint8_t(index | pictureOn));
    g->c->Out(attributePort, value);
}

Array<VideoMode, 4> videoModes = Array<VideoMode, 4>{{VideoMode{uint16_t(318), uint16_t(127), uint16_t(282), uint32_t(0xE898), uint32_t(2), {}}, VideoMode{uint16_t(448), uint16_t(179), uint16_t(152), uint32_t(0xEEEE), uint32_t(2), uint8_t(80)}, VideoMode{uint16_t(568), uint16_t(227), uint16_t(32), uint32_t(0xF258), uint32_t(2), uint8_t(100)}, VideoMode{uint16_t(416), uint16_t(83), uint16_t(392), uint32_t(0xDDDD), {}, {}}}};

// setMode switches to the mode of the options.
void Game::setMode() {
    Game* const g = this;
    uint8_t number = g->d8(optionMode);
    VideoMode mode = videoModes[number];
    if (mode.columns != 0) {
        g->setSVGA(mode.columns);
    } else {
        g->setModeX();
        if (number != mode320) {
            g->set350Lines();
        }
    }
    constexpr int rowBytes = 0x13;
    g->register_(crtcPort, rowBytes, tableRow / 2);
    g->splitScreen(mode.split);
    uint32_t v = g->vars();
    g->p16(v + seenAbove, mode.above);
    g->p16(v + seenMost, mode.most);
    g->p32(frameTimer, mode.timer);
    g->p32(displayLeft, mode.left);
}

// setModeX sets 320x240 with four planes (3D39Fh, 3D3D4h).
void Game::setModeX() {
    Game* const g = this;
    constexpr int mode13 = 0x13;
    constexpr int lines480 = 0xC0;
    g->c->SetAX(mode13);
    g->c->Int(0x10);
    g->change(sequencerPort, 4, 0xF6, 0);
    g->unlock();
    g->registers(crtcPort, go::list<Array<uint8_t, 2>>({Array<uint8_t, 2>{{uint8_t(0x06), uint8_t(0x0D)}}, Array<uint8_t, 2>{{uint8_t(0x07), uint8_t(0x3E)}}, Array<uint8_t, 2>{{uint8_t(0x09), uint8_t(0xC0)}}, Array<uint8_t, 2>{{uint8_t(0x10), uint8_t(0xEA)}}, Array<uint8_t, 2>{{uint8_t(0x11), uint8_t(0x0C)}}, Array<uint8_t, 2>{{uint8_t(0x12), uint8_t(0xDF)}}, Array<uint8_t, 2>{{uint8_t(0x14), uint8_t(0)}}, Array<uint8_t, 2>{{uint8_t(0x15), uint8_t(0xEA)}}, Array<uint8_t, 2>{{uint8_t(0x16), uint8_t(0x06)}}, Array<uint8_t, 2>{{uint8_t(0x17), uint8_t(0xE3)}}}));
    g->c->Out(miscPort, uint8_t(g->c->In(miscRead) | lines480));
}

// set350Lines makes that 360x350, of which 336 columns are seen (9444h).
void Game::set350Lines() {
    Game* const g = this;
    g->register_(sequencerPort, 4, 6);
    g->register_(sequencerPort, 2, 0x0F);
    g->c->Out(miscPort, 0xA7);
    g->unlock();
    g->registers(crtcPort, go::list<Array<uint8_t, 2>>({Array<uint8_t, 2>{{uint8_t(0x00), uint8_t(0x6B)}}, Array<uint8_t, 2>{{uint8_t(0x02), uint8_t(0x5A)}}, Array<uint8_t, 2>{{uint8_t(0x03), uint8_t(0x8E)}}, Array<uint8_t, 2>{{uint8_t(0x04), uint8_t(0x5C)}}, Array<uint8_t, 2>{{uint8_t(0x05), uint8_t(0x88)}}, Array<uint8_t, 2>{{uint8_t(0x06), uint8_t(0xBF)}}, Array<uint8_t, 2>{{uint8_t(0x07), uint8_t(0x1F)}}, Array<uint8_t, 2>{{uint8_t(0x09), uint8_t(0x40)}}, Array<uint8_t, 2>{{uint8_t(0x10), uint8_t(0x83)}}, Array<uint8_t, 2>{{uint8_t(0x12), uint8_t(0x5D)}}, Array<uint8_t, 2>{{uint8_t(0x13), uint8_t(0x2A)}}, Array<uint8_t, 2>{{uint8_t(0x14), uint8_t(0x0F)}}, Array<uint8_t, 2>{{uint8_t(0x15), uint8_t(0x63)}}, Array<uint8_t, 2>{{uint8_t(0x16), uint8_t(0xBA)}}, Array<uint8_t, 2>{{uint8_t(0x17), uint8_t(0xE3)}}, Array<uint8_t, 2>{{uint8_t(0x01), uint8_t(0x53)}}, Array<uint8_t, 2>{{uint8_t(0x11), uint8_t(0xA5)}}}));
}

// unlock lets the first registers of the CRT controller be written.
void Game::unlock() {
    Game* const g = this;
    g->change(crtcPort, 0x11, 0x7F, 0);
}

// setSVGA sets the mode that the options found, with four planes and the 336
// columns in the middle.
void Game::setSVGA(uint8_t columns) {
    Game* const g = this;
    constexpr int lastBIOS = 0x13;
    constexpr int vesaMode = 0x4F02;
    constexpr int wideColumn = 0x96;
    CPU* c = g->c;
    {
        uint8_t n = g->d8(optionBIOS);
        if (n > lastBIOS) {
            c->SetAX(uint16_t(n));
        } else {
            c->SetBX(uint16_t(0x100 | uint16_t(n)));
            c->SetAX(vesaMode);
        }
    }
    c->Int(0x10);
    g->unlock();
    g->register_(sequencerPort, 4, 6);
    g->change(crtcPort, 0x17, 0xFF, 0x40);
    g->change(crtcPort, 0x14, 0xBF, 0);
    const auto read = [&](uint8_t index) -> uint8_t {
        c->Out(crtcPort, index);
        return c->In(crtcPort + 1);
    };
    uint8_t last = uint8_t(41);
    if (read(1) > wideColumn) {
        last = 0x53;
    }
    g->register_(crtcPort, 1, last);
    uint8_t left = uint8_t((uint8_t(columns - (tableRow / 2))) / 2);
    uint8_t from = read(4);
    if (from >= wideColumn) {
        left *= 2;
    }
    g->register_(crtcPort, 4, uint8_t(from - left));
    uint8_t to = read(5);
    g->register_(crtcPort, 5, uint8_t(uint8_t((uint8_t(to - left)) & 0x1F) | uint8_t(to & 0xE0)));
}

// splitScreen has the video memory begin anew at a line (3D320h).
void Game::splitScreen(uint16_t line) {
    Game* const g = this;
    g->unlock();
    g->register_(crtcPort, 0x18, uint8_t(uint8_t(line) - 1));
    g->change(crtcPort, 0x07, 0xEF, uint8_t(uint8_t(uint16_t(uint16_t(line >> 8) & 1)) << 4));
    g->change(crtcPort, 0x09, 0xBF, uint8_t(uint8_t(uint16_t(uint16_t(line >> 9) & 1)) << 6));
}

// setStart has the picture begin at an address of the video memory.
void Game::setStart(uint16_t at) {
    Game* const g = this;
    g->register_(crtcPort, 0x0C, uint8_t(uint16_t(at >> 8)));
    g->register_(crtcPort, 0x0D, uint8_t(at));
}

// measureRefresh sets the frames per second, from the timer of the PC, but
// not above 61 (9265h).
void Game::measureRefresh() {
    Game* const g = this;
    constexpr int timerPort = 0x40;
    constexpr int clock = 0x1234DC;
    constexpr int most = 61;
    uint16_t low = uint16_t(g->c->In(timerPort));
    uint16_t ticks = uint16_t(-(uint16_t(low | uint16_t(uint16_t(g->c->In(timerPort)) << 8))));
    g->p16(refresh, uint16_t(go::min<uint32_t>(uint32_t(clock / uint32_t(ticks)), most)));
}

// setColours sets them all, faded to of/32.
void Game::setColours(uint16_t of) {
    Game* const g = this;
    uint32_t a = g->d32(tablePalette);
    g->c->Out(colourPort, 0);
    for (const auto& x_ : g->mem.sub(a, a + (3 * 256))) {
        uint8_t x = x_;
        g->c->Out(colourPort + 1, uint8_t(uint8_t(uint16_t(uint16_t(uint16_t(x) * of) / fadeSteps)) >> 2));
    }
}

// fadeIn brings up the table's colours, all but the last step (A654h).
void Game::fadeIn() {
    Game* const g = this;
    constexpr int displayInks = 0xBA83;
    constexpr int firstInk = 0xFC;
    g->showLayers();
    go::copy(g->mem.from(g->d32(tablePalette) + (3 * firstInk)).sub(0, 3 * 4), g->mem.from(displayInks));
    for (uint16_t of = 0; of < uint16_t(32); of++) {
        g->c->Hook(tableRetrace);
        g->setColours(of);
    }
}

// fadeOut does the reverse (A6B4h).
void Game::fadeOut() {
    Game* const g = this;
    uint16_t volume = uint16_t(255);
    {
        uint16_t of = uint16_t(32);
        for (; of > 0; of--) {
            g->c->Hook(tableRetrace);
            g->setColours(of);
            volume -= 8;
            g->c->SetBX(volume);
            g->driver(drvPoll);
        }
    }
}

// drawTable draws the table and keeps its picture (933Fh, 93FBh).
bool Game::drawTable() {
    Game* const g = this;
    if (!g->allocate(pictureSelector, planeSize * 4)) {
        return false;
    }
    Slice<uint8_t> keep = g->c->Mem.from(g->layer(pictureSelector));
    Slice<uint8_t> file = g->mem.from(g->d32(tablePicture));
    for (uint32_t plane = 0; plane < uint32_t(4); plane++) {
        g->screen(plane);
        for (uint32_t y = 0; y < uint32_t(600); y++) {
            Slice<uint8_t> row = file.from((y * 8) * pictureBytes);
            for (uint32_t i = 0; i < uint32_t(84); i++) {
                uint32_t x = uint32_t(4 * i) + plane;
                uint8_t colour = uint8_t(0);
                for (uint32_t bit = 0; bit < uint32_t(8); bit++) {
                    colour |= go::shl<uint8_t>(uint8_t((go::shl<uint8_t>(row[(bit * pictureBytes) + (x / 8)], (x & 7))) >> 7), bit);
                }
                keep[((plane * planeSize) + (y * tableRow)) + i] = colour;
                g->put(uint32_t(tableStart + (y * tableRow)) + i, colour);
            }
        }
    }
    return true;
}

void Game::countFrame() {
    Game* const g = this;
    g->p16(blinkPhase, uint16_t(g->d16(blinkPhase) + 1));
}

void Game::moveScreen() {
    Game* const g = this;
    constexpr int panning = 0x13;
    g->p8(frameDone, 0xFF);
    int16_t nudge = g->s16(g->vars() + nudgeX);
    uint16_t start = g->d16(displayStart);
    if (g->d8(optionMode) != mode320) {
        if (nudge != 0) {
            start += tableRow;
        }
    } else if (nudge > 0) {
        g->attribute(panning, 6);
    } else if (nudge < 0) {
        g->attribute(panning, 2);
    } else {
        g->attribute(panning, 4);
    }
    g->setStart(start);
}

}  // namespace port
