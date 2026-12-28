// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

void Game::setState(uint16_t s) {
    Game* const g = this;
    g->p16(g->vars() + gameState, s);
}

// pressed tells whether a key was, and forgets it.
bool Game::pressed(uint32_t key) {
    Game* const g = this;
    uint32_t a = g->vars() + key;
    if (g->d8(a) == 0) {
        return false;
    }
    g->p8(a, 0);
    return true;
}

// tableFrame waits for the next frame and moves the balls.
void Game::tableFrame() {
    Game* const g = this;
    g->waitFrame();
    g->scroll();
    g->lamps();
    g->targets();
}

void Game::blinkAll() {
    Game* const g = this;
    g->blinkLamps();
    g->blinkGroups();
}

// rules is what the balls' places mean (2B4B9h).
void Game::rules() {
    Game* const g = this;
    g->zones();
    g->triggers();
    g->scripts();
    g->launch();
    g->blinkAll();
    g->openGoals();
    g->mode();
    g->slides();
    g->countDown();
    g->waitTimers();
}

// setup starts a game with all players (2A976h).
void Game::setup() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p16(v + ballNumber, g->d16(v + lastBall));
    g->p16(v + ballsUsed, 0);
    g->p16(v + playerBit, 0);
    g->p16(v + port::playerMask, 1);
    g->p32(v + playerRecord, v + records);
    for (uint32_t i = 0; i < uint32_t(8); i++) {
        uint32_t rec = (v + records) + (i * recordSize);
        for (uint32_t j = 0; j < uint32_t(4); j++) {
            g->p32(rec + uint32_t(4 * j), 0);
        }
        g->p8(rec + extraBalls, 0);
        g->p8(rec + bonusHeld, 0);
        g->p16(rec + bonusTimes, 0);
        g->p8(rec + bonusKept, 0);
    }
    constexpr bool newGame = true;
    g->resetBalls();
    g->resetLamps(newGame);
    g->resetCounters(newGame);
    g->resetGoals(newGame);
    g->resetTargets(newGame);
    g->resetDisplay();
    g->p16(v + ballCount, 1);
    g->p8(v + launched, 0xFF);
    g->p8(v + relaunched, 0);
    g->p16(v + ballsToCome, 0);
    g->p8(v + canJoin, 0xFF);
    g->sound(launchEffect);
    g->p8(v + gameOver, 0xFF);
    g->run(g->d32(v + resetTable));
    g->p16(v + timeShown, 0);
    g->setState(stateServe);
}

// serve waits for the launch of a ball (2B1DCh).
void Game::serve() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p16(v + saveTime, g->frames(g->d16(v + safeTime)));
    g->p8(v + port::newBall, 0xFF);
    g->music(g->d32(v + serveMusic));
    for (;;) {
        g->tableFrame();
        g->moveBalls();
        g->zones();
        g->launch();
        g->clearDisplay();
        if (g->d8(v + canJoin) == 0) {
            g->number(numberOne, uint16_t(g->d16(v + playerBit) + 1));
            g->print(textOne);
        } else {
            g->number(numberMany, g->d16(v + players));
            g->print(textMany);
        }
        g->number(numberBall, uint16_t(g->d16(v + ballsUsed) + 1));
        g->print(textBall);
        g->writeScore();
        g->blinkAll();
        g->join();
        if (g->pressed(keyEscape)) {
            g->p8(v + attractNow, 1);
            g->setState(stateAttract);
            g->p16(v + musicPosition, 1);
            g->p16(v + musicRow, 0);
            g->p16(v + musicStart, 0xFFFE);
            return;
        }
        if (g->d8(v + launched) == 0) {
            break;
        }
    }
    g->p16(v + timeShown, 0);
    g->p8(v + tilted, 0);
    g->setState(statePlay);
}

// startKey looks for F1 to F8 and tells for how many players it was, or 0.
uint16_t Game::startKey() {
    Game* const g = this;
    {
        uint16_t n = uint16_t(8);
        for (; n > 0; n--) {
            if (g->pressed(uint32_t(keyStart + uint32_t(n)) - 1)) {
                return n;
            }
        }
    }
    return 0;
}

