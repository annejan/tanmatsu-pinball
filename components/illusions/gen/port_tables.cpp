// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// By where the module's routine is that counts the bonus.
go::Map<uint32_t, ModuleData*> modules = go::Map<uint32_t, ModuleData*>{{0x37AD, new ModuleData{BonusData{uint32_t(0x11F75), uint32_t(0x3D5C), uint32_t(0x3D86), uint32_t(0x3DBA), true, uint32_t(0x3D5E), uint32_t(0x5750), uint32_t(0x3D94), uint32_t(0x3DA8)}, uint32_t(0xB6), uint32_t(0x9A4E), uint32_t(0x9B25), {}, [](Module m) { m.keepLamps(0x4502, 0x942E); }, [](Module m) -> VideoGame { return Shooting{m, uint32_t(m.base + 0xA19F)}; }}}, {0x381D, new ModuleData{BonusData{uint32_t(0x1A910), uint32_t(0x3DBB), uint32_t(0x3DE6), uint32_t(0x3E1A), true, {}, {}, uint32_t(0x3DF4), uint32_t(0x3E08)}, uint32_t(0xBB), uint32_t(0x9A10), uint32_t(0x9B68), [](Module m) { Choice{m, uint32_t(m.base + 0x9D88)}.reset(); }, [](Module m) {
    m.keepLamps(0x40AA, 0x994A);
    Choice c = Choice{m, uint32_t(m.base + 0x9D88)};
    c.colours(c.now());
}, [](Module m) -> VideoGame { return Choice{m, uint32_t(m.base + 0x9D88)}; }}}, {0x370D, new ModuleData{BonusData{uint32_t(0x1EDD3), uint32_t(0x3CB4), uint32_t(0x3CDE), uint32_t(0x3D12), {}, uint32_t(0x3CB6), uint32_t(0x494C), uint32_t(0x3CEC), uint32_t(0x3D00)}, uint32_t(0xB6), {}, {}, {}, {}, {}}}, {0x36D1, new ModuleData{BonusData{uint32_t(0x195B1), uint32_t(0x3C05), uint32_t(0x3C30), uint32_t(0x3C64), true, uint32_t(0x3C07), uint32_t(0x55FC), uint32_t(0x3C3E), uint32_t(0x3C52)}, uint32_t(0xB6), uint32_t(0x97ED), uint32_t(0x9878), {}, {}, [](Module m) -> VideoGame { return Corridor{m, uint32_t(m.base + 0xACB6)}; }}}};

uint32_t Module::at(uint32_t offset) {
    Module m = *this;
    return m.base + offset;
}

// keepLamps lights the lamps of the bonus factor that the player has kept, one
// for each two, and sets their counter to it.
void Module::keepLamps(uint32_t counter, uint32_t lamp) {
    Module m = *this;
    uint32_t v = m.game_->vars();
    uint16_t n = m.game_->d16(m.game_->record() + bonusTimes);
    if (n == 0) {
        return;
    }
    uint32_t player = uint32_t(m.game_->d16(v + playerBit));
    m.game_->p16((m.at(counter) + counterNow) + uint32_t(2 * player), uint16_t(n / 2));
    m.game_->p16((m.at(counter) + counterAll) + uint32_t(2 * player), uint16_t(n / 2));
    {
        uint32_t l = m.at(lamp);
        for (; n != 0; n -= 2) {
            m.game_->set(l + lampOnToo, m.game_->d8(v + port::playerMask));
            l = m.game_->d32(l + lampNext);
        }
    }
}

// showCount shows the bonus with its factor, the combos and the sum, which it
// leaves in bonusSum.
void Module::showCount(BonusData d) {
    Module m = *this;
    constexpr int flashes = 8;
    TextStyle points = TextStyle{uint16_t(158), uint16_t(10), uint16_t(4), uint16_t(alignCentre)};
    uint32_t v = m.game_->vars();
    m.game_->effect(m.at(d.music));
    uint32_t sum = v + bonusSum;
    m.game_->p32(sum - 8, m.game_->d32((v + bonusScore) - 8));
    m.game_->p32(sum - 4, m.game_->d32((v + bonusScore) - 4));
    uint32_t flash = m.at(d.flash);
    m.game_->p8(flash, 0);
    m.game_->p8(flash + 1, flashes);
    if ((m.game_->d32(sum - 8) != 0) || (m.game_->d32(sum - 4) != 0)) {
        for (;;) {
            m.game_->clearDisplay();
            m.game_->writeDecimal(points, m.game_->record() + bonusEnd);
            m.game_->print(m.at(d.bonus));
            if (m.game_->d8(flash) == 0) {
                m.showTimes(d);
            }
            m.game_->showBonus(10);
            m.game_->p8(flash, uint8_t(~m.game_->d8(flash)));
            uint8_t left = uint8_t(m.game_->d8(flash + 1) - 1);
            m.game_->p8(flash + 1, left);
            if (left == 0) {
                break;
            }
        }
    }
    m.game_->clearDisplay();
    if (d.combos != 0) {
        {
            uint16_t n = m.game_->d16(m.at(d.combos) + uint32_t(2 * uint32_t(m.game_->d16(v + playerBit))));
            if (n != 0) {
                m.countCombos(m.at(d.digits), n);
                m.game_->writeDecimal(points, m.at(d.digits) + comboStyle);
                m.game_->showBonus(100);
            }
        }
    }
    m.game_->clearDisplay();
    if ((m.game_->d32(sum - 8) == 0) && (m.game_->d32(sum - 4) == 0)) {
        m.game_->print(m.at(d.none));
        m.game_->showBonus(150);
        return;
    }
    m.game_->print(m.at(d.total));
    m.game_->writeDecimal(points, sum);
    m.game_->showBonus(100);
}

// showTimes writes the factor on both sides.
void Module::showTimes(BonusData d) {
    Module m = *this;
    int n = int(m.game_->s16(m.game_->record() + bonusTimes));
    if (d.half) {
        n = (int(uint16_t(n)) / 2) - 1;
    } else {
        n -= 2;
    }
    if (n < 0) {
        return;
    }
    uint32_t text = m.game_->d32(index(m.at(d.times), n, 4));
    for (const auto& x_ : go::list<uint16_t>({uint16_t(40), uint16_t(280)})) {
        uint16_t x = x_;
        m.game_->p16(text, x);
        m.game_->print(text);
    }
}

// countCombos adds what n of them are worth and writes how many there are.
void Module::countCombos(uint32_t at, uint16_t n) {
    Module m = *this;
    m.game_->p32(at + comboEach, 0);
    m.game_->p32((at + comboEach) + 4, 0);
    for (uint16_t i_1 = 0, n_2 = n; i_1 < n_2; i_1++) {
        m.game_->addDecimal(at + comboStyle, at + comboEach);
    }
    m.game_->addDecimal(m.game_->vars() + bonusSum, at + comboStyle);
    constexpr int digits = 4;
    for (uint32_t i = 0; i < uint32_t(4); i++) {
        m.game_->p8(at + i, '0');
    }
    m.game_->number(at + digits, n);
    uint32_t first = uint32_t(0);
    while ((first < digits) && (m.game_->d8(at + first) == '0')) {
        first++;
    }
    Slice<uint8_t> text = go::appendAll(go::list<uint8_t>({}), m.game_->mem.sub(at + first, at + digits));
    text = go::appendAll(text, go::text(" COMBO"));
    if (n != 1) {
        text = go::append(text, 'S');
    }
    go::copy(m.game_->mem.from(at + comboText), go::append(text, 0));
    m.game_->print(at + comboStyle);
}

}  // namespace port
