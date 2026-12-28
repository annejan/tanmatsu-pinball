// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// drawLamps draws the lamps that changed (29033h). The file has the pictures
// of the dark ones after the others. A lamp that goes dark makes the original
// skip as many lamps, so that mostly one of them goes dark in a frame.
void Game::drawLamps() {
    Game* const g = this;
    uint32_t count = g->c->R32(g->layer(lampFile));
    {
        uint32_t i = uint32_t(0);
        for (; i < count; i++) {
            uint8_t wanted = g->d8(uint32_t(lampWanted + i));
            if (wanted == g->d8(uint32_t(lampDrawn + i))) {
                continue;
            }
            g->p8(uint32_t(lampDrawn + i), wanted);
            if (wanted == 0) {
                i += count / 2;
            }
            g->lampPicture(i);
        }
    }
}

// lampPicture draws one of the lamps' pictures, whose place is in the file
// too, all in bytes of a plane (2909Fh). A 0 is no pixel.
void Game::lampPicture(uint32_t no) {
    Game* const g = this;
    Slice<uint8_t> mem = g->c->Mem;
    uint32_t file = g->layer(lampFile);
    uint32_t from = file + g->c->R32(file + uint32_t(4 * no));
    uint32_t x = g->c->R32(from);
    uint32_t y = g->c->R32(from + 4);
    uint32_t width = g->c->R32(from + 8);
    uint32_t height = g->c->R32(from + 12);
    from += 16;
    g->p32(pictureWidth, width);
    g->p32(pictureHeight, height);
    uint32_t picture = g->layer(pictureSelector);
    uint32_t cover = g->layer(coverSelector);
    for (uint32_t plane = 0; plane < uint32_t(4); plane++) {
        g->screen(plane);
        for (uint32_t row = 0, n_1 = height; row < n_1; row++) {
            uint32_t at = ((plane * planeSize) + ((y + row) * tableRow)) + x;
            for (uint32_t i = 0, n_2 = width; i < n_2; i++) {
                {
                    uint8_t colour = mem[from];
                    if (colour != 0) {
                        mem[(picture + at) + i] = colour;
                        if (mem[(cover + at) + i] == 0) {
                            g->put((uint32_t(tableStart + at) - (plane * planeSize)) + i, colour);
                        }
                    }
                }
                from++;
            }
        }
    }
}

// drawPicture draws a target's, whose place counts pixels (29265h). FFh is no
// pixel.
void Game::drawPicture(uint32_t no, uint32_t x, uint32_t y) {
    Game* const g = this;
    Slice<uint8_t> mem = g->c->Mem;
    uint32_t file = g->layer(targetFile);
    uint32_t from = file + g->c->R32(file + uint32_t(4 * no));
    uint32_t width = g->c->R32(from);
    uint32_t height = g->c->R32(from + 4);
    from += 8;
    g->p32(pictureWidth, width);
    g->p32(pictureHeight, height);
    uint32_t picture = g->layer(pictureSelector);
    uint32_t cover = g->layer(coverSelector);
    for (uint32_t column = 0; column < uint32_t(4); column++) {
        uint32_t plane = (x + column) & 3;
        g->screen(plane);
        for (uint32_t row = 0, n_1 = height; row < n_1; row++) {
            uint32_t at = (((y + row) * tableRow) + (x / 4)) + (((x & 3) + column) / 4);
            for (uint32_t i = 0, n_2 = width / 4; i < n_2; i++) {
                {
                    uint8_t colour = mem[from];
                    if (colour != 0xFF) {
                        mem[((picture + (plane * planeSize)) + at) + i] = colour;
                        if (mem[((cover + (column * planeSize)) + at) + i] == 0) {
                            g->put(uint32_t(tableStart + at) + i, colour);
                        }
                    }
                }
                from++;
            }
        }
    }
}

// setTarget has one drawn, lit or not (28E7Bh).
void Game::setTarget(uint32_t a, uint8_t lit) {
    Game* const g = this;
    uint32_t t = uint32_t(targetWanted + uint32_t(8 * g->d32(a + lightNo)));
    g->p8(t + 1, lit);
    g->p16(t + 2, uint16_t(g->d32(a + lightX)));
    g->p16(t + 4, uint16_t(g->d32(a + lightY)));
}