// join lets more players in while the first ball is played (2B3BEh).
void Game::join() {
    Game* const g = this;
    constexpr int most = 8;
    uint32_t v = g->vars();
    if (g->d8(v + canJoin) != 0) {
        {
            uint16_t n = g->startKey();
            if (n != 0) {
                g->p16(v + players, n);
            } else if (g->pressed(keyJoin)) {
                g->p16(v + players, uint16_t(g->d16(v + players) + 1));
            }
        }
    }
    g->p16(v + players, go::min<uint16_t>(g->d16(v + players), most));
}

// play is a frame with balls in play (2B76Eh).
void Game::play() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->tableFrame();
    if (g->d8(v + keyEscape) != 0) {
        g->p8(v + leaveTable, 0xFF);
        g->p8(overlay, 0);
        g->setState(stateNames);
        return;
    }
    if (g->pressed(keyDebug) && (g->d8(v + launched) == 0)) {
        g->p32(regBall, g->d32(v + ballList));
        g->toPlunger(Ball{g, uint32_t(g->d32(regBall))});
        g->p8(v + launched, 0xFF);
    }
    if (g->d8(v + freeze) == 0) {
        g->moveBalls();
        if (g->lostAll()) {
            g->lost();
            return;
        }
    }
    g->rules();
    g->pause();
    g->runDisplay();
    g->animate();
    if (g->d8(v + freeze) != 0) {
        g->p16(v + saveTime, 1);
        g->saveLamp();
    } else {
        {
            uint16_t n = g->d16(v + saveTime);
            if (n != 0) {
                g->p16(v + saveTime, uint16_t(n - 1));
                g->saveLamp();
            }
        }
    }
    g->join();
    if (g->d8(v + tilted) != 0) {
        g->music(g->d32(v + tiltMusic));
        g->setState(stateTilt);
    }
}

// saveLamp blinks while a lost ball comes back, faster at the end.
void Game::saveLamp() {
    Game* const g = this;
    constexpr int lampSave = 4;
    uint32_t v = g->vars();
    uint32_t lamp = g->d32(g->d32(v + againLamp) + lampSave);
    if (lamp == 0) {
        return;
    }
    uint8_t on = uint8_t(0);
    {
        uint16_t n = g->d16(v + saveTime);
        if (n > 100) {
            on = uint8_t(uint16_t(uint16_t(n >> 2) & 1));
        } else if (n > 50) {
            on = uint8_t(uint16_t(n & 1));
        }
    }
    g->p8(lamp, on);
}

// tilt is a frame after too many nudges, when the flippers are off (2B716h).
void Game::tilt() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + flippersOn, 0);
    g->p16(v + ballsToCome, 0);
    g->tableFrame();
    g->moveBalls();
    if (g->lostAll()) {
        g->endBall();
        return;
    }
    g->rules();
    g->clearDisplay();
    g->print(textTilt);
}

// lostAll takes the balls that fell out of the table away, and tells whether
// none is left (2C0C7h).
bool Game::lostAll() {
    Game* const g = this;
    uint32_t v = g->vars();
    uint16_t n = uint16_t(g->d16(v + ballCount) + g->d16(v + ballsToCome));
    if (n == 0) {
        return true;
    }
    uint32_t last = index(v + ballList, int(int16_t(uint16_t(n - 1))), 4);
    uint32_t p = v + ballList;
    for (; n > 0; n--) {
        g->p16(v + ballsLeft, n);
        Ball b = Ball{g, uint32_t(g->d32(p))};
        g->p32(regBall, b.a);
        p += 4;
        if (b.d8(ballGone) == 0) {
            continue;
        }
        b.p8(ballGone, 0);
        g->sound(ballEffect);
        p -= 4;
        g->p32(p, g->d32(last));
        g->p32(last, b.a);
        g->eraseBall(b);
        g->clearBelow();
        b.p16(ballAt, belowTable);
        uint16_t left = uint16_t(g->d16(v + ballCount) - 1);
        g->p16(v + ballCount, left);
        if (left == 0) {
            return true;
        }
        if (g->d16(v + saveTime) != 0) {
            g->p16(v + ballsToCome, uint16_t(g->d16(v + ballsToCome) + 1));
        }
    }
    g->p16(v + ballsLeft, 0);
    return false;
}

