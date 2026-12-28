// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// screen selects a plane of the video memory for put.
void Game::screen(uint32_t plane) {
    Game* const g = this;
    constexpr int sequencer = 0x3C4;
    constexpr int mapMask = 2;
    g->c->Out(sequencer, mapMask);
    g->c->Out(sequencer + 1, go::shl<uint8_t>(1, (plane & 3)));
}

void Game::put(uint32_t at, uint8_t colour) {
    Game* const g = this;
    g->c->Video.Write(uint16_t(at), colour);
}

// scroll follows the lowest ball (301C9h).
void Game::scroll() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t top = g->d16(v + seenTop);
    int16_t step = int16_t(int16_t(uint16_t(uint16_t(g->d16((v + ballSeen) + 2) - top) - g->d16(v + seenAbove))) / g->s16(v + scrollSlow));
    if (step < 0) {
        if (int16_t(top) <= 32) {
            step >>= 1;
        }
        {
            top += uint16_t(step);
            if (int16_t(top) < 0) {
                top = 0;
            }
        }
    } else {
        {
            uint16_t most = g->d16(v + seenMost);
            if (uint16_t(most - top) <= 0xFFCE) {
                top = go::min<uint16_t>(uint16_t(top + uint16_t(int16_t(step >> 1))), most);
            }
        }
    }
    g->scrollTo(top);
}

// scrollShow moves the table down and up while nobody plays (30114h).
void Game::scrollShow() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t top = g->d16(v + seenShown);
    uint16_t most = g->d16(v + seenMost);
    if (g->d8(v + seenUp) != 0) {
        {
            top--;
            if (int16_t(top) < 0) {
                top = 0;
                g->p8(v + seenUp, 0);
            }
        }
        top = go::min<uint16_t>(top, most);
    } else {
        {
            top++;
            if (top >= most) {
                top = most;
                g->p8(v + seenUp, 0xFF);
            }
        }
    }
    g->scrollTo(top);
}

void Game::scrollTo(uint16_t top) {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p16(v + seenTop, top);
    g->p16(v + seenShown, top);
    g->p16(displayStart, uint16_t(uint16_t((uint16_t(top + g->d16(v + shiftY))) * tableRow) + tableStart));
}

// waitFrame waits for the next picture and changes what moves (29889h).
void Game::waitFrame() {
    Game* const g = this;
    constexpr int callbackNo = 0x2982A;
    constexpr int wait = 0x298BC;
    constexpr int drawn = 0x298EE;
    g->p8(frameDone, 0);
    g->musicFrame();
    g->showLayers();
    g->drawLamps();
    g->drawTargets();
    g->p16(callbackNo, 0);
    g->c->Hook(wait);
    uint32_t v = g->vars();
    {
        int n = int(g->d16(v + ballCount));
        if (n > 0) {
            g->p32(v + ballSeen, 0);
            for (int i = 0, n_1 = n; i < n_1; i++) {
                Ball b = Ball{g, uint32_t(g->d32(index(v + ballList, i, 4)))};
                g->p32(regBall, b.a);
                g->eraseBall(b);
            }
        }
    }
    g->drawDropTargets();
    g->drawBalls();
    g->drawFlippers();
    g->c->Hook(drawn);
}

