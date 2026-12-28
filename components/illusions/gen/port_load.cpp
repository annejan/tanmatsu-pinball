// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

void Game::service(uint8_t n, uint8_t function) {
    Game* const g = this;
    g->c->SetAH(function);
    g->c->Int(n);
}

// load reads the file with the name at name, and puts its selector at to.
std::tuple<uint32_t, bool> Game::load(uint32_t name, uint32_t to) {
    Game* const g = this;
    uint32_t size{};
    bool ok{};
    g->c->EDX = name;
    g->service(pmaxFiles, loadFile);
    if (g->c->CF) {
        return {uint32_t(0), bool(false)};
    }
    g->p16(to, g->c->AX());
    return {uint32_t(g->c->EDX), bool(true)};
}

// allocate gets cleared memory, and puts its selector at to.
bool Game::allocate(uint32_t to, uint32_t size) {
    Game* const g = this;
    g->c->EBX = size;
    g->service(pmaxMemory, allocateBlock);
    if (g->c->CF) {
        return false;
    }
    g->p16(to, g->c->AX());
    return true;
}

void Game::free(uint16_t selector) {
    Game* const g = this;
    g->c->SetBX(selector);
    g->service(pmaxMemory, freeBlock);
}

// offset is where a selector's memory lies in the program's data segment.
uint32_t Game::offset(uint16_t selector) {
    Game* const g = this;
    return g->c->Base(selector) - g->c->DSB;
}

void Game::clearLists() {
    Game* const g = this;
    go::clear(g->mem.from(selectorList).sub(0, listBytes));
    g->p32(selectorsEnd, selectorList);
    go::clear(g->mem.from(blockList).sub(0, listBytes));
    g->p32(blocksEnd, blockList);
}

void Game::keepSelector(uint16_t s) {
    Game* const g = this;
    uint32_t end = g->d32(selectorsEnd);
    g->p16(end, s);
    g->p32(selectorsEnd, end + 2);
}

void Game::keepBlock(uint32_t address) {
    Game* const g = this;
    uint32_t end = g->d32(blocksEnd);
    g->p32(end, address);
    g->p32(blocksEnd, end + 4);
}

void Game::freeLists() {
    Game* const g = this;
    {
        uint32_t a = g->d32(selectorsEnd);
        while (a > selectorList) {
            a -= 2;
            g->free(g->d16(a));
        }
    }
    {
        uint32_t a = g->d32(blocksEnd);
        while (a > blockList) {
            a -= 4;
            g->c->EBX = g->d32(a);
            g->service(pmaxMemory, freeFlat);
        }
    }
}

// tableDigits are where a file's name has the number of the table.
Array<uint32_t, 8> tableDigits = Array<uint32_t, 8>{{uint32_t(0xBBAD), uint32_t(0x98DD), uint32_t(0x98F1), uint32_t(0x27927), uint32_t(0x28CE9), uint32_t(0x28E31), uint32_t(0x28E4B), uint32_t(0xB1A3)}};

// playTable loads the table, plays until the player leaves it, and frees
// everything (A323h). The original works on copies of its selectors
// meanwhile.
void Game::playTable(uint8_t table) {
    Game* const g = this;
    CPU* c = g->c;
    uint16_t data = c->DS;
    uint16_t code = c->CS;
    const auto duplicate = [&](uint16_t selector) -> uint16_t {
        c->SetBX(selector);
        c->SetDX(0);
        c->ECX = 0xFFFFFFFFu;
        g->service(pmaxSystem, copySelector);
        return c->AX();
    };
    g->p16(dataCopy, duplicate(data));
    c->SetDS(g->d16(dataCopy));
    uint16_t codeCopy = duplicate(code);
    c->SetCS(codeCopy);
    if (g->loadTable(table)) {
        g->tableLoop();
        g->fadeOut();
        g->releaseKeyboard();
        g->stopDriver();
        g->saveScores();
        g->freeTable();
    }
    c->SetCS(code);
    c->SetDS(data);
    c->SetES(0);
    c->SetFS(0);
    c->SetGS(0);
    for (const auto& s_ : go::list<uint16_t>({uint16_t(g->d16(driverFile)), uint16_t(g->d16(dataCopy)), uint16_t(codeCopy)})) {
        uint16_t s = s_;
        c->SetBX(s);
        g->service(pmaxSystem, dropSelector);
    }
}