// lost lets the display finish after the last ball, which comes back if it was
// lost early.
void Game::lost() {
    Game* const g = this;
    uint32_t v = g->vars();
    {
        uint32_t lamp = g->d32(g->d32(v + againLamp) + 4);
        if (lamp != 0) {
            g->p8(lamp, 0);
        }
    }
    if (g->d16(v + saveTime) == 0) {
        g->endBall();
        return;
    }
    {
        g->lostFrame();
        while (g->displayBusy()) {
            g->lostFrame();
        }
    }
    {
        uint32_t back = g->d32(v + backAnimation);
        if (back != 0) {
            g->rewind(back);
        }
    }
    g->p16(v + ballsToCome, uint16_t(g->d16(v + ballsToCome) + 1));
    g->setState(stateRelaunch);
}

// endBall lets the display and the scripts finish before the bonus (2B9F6h).
void Game::endBall() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + modeEnds, 0xFF);
    g->p8(overlay, 0xFF);
    {
        g->lostFrame();
        while ((g->displayBusy() || (g->next(showList, showNow) != 0)) || (g->d32(v + modeScript) != 0)) {
            g->lostFrame();
        }
    }
    g->p8(v + modeEnds, 0);
    g->p8(overlay, 0);
    g->setState(stateBonus);
}

void Game::lostFrame() {
    Game* const g = this;
    g->tableFrame();
    g->moveBalls();
    g->rules();
    g->pause();
    g->runDisplay();
    g->animate();
}

// next is what comes next in a list with a place in it.
uint32_t Game::next(uint32_t list, uint32_t at) {
    Game* const g = this;
    uint32_t v = g->vars();
    return g->d32(index(g->d32(v + list), int(g->s16(v + at)), 4));
}

bool Game::displayBusy() {
    Game* const g = this;
    return (g->next(displayAll, displayAt) != 0) || (g->d32(g->vars() + displayNow) != 0);
}

// relaunch waits until a ball that was lost early is back in play (2BAD5h).
void Game::relaunch() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->tableFrame();
    g->moveBalls();
    g->rules();
    g->pause();
    g->clearDisplay();
    g->print(textDontMove);
    g->join();
    if ((g->d16(v + ballCount) != 0) && (g->d8(v + launched) == 0)) {
        g->setState(statePlay);
    }
}

// again waits for the launch of an extra ball (2BB3Eh).
void Game::again() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + port::newBall, 0xFF);
    g->music(g->d32(v + serveMusic));
    {
        bool first = true;
        for (; first || (g->d8(v + launched) != 0); first = false) {
            g->tableFrame();
            g->moveBalls();
            g->zones();
            g->launch();
            g->blinkAll();
            g->openGoals();
            g->join();
            g->clearDisplay();
            g->print(textExtraBall);
        }
    }
    g->setState(statePlay);
}

// pause does the keys for the sound and for a pause, which it waits in
// (2B4ECh).
void Game::pause() {
    Game* const g = this;
    constexpr int blink = 0x100;
    uint32_t v = g->vars();
    if (g->pressed(keySound)) {
        g->p8(soundOff, uint8_t(g->d8(soundOff) ^ 1));
    }
    if (g->d8(v + keyPause) == 0) {
        g->p8(v + musicOn, 0xFF);
        return;
    }
    g->Paused = true;
    const Defer later_1{[&]() { g->Paused = false; }};
    g->p16(pauseFrames, 0);
    g->p8(keyTyped, 0);
    g->p8(v + musicOn, 0);
    g->keepDisplay();
    g->stopMusic();
    for (;;) {
        g->p16(pauseFrames, uint16_t(g->d16(pauseFrames) + 1));
        if (g->pressed(keyDebug)) {
            g->p8(keyTyped, 0);
        }
        if (g->d8(v + keyEscape) != 0) {
            if (g->quit([&]() { return g->scroll(); })) {
                return;
            }
            g->p8(v + keyYes, 0);
            g->p8(keyTyped, 0);
            continue;
        }
        if (g->d8(keyTyped) != 0) {
            break;
        }
        g->waitFrame();
        g->scroll();
        g->clearDisplay();
        g->print(textPaused);
        if (uint16_t(g->d16(pauseFrames) & blink) != 0) {
            g->print(textEscape);
        } else {
            g->print(textAnyButton);
        }
    }
    g->restoreDisplay();
    g->goOnMusic();
    g->p8(v + keyPause, 0);
    g->p8(v + musicOn, 0xFF);
}

