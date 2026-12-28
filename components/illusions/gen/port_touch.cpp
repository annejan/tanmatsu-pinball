// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// outline is all of it but the first and last row, in the order in which the
// original looks: the last that touches counts as the point.
Array<Point, 34> outline = Array<Point, 34>{{Point{1, uint32_t(1 << 4), uint16_t(0x6A9), uint8_t(0x25)}, Point{1, uint32_t(1 << 5), uint16_t(0x684), uint8_t(0x24)}, Point{1, uint32_t(1 << 11), uint16_t(0x57C), uint8_t(0x1E)}, Point{1, uint32_t(1 << 12), uint16_t(0x557), uint8_t(0x1D)}, Point{2, uint32_t(0xFF), uint16_t(0x6E2), uint8_t(0x26)}, Point{2, uint32_t(0xFF00), uint16_t(0x51E), uint8_t(0x1C)}, Point{3, uint32_t(0xFF), uint16_t(0x71E), uint8_t(0x27)}, Point{3, uint32_t(0xFF00), uint16_t(0x4E2), uint8_t(0x1B)}, Point{4, uint32_t(0x8000), uint16_t(0x4A9), uint8_t(0x1A)}, Point{4, uint32_t(0xFF), uint16_t(0x757), uint8_t(0x28)}, Point{5, uint32_t(0x8000), uint16_t(0x484), uint8_t(0x19)}, Point{5, uint32_t(0xFF), uint16_t(0x77C), uint8_t(0x29)}, Point{6, uint32_t(1), uint16_t(0x7B0), uint8_t(0x2A)}, Point{6, uint32_t(0x1FFFE), uint16_t(0x450), uint8_t(0x18)}, Point{7, uint32_t(1), uint16_t(0x7D7), uint8_t(0x2B)}, Point{7, uint32_t(0x1FFFE), uint16_t(0x429), uint8_t(0x17)}, Point{8, uint32_t(1), uint16_t(0), uint8_t(0)}, Point{8, uint32_t(0x1FFFE), uint16_t(0x400), uint8_t(0x16)}, Point{9, uint32_t(1), uint16_t(0x29), uint8_t(1)}, Point{9, uint32_t(0x1FFFE), uint16_t(0x3D7), uint8_t(0x15)}, Point{10, uint32_t(1), uint16_t(0x50), uint8_t(2)}, Point{10, uint32_t(0x1FFFE), uint16_t(0x3B0), uint8_t(0x14)}, Point{11, uint32_t(0x8000), uint16_t(0x37C), uint8_t(0x13)}, Point{11, uint32_t(0xFF), uint16_t(0x84), uint8_t(3)}, Point{12, uint32_t(0x8000), uint16_t(0x357), uint8_t(0x12)}, Point{12, uint32_t(0xFF), uint16_t(0xA9), uint8_t(4)}, Point{13, uint32_t(0xFF), uint16_t(0xE2), uint8_t(5)}, Point{13, uint32_t(0xFF00), uint16_t(0x31E), uint8_t(0x11)}, Point{14, uint32_t(0xFF), uint16_t(0x11E), uint8_t(6)}, Point{14, uint32_t(0xFF00), uint16_t(0x2E2), uint8_t(0x10)}, Point{15, uint32_t(1 << 4), uint16_t(0x157), uint8_t(7)}, Point{15, uint32_t(1 << 5), uint16_t(0x17C), uint8_t(8)}, Point{15, uint32_t(1 << 11), uint16_t(0x284), uint8_t(0xE)}, Point{15, uint32_t(1 << 12), uint16_t(0x2A9), uint8_t(0xF)}}};