// loadTable gets everything ready but the colours (A39Ch).
bool Game::loadTable(uint8_t table) {
    Game* const g = this;
    constexpr int covered = (4 * tableRow) * (tableHeight + 25);
    constexpr int rows = 600;
    constexpr int rowSize = tableRow / 2;
    g->service(pmaxSystem, videoMemory);
    g->p16(videoSelector, g->c->AX());
    g->clearLists();
    g->takeKeyboard();
    g->p32(regVars, variables);
    for (const auto& a_ : tableDigits) {
        uint32_t a = a_;
        g->p8(a, uint8_t('0' + table));
    }
    g->p16(tableIndex, uint16_t(uint8_t(table - 1)));
    g->p8(tableNumber, table);
    for (uint32_t i = 0; i < uint32_t(600); i++) {
        g->p16(uint32_t((variables + cellRows) + uint32_t(2 * i)), uint16_t(i * rowSize));
    }
    g->p16(displayStart, 0);
    g->startDriver();
    constexpr int gamesName = 0xB19B;
    bool ok = g->allocate(coverSelector, covered);
    if (ok && (table != noVideoGame)) {
        uint32_t size{};
        const auto r_2 = g->load(gamesName, videoGames);
        size = std::get<0>(r_2);
        ok = std::get<1>(r_2);
        g->p32(videoGames + 2, size);
    }
    if (((!ok) || (!g->loadDisplay())) || (!g->loadModule())) {
        return false;
    }
    g->takeOptions();
    g->takeScores();
    g->setMode();
    g->measureRefresh();
    g->setColours(0);
    if (!g->drawTable()) {
        return false;
    }
    if (g->d8(optionMode) == mode320) {
        constexpr int modeControl = 0x10;
        constexpr int split = 0x61;
        g->attribute(modeControl, split);
        g->attribute(0x13, 4);
    }
    g->displayColours(0xBA83);
    g->setBalls();
    g->setFlippers();
    if ((!g->loadPictures()) || (!g->loadFlippers())) {
        return false;
    }
    g->limitBalls();
    return true;
}

// freeTable frees what loadTable got, in the original's order.
void Game::freeTable() {
    Game* const g = this;
    uint8_t table = g->d8(tableNumber);
    Slice<uint32_t> list = go::list<uint32_t>({uint32_t(lampFile), uint32_t(targetFile)});
    if (table != noDropShapes) {
        list = go::append(list, shapeFile);
    }
    for (uint32_t i = 0; i < uint32_t(5); i++) {
        list = go::append(list, uint32_t(fontSheet + uint32_t(2 * i)));
    }
    list = go::append(go::append(go::append(go::append(go::append(list, textLayer), textKept), animFile), pictureLayer), pictureKept);
    if (table != noVideoGame) {
        list = go::append(list, videoGames);
    }
    for (const auto& a_ : go::append(go::append(go::append(go::append(list, pictureSelector), tableModule), coverSelector), moduleRelocs)) {
        uint32_t a = a_;
        g->free(g->d16(a));
    }
    g->freeLists();
}

void Game::takeKeyboard() {
    Game* const g = this;
    CPU* c = g->c;
    c->SetBL(keyboard);
    g->service(pmaxSystem, getVector);
    g->p32(keysBefore, c->EDX);
    g->p16(keysBefore + 4, c->ES);
    g->setKeyboard(c->CS, tableKeys);
    g->p8(nothingHeld, 0xFF);
}

void Game::releaseKeyboard() {
    Game* const g = this;
    g->setKeyboard(g->d16(keysBefore + 4), g->d32(keysBefore));
}

void Game::setKeyboard(uint16_t selector, uint32_t address) {
    Game* const g = this;
    g->c->SetBL(keyboard);
    g->c->SetES(selector);
    g->c->EDX = address;
    g->service(pmaxSystem, setVector);
}