// ballPicture finds the picture of a table's ball. The original has it as code
// that writes each pixel unless the mask is set there:
//
//	test gs:[ebx+n], ah
//	jne over
//	mov byte [esi+at], colour
//
// for every fourth column in turn, the even ones of these before the odd ones.
// All balls have the same round shape.
Slice<Dot> Game::ballPicture() {
    Game* const g = this;
    constexpr int table = 0xA311;
    constexpr int pictures = 0x26957;
    constexpr int codeBytes = 0xE80;
    uint32_t no = uint32_t(uint8_t(g->d8(table) - 1));
    if (g->ballDots[no].p != nullptr) {
        return g->ballDots[no];
    }
    uint32_t a = g->d32(uint32_t(pictures + uint32_t(4 * no)));
    Slice<uint8_t> code = g->mem.sub(a, a + codeBytes);
    const auto value = [&](uint8_t modrm, Slice<uint8_t> at) -> std::tuple<uint32_t, Slice<uint8_t>> {
        const uint8_t on_1 = uint8_t(modrm >> 6);
        if (on_1 == 0) {
            return {uint32_t(0), Slice<uint8_t>(at)};
        } else if (on_1 == 1) {
            return {uint32_t(uint32_t(at[0])), Slice<uint8_t>(at.from(1))};
        }
        return {uint32_t(uint32_t(at[0]) | (uint32_t(at[1]) << 8)), Slice<uint8_t>(at.from(4))};
    };
    Slice<Dot> dots{};
    uint32_t half = uint32_t(0);
    uint32_t before = uint32_t(0);
    {
        int i = 0;
        for (; i < (go::len(code) - 16); i++) {
            if ((code[i] != 0x65) || (code[i + 1] != 0x84)) {
                continue;
            }
            const auto r_2 = value(code[i + 2], code.from(i + 3));
            Slice<uint8_t> rest = std::get<1>(r_2);
            if ((rest[0] != 0x75) || (rest[2] != 0xC6)) {
                continue;
            }
            const auto r_3 = value(rest[3], rest.from(4));
            uint32_t at = std::get<0>(r_3);
            rest = std::get<1>(r_3);
            if (at < before) {
                half++;
            }
            before = at;
            dots = go::append(dots, Dot{uint32_t(((at % tableRow) * 4) + (half / 2)), uint32_t(at / tableRow), uint8_t(rest[0])});
        }
    }
    SortStableFunc(dots, [&](Dot a, Dot b) -> int { return int(a.x & 3) - int(b.x & 3); });
    g->ballDots[no] = dots;
    return dots;
}

// drawBalls draws them where they are, but not under what is above them, and
// notes the lowest one to follow (14C46h).
void Game::drawBalls() {
    Game* const g = this;
    uint32_t v = g->vars();
    int n = int(g->d16(v + ballCount));
    if (n == 0) {
        return;
    }
    const auto at = [&](int i) -> Ball { return Ball{g, uint32_t(g->d32(index(v + ballList, i, 4)))}; };
    g->p32(v + ballSeen, at(0).d32(ballX));
    for (int i = 0, n_1 = n; i < n_1; i++) {
        Ball b = at(i);
        int16_t x = go::max<int16_t>(b.s16(ballX), 0);
        int16_t y = go::max<int16_t>(b.s16(ballY), 0);
        if (((y < tableHeight) && ((n == 1) || (b.d8(ballNew) == 0))) && (uint16_t(y) >= g->d16((v + ballSeen) + 2))) {
            g->p16(v + ballSeen, uint16_t(x));
            g->p16((v + ballSeen) + 2, uint16_t(y));
        }
    }
    for (int i = 0, n_2 = n; i < n_2; i++) {
        Ball b = at(i);
        g->p32(regBall, b.a);
        g->drawBall(b);
        g->cover(b, 0x80);
    }
}

// drawBall draws one (2690Eh).
void Game::drawBall(Ball b) {
    Game* const g = this;
    uint32_t x = uint32_t(uint16_t(b.s16(ballX)));
    uint32_t y = uint32_t(uint16_t(b.s16(ballY)));
    uint32_t at = (y * tableRow) + (x / 4);
    uint32_t mask = (g->c->Base(g->d16(0xA10B)) + b.d32(ballMask)) + (at / 2);
    at += tableStart;
    uint32_t first = x & 3;
    uint32_t plane = uint32_t(4);
    for (const auto& d_ : g->ballPicture()) {
        Dot d = d_;
        uint32_t bit = (x & 7) + d.x;
        if (uint8_t(g->c->Mem[(mask + (d.y * maskRow)) + (bit / 8)] & (go::shr<uint8_t>(0x80, (bit & 7)))) != 0) {
            continue;
        }
        {
            uint32_t p = (first + d.x) & 3;
            if (p != plane) {
                plane = p;
                g->screen(p);
            }
        }
        g->put((at + (d.y * tableRow)) + ((first + d.x) / 4), d.colour);
    }
    b.p16(ballPlanes, int16_t((first << 8) | (go::shl<uint32_t>(0x11, first))));
    b.p16(ballAt, int16_t(at));
}