// touch looks for what a ball touches, and where; it tells whether it is
// anything (10540h). The angle is the mean of all points of the ball's outline
// that lie on something.
bool Game::touch(Ball b) {
    Game* const g = this;
    b.p16(ballSurface, 0);
    b.p8(ballSling, 0);
    b.p8(ballBumper, 0);
    const auto r_1 = g->pixels(b);
    Array<uint32_t, 17> rows = std::get<0>(r_1);
    bool ok = std::get<1>(r_1);
    if (!ok) {
        return false;
    }
    Array<uint16_t, 4> quarter{};
    uint32_t sum{};
    uint8_t sides{};
    uint8_t no{};
    const auto add = [&](uint16_t angle) { sum = uint32_t(uint16_t(uint16_t(sum) + angle)); };
    {
        uint32_t i = uint32_t(uint16_t(uint16_t(rows[0]) >> 6));
        if (rows[0] != 0) {
            add(g->d16(uint32_t(outline0 + uint32_t(2 * i))));
            quarter[3] += uint16_t(g->d8(uint32_t((outline0 + 0x40) + i)));
            no = g->d8(uint32_t((outline0 + 0x60) + i));
            quarter[1] += uint16_t(g->d8(uint32_t((outline0 + 0x80) + i)));
            sides |= g->d8(uint32_t((outline0 + 0xA0) + i));
            quarter[0] += uint16_t(g->d8(uint32_t((outline0 + 0xC0) + i)));
        }
    }
    for (const auto& p_ : port::outline) {
        Point p = p_;
        if ((rows[p.row] & p.mask) == 0) {
            continue;
        }
        add(p.angle);
        no = p.no;
        if (p.angle < 0x200) {
            quarter[1]++;
            quarter[2]++;
            sides |= 1;
        } else if (p.angle < 0x400) {
            quarter[2]++;
            quarter[3]++;
            sides |= 2;
        } else if (p.angle < 0x600) {
            quarter[3]++;
            quarter[0]++;
            sides |= 4;
        } else {
            quarter[0]++;
            quarter[1]++;
            sides |= 8;
        }
    }
    {
        uint32_t i = uint32_t(uint16_t(uint16_t(rows[16]) >> 6));
        if (rows[16] != 0) {
            add(g->d16(uint32_t(outline16 + uint32_t(2 * i))));
            quarter[1] += uint16_t(g->d8(uint32_t((outline16 + 0x40) + i)));
            no = g->d8(uint32_t((outline16 + 0x60) + i));
            quarter[3] += uint16_t(g->d8(uint32_t((outline16 + 0x80) + i)));
            sides |= g->d8(uint32_t((outline16 + 0xA0) + i));
            quarter[2] += uint16_t(g->d8(uint32_t((outline16 + 0xC0) + i)));
        }
    }
    if (((sides == 0xB) || (sides == 9)) || (sides == 0xD)) {
        sum += uint32_t(quarter[2]) * 0x800;
    }
    uint16_t count = uint16_t((uint16_t(uint16_t(uint16_t(quarter[0] + quarter[1]) + quarter[2]) + quarter[3])) / 2);
    uint16_t angle = uint16_t(uint16_t(sum / uint32_t(count)) & 0x7FF);
    b.p16(ballTouching, int16_t(count));
    b.p16(ballAngle, int16_t(angle));
    uint32_t v = g->vars();
    int16_t x = int16_t(int16_t(g->s16(uint32_t(outlineAt + uint32_t(4 * uint32_t(no)))) + b.s16(ballX)) + g->s16(v + shiftX));
    int16_t y = int16_t(int16_t(g->s16(uint32_t(outlineAt + uint32_t(4 * uint32_t(no))) + 2) + b.s16(ballY)) + g->s16(v + shiftY));
    b.p16(ballPointX, x);
    b.p16(ballPointY, y);
    uint8_t surface = g->surface(b, x, y);
    b.p16(ballSurface, int16_t(surface));
    uint32_t mean = (((uint32_t(angle) * outlineSize) * 0x20) + 0x8000) >> 16;
    x = int16_t(g->s16(uint32_t(outlineAt + uint32_t(4 * mean))) + b.s16(ballX));
    y = int16_t(g->s16(uint32_t(outlineAt + uint32_t(4 * mean)) + 2) + b.s16(ballY));
    b.p16(ballTouchX, x);
    b.p16(ballTouchY, y);
    g->stopFlipper(b, x, y, angle);
    b.p32(ballFlipX, 0);
    for (uint32_t i = 0; i < uint32_t(4); i++) {
        b.p16(uint32_t(ballMaterial + uint32_t(2 * i)), g->s16(uint32_t(materials + uint32_t(8 * uint32_t(surface))) + uint32_t(2 * i)));
    }
    g->land(b, surface, x, y);
    return true;
}

