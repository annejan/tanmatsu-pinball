// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// outline is how far a flipper at an angle is left of its axis and above it,
// and how many rows it has.
std::tuple<uint16_t, uint16_t, uint16_t> Game::outline(uint32_t angle) {
    Game* const g = this;
    uint16_t left{};
    uint16_t above{};
    uint16_t rows{};
    uint32_t a = uint32_t(flipperReach + uint32_t(4 * angle));
    return {uint16_t(uint16_t(g->d8(a))), uint16_t(uint16_t(g->d8(a + 1))), uint16_t(uint16_t(g->d8(a + 2)))};
}

// angles lists those of a flipper, from its rest to the other end.
Slice<uint32_t> Game::angles(uint32_t f) {
    Game* const g = this;
    uint32_t angle = uint32_t(g->d16(f + flipperAngle));
    uint32_t stop = uint32_t(g->d16(f + flipperStop));
    uint32_t step = uint32_t(1);
    if (g->d16(f + flipperRight) != 0) {
        step = flipperFull - 1;
    }
    Slice<uint32_t> list = go::list<uint32_t>({uint32_t(angle)});
    while (angle != stop) {
        angle = (angle + step) % flipperFull;
        list = go::append(list, angle);
    }
    return list;
}

bool Game::eachFlipper(std::function<bool(uint32_t)> do_) {
    Game* const g = this;
    uint32_t f = g->d32(g->vars() + flippersOf);
    for (int i_1 = 0; i_1 < 4; i_1++) {
        if ((g->d8(f) != flipperNone) && (!do_(f))) {
            return false;
        }
        f += flipperStates;
    }
    return true;
}

// loadFlippers makes the pictures and shapes of them all (15030h).
bool Game::loadFlippers() {
    Game* const g = this;
    constexpr int name = 0x1503A;
    {
        const auto r_1 = g->load(name, flipperData);
        bool ok = std::get<1>(r_1);
        if (!ok) {
            return false;
        }
    }
    g->keepSelector(g->d16(flipperData));
    return g->eachFlipper([&](uint32_t a0) { return g->boundFlipper(a0); }) && g->eachFlipper([&](uint32_t a0) { return g->makeFlipper(a0); });
}

// boundFlipper notes the box around each place, for the balls, and gets the
// memory (150B0h).
bool Game::boundFlipper(uint32_t f) {
    Game* const g = this;
    constexpr int near_ = 16;
    constexpr int moreRows = 50;
    constexpr int noteBytes = 8;
    uint32_t box = f + flipperBox;
    uint32_t next = uint32_t(8);
    if (g->d16(f + flipperRight) != 0) {
        const uint32_t v_1 = f + 0x1EA;
        const uint32_t v_2 = uint32_t(0xFFFFFFF8u);
        box = v_1;
        next = v_2;
    }
    uint32_t total = uint32_t(50);
    for (const auto& angle_ : g->angles(f)) {
        uint32_t angle = angle_;
        const auto r_4 = g->outline(angle);
        uint16_t left = std::get<0>(r_4);
        uint16_t above = std::get<1>(r_4);
        uint16_t rows = std::get<2>(r_4);
        uint16_t x = uint16_t(g->d16(f + flipperX) - left);
        uint16_t y = uint16_t(g->d16(f + flipperY) - above);
        g->p16(box, uint16_t(x - near_));
        g->p16(box + 2, uint16_t(y - near_));
        g->p16(box + 4, g->d16(f + flipperBounds));
        g->p16(box + 6, uint16_t(y + rows));
        box += next;
        total += uint32_t(rows);
    }
    if (!g->allocate(f + flipperFile, (total * 4) * pictureColumns)) {
        return false;
    }
    g->keepSelector(g->d16(f + flipperFile));
    constexpr int shapes = 0x15279;
    uint32_t size = (total * 4) * shapeRow;
    g->p32(f + flipperSize, size);
    if (!g->allocate(shapes, size)) {
        return false;
    }
    g->keepSelector(g->d16(shapes));
    g->p32(f + flipperImage, g->offset(g->d16(shapes)));
    return true;
}

// makeFlipper makes the pictures for all places of one (1527Fh).
bool Game::makeFlipper(uint32_t f) {
    Game* const g = this;
    uint32_t picture = uint32_t(0);
    uint32_t shape = uint32_t(g->d16(f + flipperImages)) * shapeRow;
    {
        const auto& s_1 = g->angles(f);
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            uint32_t angle = s_1[i];
            g->p16((f + flipperPicture) + uint32_t(2 * uint32_t(i)), uint16_t(picture));
            Slice<Array<uint8_t, 64>> dots = g->flipperDots(angle);
            picture += g->makePicture(f, angle, picture, dots);
            shape += g->makeShape(f, angle, shape, dots);
            g->p16(((f + flipperImages) + 2) + uint32_t(2 * uint32_t(i)), uint16_t(shape / shapeRow));
        }
    }
    return true;
}

