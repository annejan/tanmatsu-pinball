// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// layer is where a layer of the display begins in the machine's memory.
uint32_t Game::layer(uint32_t selector) {
    Game* const g = this;
    return g->c->Base(g->d16(selector));
}

void Game::clearLayer(uint32_t selector, uint8_t dot) {
    Game* const g = this;
    uint32_t a = g->layer(selector);
    Slice<uint8_t> dots = g->c->Mem.sub(a, a + (displayWidth * displayRows));
    {
        const auto& s_1 = dots;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            dots[i] = dot;
        }
    }
}

void Game::clearTexts() {
    Game* const g = this;
    g->clearLayer(textLayer, 0);
}

void Game::clearPictures() {
    Game* const g = this;
    g->clearLayer(pictureLayer, noDot);
}

// clearDisplay empties both layers (2FBA8h).
void Game::clearDisplay() {
    Game* const g = this;
    g->clearTexts();
    g->clearPictures();
}

Array<Font, 6> fonts = Array<Font, 6>{{Font{uint32_t(0x26BA0), uint32_t(0x26A70), uint32_t(0x26AAB), uint32_t(0x26EAD), uint32_t(376), uint32_t(15)}, Font{uint32_t(0x26BA0), uint32_t(0x26A70), uint32_t(0x26AAB), uint32_t(0x26EAF), uint32_t(376), uint32_t(12)}, Font{uint32_t(0x26CA1), uint32_t(0x26AD7), uint32_t(0x26B12), uint32_t(0x26EB1), uint32_t(336), uint32_t(15)}, Font{uint32_t(0x26CA1), uint32_t(0x26AD7), uint32_t(0x26B12), uint32_t(0x26EB3), uint32_t(336), uint32_t(12)}, Font{uint32_t(0x26DA2), uint32_t(0x26B3E), uint32_t(0x26B79), uint32_t(0x26EB5), uint32_t(312), uint32_t(5)}, Font{uint32_t(0x26DA2), uint32_t(0x26B3E), uint32_t(0x26B79), uint32_t(0x26EB5), uint32_t(312), uint32_t(5)}}};

// width is that of a character, if it has a picture (2726Dh).
std::tuple<uint32_t, bool> Game::width(Font* f, uint8_t ch) {
    Game* const g = this;
    uint8_t n = g->d8(f->glyphs + uint32_t(ch));
    if (n > 0x7F) {
        return {uint32_t(0), bool(false)};
    }
    return {uint32_t(uint32_t(g->d8(f->widths + uint32_t(n))) / 2), bool(true)};
}

// space is the width of a space.
uint32_t Game::space(Font* f) {
    Game* const g = this;
    return uint32_t(g->d16(f->places - 2));
}

// draw puts a character at a place in the text layer, or left of it, and
// returns where the next one goes (27289h).
uint32_t Game::draw(Font* f, uint8_t ch, uint32_t at, bool left) {
    Game* const g = this;
    if (ch == ' ') {
        if (left) {
            return at - g->space(f);
        }
        return at + g->space(f);
    }
    const auto r_1 = g->width(f, ch);
    uint32_t w = std::get<0>(r_1);
    uint8_t place = g->d8(f->places + uint32_t(uint8_t(ch - ' ')));
    if (place > 0x7F) {
        return at;
    }
    uint32_t next = (at + w) + 1;
    if (left) {
        at -= w;
        next = at - 1;
    }
    uint32_t from = g->c->Base(g->d16(f->sheet)) + uint32_t(8 * uint32_t(place));
    uint32_t to = g->layer(textLayer) + at;
    for (uint32_t i_2 = 0, n_3 = f->height; i_2 < n_3; i_2++) {
        go::copy(g->c->Mem.sub(to, to + w), g->c->Mem.from(from));
        from += f->pitch;
        to += displayWidth;
    }
    return next;
}

// style reads one.
TextStyle Game::style(uint32_t a) {
    Game* const g = this;
    return TextStyle{uint16_t(g->d16(a)), uint16_t(g->d16(a + 2)), uint16_t(g->d16(a + 4)), uint16_t(g->d16(a + 6))};
}

// write puts a text on the display.
void Game::write(TextStyle s, Slice<uint8_t> text) {
    Game* const g = this;
    if (go::len(text) == 0) {
        return;
    }
    Font* f = &fonts[s.font];
    const uint16_t on_1 = s.align;
    if (on_1 == alignLeft || on_1 == alignCentre) {
        uint32_t at = uint32_t(uint16_t(uint16_t(s.y * displayWidth) + uint16_t(s.x / 2)));
        if (s.align == alignCentre) {
            uint32_t total = uint32_t(0);
            uint8_t last = uint8_t(0);
            for (const auto& ch_ : text) {
                uint8_t ch = ch_;
                if (ch == ' ') {
                    last = uint8_t(g->space(f));
                } else {
                    {
                        const auto r_3 = g->width(f, ch);
                        uint32_t w = std::get<0>(r_3);
                        bool ok = std::get<1>(r_3);
                        if (ok) {
                            last = uint8_t(uint8_t(w) + 1);
                        } else {
                            last++;
                        }
                    }
                }
                total += uint32_t(last);
            }
            at -= total / 2;
        }
        for (const auto& ch_ : text) {
            uint8_t ch = ch_;
            at = g->draw(f, ch, at, false);
        }
    } else if (on_1 == alignRight) {
        uint32_t at = uint32_t(uint16_t(uint16_t((uint16_t(s.y + 1)) * displayWidth) - uint16_t((uint16_t((2 * displayWidth) - s.x)) / 2)));
        {
            int i = go::len(text) - 1;
            for (; i >= 0; i--) {
                at = g->draw(f, text[i], at, true);
            }
        }
    }
}