// quit asks whether to leave the table. Any key but Y goes on.
bool Game::quit(std::function<void()> scroll) {
    Game* const g = this;
    g->Asking = true;
    const Defer later_1{[&]() { g->Asking = false; }};
    uint32_t v = g->vars();
    g->p8(v + keyEscape, 0);
    g->p8(v + keyYes, 0);
    g->p8(keyTyped, 0);
    for (;;) {
        g->waitFrame();
        scroll();
        g->restFlippers();
        g->clearDisplay();
        g->print(textReallyQuit);
        if (g->d8(v + keyYes) != 0) {
            g->p8(v + leaveTable, 0xFF);
            return true;
        }
        if (g->d8(keyTyped) != 0) {
            g->clearDisplay();
            return false;
        }
    }
}

// bonus counts the bonus and gives the next ball, to the next player if there
// is no extra ball (2BBC6h).
void Game::bonus() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + betweenBall, 0xFF);
    g->p8(v + gameOver, 0);
    g->countBonus();
    g->p8(v + tilted, 0);
    g->p16(v + timeShown, 0);
    uint32_t rec = g->record();
    {
        uint8_t n = g->d8(rec + extraBalls);
        if (n != 0) {
            g->p8(rec + extraBalls, uint8_t(n - 1));
            g->setState(stateAgain);
        } else {
            g->p8(v + canJoin, 0);
            uint16_t next = uint16_t(g->d16(v + playerBit) + 1);
            g->p16(v + port::playerMask, uint16_t(g->d16(v + port::playerMask) << 1));
            if (next >= g->d16(v + players)) {
                next = 0;
                g->p16(v + port::playerMask, 1);
                uint16_t left = uint16_t(g->d16(v + ballNumber) - 1);
                g->p16(v + ballNumber, left);
                if (left == 0) {
                    g->resetLamps(true);
                    g->setState(stateNames);
                    g->p8(v + gameOver, 0);
                    return;
                }
                g->p16(v + ballsUsed, uint16_t(g->d16(v + ballsUsed) + 1));
            }
            g->p16(v + playerBit, next);
            rec = (v + records) + (uint32_t(next) * recordSize);
            g->p32(v + playerRecord, rec);
            g->setState(stateServe);
        }
    }
    g->p32(regA0, rec);
    constexpr bool newGame = false;
    g->resetBalls();
    g->resetLamps(newGame);
    g->resetCounters(newGame);
    g->resetGoals(newGame);
    g->resetDisplay();
    g->resetTargets(newGame);
    g->newBonus();
    if (g->d8(rec + extraBalls) != 0) {
        {
            uint32_t lamp = g->d32(g->d32(v + againLamp));
            if (lamp != 0) {
                g->p8(lamp + lampOnToo, 0xFF);
            }
        }
    }
    g->p16(v + ballCount, 1);
    g->p8(v + launched, 0xFF);
    g->p16(v + saveTime, 0);
    g->p8(v + relaunched, 0);
    g->p16(v + ballsToCome, 0);
    g->p8(v + betweenBall, 0);
    g->sound(launchEffect);
    g->run(g->d32(v + resetBall));
    g->p8(v + gameOver, 0xFF);
}