// surface is the number of the surface at a point: each line is packed into
// pairs of a length and a number, for four parts of 84 pixels.
uint8_t Game::surface(Ball b, int16_t x, int16_t y) {
    Game* const g = this;
    if (((x < 0) || (y < 0)) || (y >= tableHeight)) {
        return 0;
    }
    constexpr int width = 84;
    uint32_t lines = b.d32(ballSurfaces);
    uint32_t part = go::min<uint32_t>(uint32_t(x) / width, 3);
    x -= int16_t(part * width);
    uint32_t at = (lines + 0x12C0) + uint32_t(2 * uint32_t(g->big16((lines + uint32_t(8 * uint32_t(y))) + uint32_t(2 * part))));
    while (g->d8(at) != uint8_t(x)) {
        at += 2;
    }
    return g->d8(at + 1);
}

// stopFlipper stops the flipper that has the ball in one of the places of a
// list.
void Game::stopFlipper(Ball b, int16_t x, int16_t y, uint16_t angle) {
    Game* const g = this;
    constexpr int size = 0x12;
    {
        uint32_t p = g->d32(g->vars() + catches);
        for (; g->s16(p) >= 0; p += size) {
            if (((((((g->d8(p + 0xC) == b.d8(ballLayer)) && (uint16_t(x) >= g->d16(p))) && (uint16_t(y) >= g->d16(p + 2))) && (uint16_t(x) <= g->d16(p + 4))) && (uint16_t(y) <= g->d16(p + 6))) && (angle >= g->d16(p + 8))) && (angle <= g->d16(p + 0xA))) {
                g->p16(g->d32(p + 0xE) + flipperSpeed, 0);
                return;
            }
        }
    }
}

// land does what touching a surface means for the ball. From 20h on they are
// zones, which the rules look at.
void Game::land(Ball b, uint8_t surface, int16_t x, int16_t y) {
    Game* const g = this;
    constexpr int bumpers = 0x10;
    constexpr int slings = 0x16;
    constexpr int zones = 0x20;
    constexpr int kick = 400;
    bool quiet = g->d8(g->vars() + tilted) != 0;
    if (surface >= zones) {
        b.p16(ballZone, int16_t(uint8_t(surface - zones)));
    } else if (surface >= slings) {
        b.p16(ballKick, int16_t(kick - int16_t((2 * kick) * int16_t(uint8_t(surface & 1)))));
        if (!quiet) {
            b.p8(ballSling, uint8_t(uint8_t((uint8_t(surface - slings)) / 2) + 1));
        }
    } else if (surface >= bumpers) {
        if (!quiet) {
            b.p8(ballBumper, uint8_t(uint8_t(surface - bumpers) + 1));
        }
    } else if ((surface == 10) || (surface == 11)) {
        g->toLayer(b, surface == 10);
        b.p32(ballSpeedX, 0);
        g->sound(soundLayer);
    } else if ((surface >= 1) && (surface <= 4)) {
        g->push(b, g->d32(g->vars() + flippers) + (uint32_t(uint8_t(surface - 1)) * flipperStates), x, y);
    }
}

// push lets a flipper that moves push the ball: the farther from the axis, the
// faster. It loses speed by it (118DFh).
void Game::push(Ball b, uint32_t f, int16_t x, int16_t y) {
    Game* const g = this;
    int16_t speed = g->s16(f + flipperSpeed);
    if (speed == 0) {
        return;
    }
    int16_t dx = abs(int16_t(x - g->s16(f + flipperX)));
    int16_t dy = abs(int16_t(y - g->s16(f + flipperY)));
    int16_t dist = g->s16(index(flipperDist, int(int16_t(int16_t(dx << 6) + dy)), 2));
    int16_t lost = int16_t(uint16_t(uint16_t(dist) >> 1));
    if (speed >= 0) {
        speed = go::max<int16_t>(int16_t(speed - lost), 0);
    } else if ((uint32_t(uint16_t(speed)) + uint32_t(uint16_t(lost))) > 0xFFFF) {
        speed = 0;
    } else {
        speed += lost;
    }
    g->p16(f + flipperSpeed, uint16_t(speed));
    constexpr int near_ = 0x2E;
    if (dist < near_) {
        dist += int16_t((int16_t(near_ - dist)) >> 3);
    }
    uint32_t eighth = uint32_t(uint16_t(uint16_t(b.s16(ballAngle)) >> 8));
    bool pushes = g->d8(uint32_t(flipperTurns + uint32_t(nextKind * uint32_t(g->d8(f + flipperKind)))) + eighth) != 0;
    speed *= 2;
    if (pushes != (speed >= 0)) {
        return;
    }
    b.p16(ballFlipY, int16_t(int16_t(-abs(speed)) * dist));
    b.p16(ballFlipX, int16_t(int16_t(-speed) * 8));
    if (speed < 0) {
        b.p16(ballFlipY, int16_t(speed * dist));
    }
}