// print writes the text at a, which ends with a zero (27783h).
void Game::print(uint32_t a) {
    Game* const g = this;
    constexpr int header = 8;
    uint32_t end = a + header;
    while (g->d8(end) != 0) {
        end++;
    }
    g->write(g->style(a), g->mem.sub(a + header, end));
}

// writeNumber writes one with a comma before every three digits.
void Game::writeNumber(TextStyle s, Slice<uint8_t> digits) {
    Game* const g = this;
    while ((go::len(digits) > 1) && (digits[0] == '0')) {
        digits = digits.from(1);
    }
    Slice<uint8_t> text{};
    {
        const auto& s_1 = digits;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            uint8_t d = s_1[i];
            if ((i > 0) && (((go::len(digits) - i) % 3) == 0)) {
                text = go::append(text, ',');
            }
            text = go::append(text, d);
        }
    }
    g->write(s, text);
}

// writeDecimal writes the decimal number that ends at end (275E4h).
void Game::writeDecimal(TextStyle s, uint32_t end) {
    Game* const g = this;
    g->writeBytes(s, end, go::all(decimalBytes));
}

// writeRecord writes that of a high score, which has only two bytes in its
// second half (275D7h).
void Game::writeRecord(TextStyle s, uint32_t end) {
    Game* const g = this;
    g->writeBytes(s, end, go::list<uint32_t>({uint32_t(4), uint32_t(3), uint32_t(2), uint32_t(1), uint32_t(6), uint32_t(5)}));
}

// writeBytes writes the decimal number whose bytes are so far before end, the
// lowest first.
void Game::writeBytes(TextStyle s, uint32_t end, Slice<uint32_t> from) {
    Game* const g = this;
    Slice<uint8_t> digits = go::make<uint8_t>(0, 12);
    {
        int i = go::len(from) - 1;
        for (; i >= 0; i--) {
            uint8_t b = g->d8(end - from[i]);
            digits = go::append(go::append(digits, uint8_t('0' + uint8_t(b >> 4))), uint8_t('0' + uint8_t(b & 15)));
        }
    }
    for (const auto& d_ : digits) {
        uint8_t d = d_;
        if (d > '9') {
            return;
        }
    }
    g->writeNumber(s, digits);
}

// writeCount writes a small number.
void Game::writeCount(TextStyle s, uint16_t n) {
    Game* const g = this;
    g->writeNumber(s, AppendUint(Slice<uint8_t>{}, uint64_t(uint16_t(n & 0xFFF)), 10));
}

// writeScore writes the player's score in the corner, narrower when it is
// long (2758Bh).
void Game::writeScore() {
    Game* const g = this;
    g->writeDecimal(g->scoreStyle(TextStyle{uint16_t(320), uint16_t(2), uint16_t(1), uint16_t(alignRight)}), g->record() + 8);
}

// scoreStyle makes room for a long score.
TextStyle Game::scoreStyle(TextStyle s) {
    Game* const g = this;
    if ((s.font == 1) && (g->d16(g->record()) != 0)) {
        s.font = 3;
    }
    return s;
}

// number puts one into a text, whose digits end before end (30368h).
void Game::number(uint32_t end, uint16_t n) {
    Game* const g = this;
    n &= 0xFFF;
    for (int i_1 = 0; i_1 < 3; i_1++) {
        end--;
        g->p8(end, uint8_t('0' + uint8_t(uint16_t(n % 10))));
        {
            n /= 10;
            if (n == 0) {
                break;
            }
        }
    }
}

// textRoutines are those of this file, as the original's code calls them.
std::vector<Routine> Game::textRoutines() {
    Game* const g = this;
    constexpr int regD3 = 0x2C;
    constexpr int regD4 = 0x30;
    constexpr int regD5 = 0x34;
    const auto style = [=]() -> TextStyle { return TextStyle{uint16_t(g->d16(regD3)), uint16_t(g->d16(regD4)), uint16_t(g->d16(regD5)), uint16_t(g->d16(regD6))}; };
    return std::vector<Routine>{Routine{uint32_t(0x1010A), go::text("writeCount"), [=]() { g->writeCount(style(), g->big16(g->d32(regA0) - 2)); }, {}, {}}, Routine{uint32_t(0x1015E), go::text("writeCount (PC)"), [=]() { g->writeCount(style(), g->d16(g->d32(regA0) - 2)); }, {}, {}}, Routine{uint32_t(0x27259), go::text("clearTexts"), [=]() { return g->clearTexts(); }, {}, {}}, Routine{uint32_t(0x2758B), go::text("writeScore"), [=]() { return g->writeScore(); }, {}, {}}, Routine{uint32_t(0x275D7), go::text("writeRecord"), [=]() { g->writeRecord(style(), g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x275E4), go::text("writeDecimal"), [=]() { g->writeDecimal(style(), g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x27783), go::text("print"), [=]() { g->print(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x27CEC), go::text("clearPictures"), [=]() { return g->clearPictures(); }, {}, {}}, Routine{uint32_t(0x2FBA8), go::text("clearDisplay"), [=]() { return g->clearDisplay(); }, {}, {}}, Routine{uint32_t(0x30368), go::text("number"), [=]() { g->number(g->d32(regA0), g->d16(regD0)); }, {}, {}}};
}

}  // namespace port