// newBonus starts the bonus again, unless the player may keep it (2A4B1h).
void Game::newBonus() {
    Game* const g = this;
    uint32_t rec = g->record();
    if (g->d8(rec + bonusHeld) == 0) {
        g->p32((rec + bonusEnd) - 8, 0);
        g->p32((rec + bonusEnd) - 4, 0);
    }
    g->p8(rec + bonusHeld, 0);
    if (g->d8(rec + bonusKept) == 0) {
        g->p16(rec + bonusTimes, 0);
    }
    g->p8(rec + bonusKept, 0);
}

// countBonus shows the bonus and gives it (2BD95h).
void Game::countBonus() {
    Game* const g = this;
    uint32_t v = g->vars();
    if (g->d8(v + tilted) == 0) {
        for (uint32_t i = 0; i < uint32_t(4); i++) {
            g->p32(((v + bonusSum) - 8) + uint32_t(4 * i), 0);
        }
        uint32_t rec = g->record();
        for (uint16_t i_1 = 0, n_2 = go::max<uint16_t>(g->d16(rec + bonusTimes), 1); i_1 < n_2; i_1++) {
            g->addDecimal(v + bonusScore, rec + bonusEnd);
        }
        g->waitFrame();
        g->scroll();
        g->restFlippers();
        g->blinkAll();
        g->lamps();
        g->clearDisplay();
        g->p8(keyTyped, 0);
        g->p32(regBall, gameHelp);
        g->run(g->d32(v + bonusCount));
        g->clearDisplay();
        g->addDecimal(g->record() + 8, v + bonusSum);
        g->playerScore(g->d16(v + playerBit), g->record() + 8);
    }
    if (g->d16(v + players) != 1) {
        g->showBonus(75);
    }
}

// playerScore shows a player's number and score.
void Game::playerScore(uint16_t player, uint32_t score) {
    Game* const g = this;
    g->p8(textPlayerNo, uint8_t('1' + uint8_t(player)));
    g->print(textPlayer);
    g->writeDecimal(TextStyle{uint16_t(320), uint16_t(2), uint16_t(1), uint16_t(alignRight)}, score);
}

// showBonus waits, or less if a key is pressed after half a second (2C037h).
// The time is for 50 frames in a second.
void Game::showBonus(uint32_t time) {
    Game* const g = this;
    uint32_t v = g->vars();
    const auto v_1 = regBall;
    const auto v_2 = g->d32(regBall);
    const Defer later_3{[&] { g->p32(v_1, v_2); }};
    g->p16(bonusFrames, uint16_t((time * uint32_t(g->d16(v + secondTicks))) / 50));
    g->p16(bonusLeast, uint16_t(g->d16(v + secondTicks) >> 1));
    for (;;) {
        g->waitFrame();
        g->scroll();
        g->restFlippers();
        g->blinkAll();
        g->lamps();
        {
            uint16_t n = g->d16(bonusLeast);
            if (n != 0) {
                g->p16(bonusLeast, uint16_t(n - 1));
            } else if (g->d8(keyTyped) != 0) {
                return;
            }
        }
        uint16_t n = uint16_t(g->d16(bonusFrames) - 1);
        g->p16(bonusFrames, n);
        if (n == 0) {
            return;
        }
    }
}

// attract is a frame without a game (2A4F8h).
void Game::attract() {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + gameOver, 0);
    g->p16(v + players, 0);
    if (g->pressed(keyDebug)) {
        g->p8(keyTyped, 0);
    }
    g->waitFrame();
    g->scrollShow();
    g->restFlippers();
    if (g->d8(v + showScores) != 0) {
        g->lastScores();
    } else {
        g->runDisplay();
        g->animate();
        {
            uint8_t now = g->d8(v + attractNow);
            if (uint8_t(now & 0x80) != 0) {
                g->showRecords();
            } else if (now != 0) {
                g->p8(v + attractNow, 0);
                g->showNews(g->d32(v + attractText));
            } else if (g->d32(v + displayNow) == 0) {
                g->p8(v + attractNow, 0xFF);
                g->p16(scoreShown, 0);
                g->p16(scoreFrames, 0);
                g->showRecords();
            }
        }
    }
    if (g->d8(v + keyEscape) != 0) {
        if (!g->quit([&]() { return g->scrollShow(); })) {
            g->p8(v + attractNow, 1);
        }
        return;
    }
    uint16_t n = g->startKey();
    if ((n == 0) && g->pressed(keyJoin)) {
        n = 1;
    }
    if (n != 0) {
        g->setState(stateSetup);
        g->p16(v + players, uint16_t(g->d16(v + players) + n));
    }
}