// loadDisplay gets the display's layers, fonts and animations (2833Eh).
bool Game::loadDisplay() {
    Game* const g = this;
    constexpr int videoCopy = 0x27D08;
    constexpr int animSize = 0x278D4;
    constexpr int animName = 0x2791F;
    g->service(pmaxSystem, videoMemory);
    g->p16(videoCopy, g->c->AX());
    for (const auto& layer_ : go::list<uint32_t>({uint32_t(textLayer), uint32_t(textKept), uint32_t(pictureLayer), uint32_t(pictureKept)})) {
        uint32_t layer = layer_;
        if (!g->allocate(layer, displayWidth * displayRows)) {
            return false;
        }
    }
    Array<uint32_t, 5> names = Array<uint32_t, 5>{{uint32_t(0x26EF7), uint32_t(0x26F4C), uint32_t(0x26FA1), uint32_t(0x26FF6), uint32_t(0x27046)}};
    {
        const auto& s_2 = names;
        for (int n_3i = 0, n_3 = go::len(s_2); n_3i < n_3; n_3i++) {
            int i = n_3i;
            (void)i;
            uint32_t name = s_2[i];
            const auto r_4 = g->load(name, uint32_t(fontFiles + uint32_t(2 * uint32_t(i))));
            uint32_t size = std::get<0>(r_4);
            bool ok = std::get<1>(r_4);
            if (!ok) {
                return false;
            }
            g->p32(uint32_t(fontSizes + uint32_t(4 * uint32_t(i))), size);
        }
    }
    for (uint32_t i = 0; i < uint32_t(5); i++) {
        if (!g->expandFont(uint32_t(fontFiles + uint32_t(2 * i)), g->d32(uint32_t(fontSizes + uint32_t(4 * i))), uint32_t(fontSheet + uint32_t(2 * i)))) {
            return false;
        }
    }
    const auto r_5 = g->load(animName, animFile);
    uint32_t size = std::get<0>(r_5);
    bool ok = std::get<1>(r_5);
    g->p32(animSize, size);
    g->clearDisplay();
    return ok;
}

// expandFont makes a byte of each dot, which has two bits in the file. Only
// the first one counts (270ADh).
bool Game::expandFont(uint32_t file, uint32_t size, uint32_t sheet) {
    Game* const g = this;
    if (!g->allocate(sheet, uint32_t(4 * size))) {
        return false;
    }
    Slice<uint8_t> from = g->c->Mem.from(g->layer(file)).sub(0, size);
    Slice<uint8_t> to = g->c->Mem.from(g->layer(sheet));
    {
        const auto& s_1 = from;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            uint8_t b = s_1[i];
            for (int j = 0; j < 4; j++) {
                if (uint8_t((go::shl<uint8_t>(b, (int(2 * j)))) & 0x80) != 0) {
                    to[int(4 * i) + j] = 0xFF;
                }
            }
        }
    }
    g->free(g->d16(file));
    return true;
}

// loadModule loads the table's module (B3F5h). It begins with pointers, which
// the program takes over. Some of them are to the name of a file instead.
bool Game::loadModule() {
    Game* const g = this;
    constexpr int name = 0xBBA3;
    constexpr int extension = 0xBBAF;
    constexpr int size = 0xA10F;
    constexpr int pointers = 0xF3E4;
    constexpr int count = 45;
    constexpr uint32_t isName = 0x80000000u;
    constexpr int twoNames = 1 << 30;
    go::copy(g->mem.from(extension), go::text("bpc"));
    const auto r_1 = g->load(name, tableModule);
    uint32_t n = std::get<0>(r_1);
    bool ok = std::get<1>(r_1);
    if (!ok) {
        return false;
    }
    g->p32(size, n);
    uint32_t base = g->offset(g->d16(tableModule));
    g->p32(moduleBase, base);
    go::copy(g->mem.from(extension), go::text("rel"));
    {
        const auto r_2 = g->load(name, moduleRelocs);
        n = std::get<0>(r_2);
        ok = std::get<1>(r_2);
        if (!ok) {
            return false;
        }
    }
    uint32_t list = g->offset(g->d16(moduleRelocs));
    const auto relocated = [&](std::function<void(uint32_t)> f) {
        for (uint32_t i = 0, n_3 = n / 4; i < n_3; i++) {
            f(base + g->d32(list + uint32_t(4 * i)));
        }
    };
    relocated([&](uint32_t at) { g->p32(at, g->d32(at) + base); });
    for (uint32_t i = 0; i < uint32_t(45); i++) {
        uint32_t p = g->d32(base + uint32_t(4 * i));
        if ((p & isName) != 0) {
            uint32_t names = p & ~uint32_t(0xC0000000u);
            {
                const auto r_4 = g->loadPart(names, (p & twoNames) != 0);
                p = std::get<0>(r_4);
                ok = std::get<1>(r_4);
                if (!ok) {
                    return false;
                }
            }
            relocated([&](uint32_t at) {
                if (g->d32(at) == names) {
                    g->p32(at, p);
                }
            });
        }
        g->p32(uint32_t(pointers + uint32_t(4 * i)), p);
    }
    return true;
}