int16_t abs(int16_t v) {
    if (v < 0) {
        return int16_t(-v);
    }
    return v;
}

// pixels gives, for the 17 rows of the ball's outline, the pixels that lie on
// something solid: a flipper that has the ball in its reach, or else the
// table (1237Ch).
std::tuple<Array<uint32_t, 17>, bool> Game::pixels(Ball b) {
    Game* const g = this;
    Array<uint32_t, 17> rows{};
    bool any{};
    uint32_t v = g->vars();
    int16_t x = int16_t(go::max<int16_t>(b.s16(ballX), 0) + g->s16(v + shiftX));
    int16_t y = int16_t(go::max<int16_t>(b.s16(ballY), 0) + g->s16(v + shiftY));
    if (y > tableHeight) {
        b.p8(ballGone, 0xFF);
        g->toPlunger(b);
        return {Array<uint32_t, 17>(rows), bool(false)};
    }
    uint32_t at = b.d32(ballShape);
    int pitch = 0x2A;
    {
        uint32_t f = g->d32(v + flippers);
        for (; g->d8(f) != 0; f += flipperStates) {
            int turn = int(g->s16(f + flipperNow));
            uint32_t box = index(f + flipperBox, turn, 8);
            if (turn < 0) {
                box += 0x100;
            }
            if ((((x < g->s16(box)) || (y < g->s16(box + 2))) || (x > g->s16(box + 4))) || (y > g->s16(box + 6))) {
                continue;
            }
            g->p8(f + flipperNear, 0xFF);
            if (b.d32(ballShape) != g->d32(f + flipperShape)) {
                continue;
            }
            int16_t angle = int16_t(int16_t(turn) + g->s16(f + flipperAngle));
            if (angle < 0) {
                angle += 0x78;
            }
            if (angle >= 0x78) {
                angle -= 0x78;
            }
            if (turn < 0) {
                turn = int(-turn) - 1;
            }
            const uint32_t v_1 = g->d32(f + flipperImage) + (uint32_t(g->d16((f + flipperImages) + uint32_t(2 * uint32_t(turn)))) << 4);
            const int v_2 = 0x10;
            at = v_1;
            pitch = v_2;
            uint32_t reach = index(flipperReach, int(uint16_t(angle)), 4);
            x += int16_t(int16_t(int16_t(g->d8(reach)) - g->s16(f + flipperX)) + 0x20);
            y += int16_t(int16_t(int16_t(g->d8(reach + 1)) - g->s16(f + flipperY)) + 0x20);
            break;
        }
    }
    x -= 7;
    at += uint32_t(uint16_t(int16_t(int16_t(int(y) * pitch) + int16_t(x >> 3))));
    {
        const auto& s_3 = rows;
        for (int n_4i = 0, n_4 = go::len(s_3); n_4i < n_4; n_4i++) {
            int i = n_4i;
            (void)i;
            uint32_t line = g->big32(at + uint32_t(i * pitch));
            rows[i] = (go::shr<uint32_t>(line, (int16_t(8 - int16_t(x & 7))))) & g->d32(uint32_t(outlineMask + uint32_t(4 * uint32_t(i))));
            any = any || (rows[i] != 0);
        }
    }
    return {Array<uint32_t, 17>(rows), bool(any)};
}

}  // namespace port