// flipperDots gives the colours of a flipper at an angle, 0 for none, by rows.
Slice<Array<uint8_t, 64>> Game::flipperDots(uint32_t angle) {
    Game* const g = this;
    uint32_t at = g->layer(flipperData);
    for (uint32_t a = 0, n_1 = angle; a < n_1; a++) {
        const auto r_2 = g->outline(a);
        uint16_t rows = std::get<2>(r_2);
        at += (uint32_t(uint16_t(rows + spareRows)) * 4) * fileRow;
    }
    const auto r_3 = g->outline(angle);
    uint16_t rows = std::get<2>(r_3);
    Slice<Array<uint8_t, 64>> dots = go::make<Array<uint8_t, 64>>(uint16_t(rows + 1));
    {
        const auto& s_4 = dots;
        for (int n_5i = 0, n_5 = go::len(s_4); n_5i < n_5; n_5i++) {
            int y = n_5i;
            (void)y;
            for (uint32_t x = 0; x < uint32_t(64); x++) {
                for (uint32_t bit = 0; bit < uint32_t(4); bit++) {
                    dots[y][x] |= go::shl<uint8_t>(uint8_t((go::shl<uint8_t>(g->c->Mem[(at + (bit * fileRow)) + (x / 8)], (x & 7))) >> 7), bit);
                }
            }
            at += 4 * fileRow;
        }
    }
    return dots;
}

// makePicture writes the picture for one place at offset at of the flipper's
// file, in the form that flipper draws, and returns its size (153B7h, 1549Eh).
uint32_t Game::makePicture(uint32_t f, uint32_t angle, uint32_t at, Slice<Array<uint8_t, 64>> dots) {
    Game* const g = this;
    const auto r_1 = g->outline(angle);
    uint16_t left = std::get<0>(r_1);
    uint16_t above = std::get<1>(r_1);
    uint16_t rows = std::get<2>(r_1);
    uint32_t x = uint32_t(uint16_t(g->d16(f + flipperX) - left));
    uint32_t y = uint32_t(uint16_t(g->d16(f + flipperY) - above));
    Slice<uint8_t> table = g->c->Mem.from(g->layer(pictureSelector));
    Slice<uint8_t> to = g->c->Mem.from(g->layer(f + flipperFile) + at);
    uint32_t size = uint32_t(uint16_t(rows + spareRows)) * pictureColumns;
    for (uint32_t plane = 0; plane < uint32_t(4); plane++) {
        for (uint32_t row = 0, n_2 = uint32_t(uint16_t(rows + spareRows)); row < n_2; row++) {
            for (uint32_t column = 0; column < uint32_t(16); column++) {
                uint8_t colour = uint8_t(0);
                {
                    uint32_t dot = (((x & ~3) + uint32_t(4 * column)) + plane) - x;
                    if ((dot < fileWidth) && (row < uint32_t(go::len(dots)))) {
                        colour = dots[row][dot];
                    }
                }
                if (colour == table[(((plane * planeSize) + ((y + row) * tableRow)) + (x / 4)) + column]) {
                    colour = 0;
                }
                if ((colour != 0) && (to[column] == 0)) {
                    to[column] = uint8_t(row);
                }
                if ((row > 0) || (colour != 0)) {
                    to[(row * pictureColumns) + column] = colour;
                }
            }
        }
        to = to.from(size);
    }
    return uint32_t(4 * size);
}

// makeShape writes the shape for one place, one bit for each pixel, and
// returns its size (16494h).
uint32_t Game::makeShape(uint32_t f, uint32_t angle, uint32_t at, Slice<Array<uint8_t, 64>> dots) {
    Game* const g = this;
    const auto r_1 = g->outline(angle);
    uint16_t left = std::get<0>(r_1);
    uint16_t above = std::get<1>(r_1);
    uint16_t x = uint16_t(uint16_t(g->d16(f + flipperX) - left) - shapeEdge);
    uint16_t y = uint16_t(uint16_t(g->d16(f + flipperY) - above) - shapeEdge);
    uint32_t from = g->d32(f + flipperShape) + uint32_t(uint16_t(uint16_t(y * maskRow) + uint16_t(int16_t(int16_t(x) >> 3))));
    uint32_t to = g->d32(f + flipperImage) + at;
    uint32_t rows = uint32_t(go::len(dots) + (2 * shapeEdge));
    for (uint32_t row = 0, n_2 = rows; row < n_2; row++) {
        for (uint32_t i = 0; i < uint32_t(16); i++) {
            uint16_t bits = g->big16((from + (row * maskRow)) + i);
            g->p8((to + (row * shapeRow)) + i, uint8_t(uint16_t((go::shl<uint16_t>(bits, (uint16_t(x & 7)))) >> 8)));
        }
        if ((row < shapeEdge) || (row >= (rows - shapeEdge))) {
            continue;
        }
        {
            const auto& s_3 = dots[row - shapeEdge];
            for (int n_4i = 0, n_4 = go::len(s_3); n_4i < n_4; n_4i++) {
                int i = n_4i;
                (void)i;
                uint8_t colour = s_3[i];
                if (colour != 0) {
                    i += shapeEdge;
                    uint32_t a = (to + (row * shapeRow)) + uint32_t(i / 8);
                    g->p8(a, uint8_t(g->d8(a) | (go::shr<uint8_t>(0x80, (i & 7)))));
                }
            }
        }
    }
    return rows * shapeRow;
}

}  // namespace port