// loadPart loads a file of the module's, or puts two together, whose names
// follow each other. It returns where it lies.
std::tuple<uint32_t, bool> Game::loadPart(uint32_t name, bool two) {
    Game* const g = this;
    constexpr int first = 0xB721;
    constexpr int second = 0xB723;
    const auto r_1 = g->load(name, first);
    uint32_t size = std::get<0>(r_1);
    bool ok = std::get<1>(r_1);
    if (!ok) {
        return {uint32_t(0), bool(false)};
    }
    if (!two) {
        g->keepSelector(g->d16(first));
        return {uint32_t(g->offset(g->d16(first))), bool(true)};
    }
    while (g->d8(name) != 0) {
        name++;
    }
    const auto r_2 = g->load(name + 1, second);
    uint32_t more = std::get<0>(r_2);
    ok = std::get<1>(r_2);
    if (!ok) {
        return {uint32_t(0), bool(false)};
    }
    g->c->EBX = size + more;
    g->service(pmaxMemory, allocateFlat);
    uint32_t block = g->c->EAX;
    g->keepBlock(block);
    go::copy(g->c->Mem.from(block).sub(0, size), g->c->Mem.from(g->layer(first)));
    go::copy(g->c->Mem.from(block + size).sub(0, more), g->c->Mem.from(g->layer(second)));
    g->free(g->d16(first));
    g->free(g->d16(second));
    return {uint32_t(block - g->c->DSB), bool(true)};
}

// takeOptions sets what the options say (B2E0h).
void Game::takeOptions() {
    Game* const g = this;
    constexpr int balls = optionChoices;
    constexpr int angles = optionChoices + 0x16;
    constexpr int scrolling = optionChoices + 4;
    constexpr int tilt = optionChoices + 0xA;
    constexpr int waits = optionChoices + 0xE;
    constexpr int saveSeconds = 10;
    uint32_t v = g->vars();
    const auto choice = [&](uint32_t list, uint32_t option) -> uint16_t { return g->d16(list + uint32_t(2 * uint32_t(g->d8(option)))); };
    g->p16(v + lastBall, choice(balls, optionBalls));
    g->p16(v + gravityY, choice(angles, optionAngle));
    g->p16(v + scrollSlow, choice(scrolling, optionScroll));
    g->p16(v + tiltPerPush, choice(tilt, optionTilt));
    g->p16(v + gravityX, 0);
    g->p16(v + safeTime, saveSeconds);
    g->p16(v + waitState, choice(waits, optionMode));
    g->p16(v + ballCount, 1);
    g->p8((v + balls13) + ballGone, 0);
}

// scores is where the record has those of the table.
Slice<uint8_t> Game::scores() {
    Game* const g = this;
    return g->mem.from(uint32_t(optionScores + uint32_t(scoresBytes * uint32_t(g->d8(tableIndex))))).sub(0, scoresBytes);
}

void Game::takeScores() {
    Game* const g = this;
    go::copy(g->mem.from(g->vars() + highScores), g->scores());
}

// saveScores saves the record if there is a new high score (B3A1h).
void Game::saveScores() {
    Game* const g = this;
    Slice<uint8_t> now = g->mem.from(g->vars() + highScores).sub(0, scoresBytes);
    if (go::same(now, g->scores())) {
        return;
    }
    go::copy(g->scores(), now);
    g->c->EDX = options;
    g->service(pmaxFiles, saveRecord);
}

// limitBalls limits those in a multiball, for the two scripts of a table that
// have a number of them (B0E3h).
void Game::limitBalls() {
    Game* const g = this;
    constexpr int most = 0xB13E;
    constexpr int wanted = 0xB14E;
    constexpr int scripts = 0xAC;
    uint32_t table = uint32_t(uint8_t(g->d8(tableNumber) - 1));
    uint32_t limit = g->d32(uint32_t(most + uint32_t(4 * uint32_t(g->d8(optionMost)))));
    for (uint32_t i = 0; i < uint32_t(2); i++) {
        {
            uint32_t n = go::min<uint32_t>(limit, g->d32(uint32_t(wanted + uint32_t(8 * table)) + uint32_t(4 * i)));
            if (n != 0) {
                g->p16(g->d32((g->d32(moduleBase) + scripts) + uint32_t(4 * i)) + 2, uint16_t(n));
            }
        }
    }
}