// eraseBall puts the table's picture back where the ball was (14DD6h).
void Game::eraseBall(Ball b) {
    Game* const g = this;
    {
        uint32_t at = uint32_t(uint16_t(b.s16(ballAt)));
        if (at != 0) {
            uint32_t picture = g->layer(pictureSelector) - tableStart;
            uint32_t first = uint32_t(b.d8(ballPlanes + 1));
            uint32_t plane = uint32_t(4);
            for (const auto& d_ : g->ballPicture()) {
                Dot d = d_;
                uint32_t p = (first + d.x) & 3;
                uint32_t to = (at + (d.y * tableRow)) + ((first + d.x) / 4);
                if (p != plane) {
                    plane = p;
                    g->screen(p);
                }
                g->put(to, g->c->Mem[(picture + (p * planeSize)) + to]);
            }
        }
    }
    g->uncover(b);
}

// cover notes that the ball is above what else is drawn (269D7h).
void Game::cover(Ball b, uint8_t value) {
    Game* const g = this;
    b.p32(ballCovered, ((uint32_t(uint16_t(b.s16(ballY))) * 4) * tableRow) + uint32_t(uint16_t(b.s16(ballX))));
    g->setCover(b, value);
}

void Game::uncover(Ball b) {
    Game* const g = this;
    g->setCover(b, 0);
}

void Game::setCover(Ball b, uint8_t value) {
    Game* const g = this;
    uint32_t cover = g->layer(coverSelector);
    uint32_t at = b.d32(ballCovered);
    for (const auto& d_ : g->ballPicture()) {
        Dot d = d_;
        uint32_t x = (at & 3) + d.x;
        g->c->Mem[(((cover + ((x & 3) * planeSize)) + (at / 4)) + (d.y * tableRow)) + (x / 4)] = value;
    }
}

// drawFlippers draws those that moved (156C4h).
void Game::drawFlippers() {
    Game* const g = this;
    uint32_t f = g->d32(g->vars() + flippersOf);
    for (int i_1 = 0; i_1 < 4; i_1++) {
        if (g->d8(f) != flipperNone) {
            int16_t turn = g->s16(f + flipperNow);
            int16_t shown = g->s16(f + flipperShown);
            if (turn != shown) {
                g->flipper(f, shown, true);
                g->p16(f + flipperShown, uint16_t(turn));
                g->flipper(f, turn, false);
            } else if (g->d8(f + flipperNear) != 0) {
                g->p8(f + flipperNear, 0);
                g->flipper(f, turn, false);
            }
        }
        f += flipperStates;
    }
}