// lastScores shows GAME OVER and the scores of the last game by turns, twice.
void Game::lastScores() {
    Game* const g = this;
    constexpr int time = 100;
    uint32_t v = g->vars();
    g->clearDisplay();
    uint8_t now = g->d8(v + showScores);
    if (uint8_t(now & 0x80) != 0) {
        g->print(textGameOver);
    } else {
        uint16_t n = g->d16(v + playerBit);
        g->playerScore(n, ((v + records) + (uint32_t(n) * recordSize)) + 8);
    }
    uint16_t left = uint16_t(g->d16(v + attractFor) - 1);
    g->p16(v + attractFor, left);
    if (left != 0) {
        return;
    }
    g->p8(v + showScores, uint8_t(-now));
    if (uint8_t(now & 0x80) == 0) {
        g->p16(v + playerBit, uint16_t(g->d16(v + playerBit) + 1));
        uint16_t more = uint16_t(g->d16(v + lastPlayer) - 1);
        g->p16(v + lastPlayer, more);
        if (more == 0) {
            uint16_t rounds = uint16_t(g->d16(roundsLeft) - 1);
            g->p16(roundsLeft, rounds);
            if (rounds == 0) {
                g->p8(v + showScores, 0);
                return;
            }
            g->p16(v + lastPlayer, g->d16(roundLast));
            g->p16(v + playerBit, 0);
        }
    }
    g->p16(v + attractFor, time);
}

// showRecords shows the high scores, 3 seconds each.
void Game::showRecords() {
    Game* const g = this;
    uint32_t v = g->vars();
    {
        uint16_t left = g->d16(scoreFrames);
        if (left != 0) {
            g->p16(scoreFrames, uint16_t(left - 1));
            if (left == 1) {
                uint16_t n = uint16_t(g->d16(scoreShown) + 1);
                g->p16(scoreShown, n);
                if (n >= scoreCount) {
                    g->p8(v + attractNow, 1);
                }
            }
            return;
        }
    }
    g->clearDisplay();
    uint16_t n = g->d16(scoreShown);
    g->p8(textRecordNo, uint8_t('1' + uint8_t(n)));
    uint32_t e = (v + highScores) + (uint32_t(n) * scoreSize);
    for (uint32_t i = 0; i < uint32_t(3); i++) {
        g->p8(uint32_t(textRecordName + i), g->d8(e + i));
    }
    g->writeRecord(TextStyle{uint16_t(320), uint16_t(2), uint16_t(1), uint16_t(alignRight)}, e + scoreSize);
    g->print(textRecord);
    g->p16(scoreFrames, g->frames(3));
}