// drawTargets draws those that changed (28F41h).
void Game::drawTargets() {
    Game* const g = this;
    for (uint32_t i = 0; i < uint32_t(100); i++) {
        uint32_t t = uint32_t(targetWanted + uint32_t(8 * i));
        uint8_t lit = g->d8(t + 1);
        if (g->d8(t) == lit) {
            continue;
        }
        g->p8(t, lit);
        uint32_t no = uint32_t(2 * i);
        if (lit != 0) {
            no--;
        }
        g->drawPicture(no, uint32_t(g->d16(t + 2)), uint32_t(g->d16(t + 4)));
    }
}

// setDrop has a drop target put down or up (28E5Dh).
void Game::setDrop(uint32_t t, uint8_t down) {
    Game* const g = this;
    uint32_t a = uint32_t(dropWanted + uint32_t(8 * uint32_t(g->d16(t + dropNumber))));
    g->p8(a, down);
    g->p32(a + 2, t);
}

// drawDropTargets draws those that changed, and puts them in the balls' way or
// out of it (28EA6h).
void Game::drawDropTargets() {
    Game* const g = this;
    for (uint32_t i = 0; i < uint32_t(100); i++) {
        uint32_t a = uint32_t(dropWanted + uint32_t(8 * i));
        uint8_t down = g->d8(a);
        if (down == g->d8(a + 1)) {
            continue;
        }
        g->p8(a + 1, down);
        uint32_t t = g->d32(a + 2);
        {
            uint32_t n = g->d32(t + dropPicture);
            if (n != 0) {
                g->drawPicture(uint32_t(2 * n) - uint32_t(uint8_t(down & 1)), g->d32(t + dropX), g->d32(t + dropY));
            }
        }
        {
            uint16_t w = g->d16(t + dropShapeWidth);
            if (w != 0) {
                g->p32(pictureWidth, uint32_t(w));
            }
        }
        g->shapeDrop(t, down != 0);
    }
}

// shapeDrop takes the target's solid pixels out of its layer or puts them back
// (2942Ch).
void Game::shapeDrop(uint32_t t, bool down) {
    Game* const g = this;
    constexpr int tableShape = 0x28AA;
    constexpr int rampShape = 0x28C2;
    uint32_t bytes = g->d32(pictureWidth) / 8;
    const uint32_t on_1 = bytes;
    if (on_1 == 2 || on_1 == 3 || on_1 == 4 || on_1 == 6) {
    } else {
        return;
    }
    uint32_t shape = uint32_t(10434);
    if (g->d32(t + dropTable) == 1) {
        shape = tableShape;
    }
    uint32_t to = g->d32(g->vars() + shape) + g->d32(t + dropShift);
    uint32_t file = g->layer(shapeFile);
    uint32_t from = file + g->c->R32(file + uint32_t(4 * g->d32(t + dropShape)));
    uint32_t shift = g->d32(t + dropBits);
    for (uint32_t i_2 = 0, n_3 = g->d32(pictureHeight); i_2 < n_3; i_2++) {
        for (uint32_t i = 0, n_4 = bytes; i < n_4; i++) {
            uint16_t bits = go::shr<uint16_t>(uint16_t(uint16_t(g->c->Mem[from]) << 8), shift);
            from++;
            {
                const auto& s_5 = Array<uint8_t, 2>{{uint8_t(uint8_t(uint16_t(bits >> 8))), uint8_t(uint8_t(bits))}};
                for (int n_6i = 0, n_6 = go::len(s_5); n_6i < n_6; n_6i++) {
                    int k = n_6i;
                    (void)k;
                    uint8_t b = s_5[k];
                    uint32_t at = (to + i) + uint32_t(k);
                    if (down) {
                        g->p8(at, uint8_t(g->d8(at) & ~b));
                    } else {
                        g->p8(at, uint8_t(g->d8(at) | b));
                    }
                }
            }
        }
        to += maskRow;
    }
}

}  // namespace port