// flipper draws one, or puts the table's picture back where it was (1572Dh,
// 15C1Ah). A picture has 16 columns for each plane. The top of a column says
// how many rows are free above it, and it ends with a 0.
void Game::flipper(uint32_t f, int16_t turn, bool erase) {
    Game* const g = this;
    constexpr int fullTurn = 120;
    constexpr int columns = 16;
    constexpr int mostRows = 55;
    int16_t angle = int16_t(g->s16(f + flipperAngle) + turn);
    if (angle >= fullTurn) {
        angle -= fullTurn;
    }
    if (angle < 0) {
        angle += fullTurn;
    }
    uint32_t outline = uint32_t(flipperReach + uint32_t(4 * uint32_t(angle)));
    uint16_t x = uint16_t(g->d16(f + flipperX) - uint16_t(g->d8(outline)));
    uint32_t y = uint32_t(g->d16(f + flipperY)) - uint32_t(g->d8(outline + 1));
    uint32_t rows = uint32_t(g->d8(outline + 2)) + 2;
    uint32_t at = (y * tableRow) + uint32_t(uint16_t(x / 4));
    uint32_t from = g->layer(f + flipperFile) + uint32_t(g->d16((f + flipperPicture) + uint32_t(2 * uint32_t(go::max<int16_t>(turn, int16_t(-turn))))));
    uint32_t picture = g->layer(pictureSelector);
    for (uint32_t plane = 0; plane < uint32_t(4); plane++) {
        g->screen(plane);
        for (uint32_t column = 0; column < uint32_t(16); column++) {
            uint32_t top = uint32_t(g->c->Mem[from + column]);
            if (top == 0) {
                continue;
            }
            {
                uint32_t row = top;
                for (; row < (top + mostRows); row++) {
                    uint8_t colour = g->c->Mem[(from + (row * columns)) + column];
                    if (colour == 0) {
                        break;
                    }
                    uint32_t to = (at + (row * tableRow)) + column;
                    if (erase) {
                        colour = g->c->Mem[(picture + (plane * planeSize)) + to];
                    }
                    g->put(uint32_t(tableStart + to), colour);
                }
            }
        }
        from += rows * columns;
    }
}

// clearBelow clears the rows there (2994Ah).
void Game::clearBelow() {
    Game* const g = this;
    constexpr int rows = 4;
    for (uint32_t plane = 0; plane < uint32_t(4); plane++) {
        g->screen(plane);
        for (uint32_t i = 0; i < uint32_t(336); i++) {
            g->put(uint32_t((tableStart + planeSize) + i), 0);
        }
    }
}

// drawRoutines are those that draw, as the original's code calls them.
std::vector<Routine> Game::drawRoutines() {
    Game* const g = this;
    const auto theBall = [=]() -> Ball { return Ball{g, uint32_t(g->d32(regBall))}; };
    return std::vector<Routine>{Routine{uint32_t(0x1048B), go::text("restFlippers"), [=]() { return g->restFlippers(); }, {}, {}}, Routine{uint32_t(0x14C46), go::text("drawBalls"), [=]() { return g->drawBalls(); }, {}, {}}, Routine{uint32_t(0x14DD6), go::text("eraseBall"), [=]() { g->eraseBall(theBall()); }, {}, {}}, Routine{uint32_t(0x156C4), go::text("drawFlippers"), [=]() { return g->drawFlippers(); }, {}, {}}, Routine{uint32_t(0x28E5D), go::text("setDrop"), [=]() { g->setDrop(g->d32(regA0), g->d8(regD0)); }, {}, {}}, Routine{uint32_t(0x28E7B), go::text("setTarget"), [=]() { g->setTarget(g->d32(regA0), g->d8(regD0)); }, {}, {}}, Routine{uint32_t(0x28EA6), go::text("drawDropTargets"), [=]() { return g->drawDropTargets(); }, {}, {}}, Routine{uint32_t(0x28F41), go::text("drawTargets"), [=]() { return g->drawTargets(); }, {}, {}}, Routine{uint32_t(0x29033), go::text("drawLamps"), [=]() { return g->drawLamps(); }, {}, {}}, Routine{uint32_t(0x29889), go::text("waitFrame"), [=]() { return g->waitFrame(); }, {}, true}, Routine{uint32_t(0x2EF7A), go::text("lamps"), [=]() { return g->lamps(); }, {}, {}}, Routine{uint32_t(0x30114), go::text("scrollShow"), [=]() { return g->scrollShow(); }, {}, {}}, Routine{uint32_t(0x301C9), go::text("scroll"), [=]() { return g->scroll(); }, {}, {}}, Routine{uint32_t(0x30784), go::text("targets"), [=]() { return g->targets(); }, {}, {}}};
}

}  // namespace port