// names puts the scores of a game into the high scores and asks for the names
// (2AA90h).
void Game::names() {
    Game* const g = this;
    uint32_t v = g->vars();
    {
        uint32_t m = g->d32(v + namesMusic);
        if (m != 0) {
            g->music(m);
        }
    }
    g->clearDisplay();
    g->writeDecimal(TextStyle{uint16_t(160), uint16_t(0), uint16_t(0), uint16_t(alignCentre)}, g->record() + 8);
    g->p16(v + playerBit, 1);
    g->p8(nameFirst, 0);
    for (uint32_t i = 0, n_1 = uint32_t(g->d16(v + players)); i < n_1; i++) {
        uint32_t rec = (v + records) + (i * recordSize);
        uint16_t high = uint16_t(g->d32(rec));
        uint32_t low = g->d32(rec + 4);
        uint32_t e = v + highScores;
        int below = scoreCount - 1;
        for (; below >= 0; below--) {
            {
                uint16_t h = g->d16(e + 4);
                if ((high > h) || ((high == h) && (low >= g->d32(e + 6)))) {
                    g->newScore(e, below, high, low);
                    break;
                }
            }
            e += scoreSize;
        }
        for (uint32_t j = 0; j < uint32_t(3); j++) {
            g->p8(e + j, g->d8(uint32_t(nameTyped + j)));
        }
        g->p16(v + playerBit, uint16_t(g->d16(v + playerBit) + 1));
    }
    g->p16(v + lastPlayer, g->d16(v + players));
    g->p16(roundLast, g->d16(v + players));
    g->p16(roundsLeft, 2);
    g->p16(v + players, 0);
    g->p16(v + playerBit, 0);
    g->p8(v + showScores, 0xFF);
    g->p16(v + attractFor, 100);
    g->p8(v + attractNow, 1);
    g->setState(stateAttract);
    g->p8(v + betweenBall, 0);
}

// newScore moves the scores below down and has the player type a name.
void Game::newScore(uint32_t e, int below, uint16_t high, uint32_t low) {
    Game* const g = this;
    uint32_t v = g->vars();
    g->p8(v + newRecord, 0xFF);
    if (g->d8(nameFirst) == 0) {
        g->music(g->d32(v + recordMusic));
    }
    g->p8(nameFirst, 0xFF);
    uint32_t n = uint32_t(below) * scoreSize;
    go::copy(g->mem.from(e + scoreSize).sub(0, n), g->mem.from(e).sub(0, n));
    g->p16(e + 4, high);
    g->p32(e + 6, low);
    uint8_t digit = uint8_t('0' + uint8_t(g->d16(v + playerBit)));
    g->p8(textGotANo, digit);
    g->p8(textEnterNo, digit);
    g->nameWait(g->frames(3));
    g->clearDisplay();
    g->print(textGotA);
    g->print(textHighScore);
    g->nameWait(g->frames(3));
    g->typeName();
}

// typeName lets the player type three letters. Enter ends it at once.
void Game::typeName() {
    Game* const g = this;
    constexpr int letters = 3;
    g->p16(nameLength, 0);
    for (uint32_t i = 0; i < uint32_t(3); i++) {
        g->p8(uint32_t(nameTyped + i), ' ');
    }
    const auto ask = [&]() {
        g->clearDisplay();
        g->print(textEnter);
        g->print(textEnterName);
    };
    ask();
    g->p8(keyTyped, 0);
    while (g->d16(nameLength) < letters) {
        g->print(textName);
        {
            uint16_t n = g->d16(nameLength);
            if (g->pressed(keyDelete) && (n != 0)) {
                g->p16(nameLength, uint16_t(n - 1));
                g->p32(regBall, nameTyped);
                g->p8(uint32_t(nameTyped + uint32_t(n)) - 1, ' ');
            }
        }
        if (g->pressed(launchKey)) {
            return;
        }
        {
            uint8_t c = g->d8(keyTyped);
            if (c != 0) {
                {
                    uint8_t letter = g->d8(uint32_t(nameKeys + uint32_t(c)));
                    if (uint8_t(letter & 0x80) == 0) {
                        uint16_t n = g->d16(nameLength);
                        g->p32(regBall, nameTyped);
                        g->p8(uint32_t(nameTyped + uint32_t(n)), letter);
                        g->p16(nameLength, uint16_t(n + 1));
                    }
                }
            }
        }
        g->p8(keyTyped, 0);
        g->nameWait(1);
        ask();
    }
    g->print(textName);
    g->nameWait(g->frames(3));
}

void Game::nameWait(uint16_t frames) {
    Game* const g = this;
    g->p16(nameFrames, frames);
    for (; frames > 0; frames--) {
        g->waitFrame();
        g->scroll();
        g->restFlippers();
        g->p16(nameFrames, uint16_t(frames - 1));
    }
}

}  // namespace port