// setBalls puts all balls to the plunger (B797h).
void Game::setBalls() {
    Game* const g = this;
    uint32_t v = g->vars();
    for (uint32_t i = 0; i < uint32_t(13); i++) {
        Ball b = Ball{g, uint32_t((v + balls13) + (i * ballSize))};
        g->toLayer(b, false);
        b.p16(ballSlopeX, g->s16(v + gravityX));
        b.p16(ballSlopeY, g->s16(v + gravityY));
        g->p32((v + ballList) + uint32_t(4 * i), b.a);
        g->p32((v + ballList2) + uint32_t(4 * i), b.a);
        b.p8(ballNo, uint8_t(i + 1));
        g->toPlunger(b);
    }
    g->p32(regBall, (v + balls13) + (ballsMost * ballSize));
    g->p8(v + showScores, 0);
    g->p8(v + attractNow, 0);
    g->p32(v + playerRecord, records);
}

// setFlippers finds how far each goes from its two angles (B8AEh).
void Game::setFlippers() {
    Game* const g = this;
    constexpr int list = 0xF43C;
    constexpr int unit = 0x40;
    {
        uint32_t f = g->d32(list);
        for (; g->d8(f) != 0; f += flipperStates) {
            if (g->d8(f) == flipperNone) {
                continue;
            }
            uint16_t end = uint16_t(g->d16(f + flipperEnd) + uint16_t(go::len(g->angles(f)) - 1));
            end *= unit;
            g->p16(f + flipperTurn, 0);
            g->p16(f + flipperEnd, uint16_t(end - 1));
            if (g->d16(f + flipperRight) == 1) {
                g->p16(f + flipperTurn, uint16_t(-end));
                g->p16(f + flipperEnd, uint16_t(-end));
                g->p16(f + flipperNow, 0xFFFF);
            }
        }
    }
}

// loadPictures loads those of the lamps and targets (28C45h).
bool Game::loadPictures() {
    Game* const g = this;
    constexpr int lamps = 255;
    for (uint32_t i = 0; i < uint32_t(255); i++) {
        g->p8(uint32_t(lampWanted + i), 1);
        g->p8(uint32_t(lampDrawn + i), 1);
    }
    Slice<OfNameSelector> files = go::list<OfNameSelector>({OfNameSelector{uint32_t(0x28CE1), uint32_t(lampFile)}, OfNameSelector{uint32_t(0x28E29), uint32_t(targetFile)}, OfNameSelector{uint32_t(0x28E43), uint32_t(shapeFile)}});
    if (g->d8(tableNumber) == noDropShapes) {
        files = files.sub(0, 2);
    }
    for (const auto& f_ : files) {
        OfNameSelector f = f_;
        const auto r_2 = g->load(f.name, f.selector);
        uint32_t size = std::get<0>(r_2);
        bool ok = std::get<1>(r_2);
        if (!ok) {
            return false;
        }
        g->p32(f.selector + 2, size);
    }
    return true;
}

// tableLoop plays until the player leaves (B928h).
void Game::tableLoop() {
    Game* const g = this;
    Array<uint32_t, 10> states = Array<uint32_t, 10>{{{}, uint32_t(0x2A4F8), uint32_t(0x2A976), uint32_t(0x2AA90), uint32_t(0x2B76E), uint32_t(0x2BBC6), uint32_t(0x2B1DC), uint32_t(0x2BAD5), uint32_t(0x2BB3E), uint32_t(0x2B716)}};
    g->resetDisplay();
    g->resetLamps(true);
    g->clearDisplay();
    g->setStart(tableStart);
    g->scrollShow();
    g->drawFlippers();
    g->restFlippers();
    g->lamps();
    g->blinkAll();
    g->fadeIn();
    uint32_t v = g->vars();
    g->p8(v + attractNow, 1);
    g->setState(stateAttract);
    g->p8(v + leaveTable, 0);
    g->startMusic();
    while (g->d8(v + leaveTable) == 0) {
        if (g->AtRest != nullptr) {
            g->AtRest();
            v = g->vars();
        }
        g->run(states[g->d16(v + gameState)]);
    }
}

}  // namespace port
