// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

void Corridor::begin() {
    Corridor r = *this;
    for (uint32_t i = 0; i < uint32_t(7); i++) {
        r.module_.game_->p32((r.a + ringCells) + uint32_t(4 * i), 0);
    }
    r.module_.game_->p8(r.a + ringQuits, 0);
    r.module_.game_->p8(r.a + ringBusy, 0);
    r.module_.game_->p8(r.a + ringOver, 0);
    r.module_.game_->p8(r.a + ringWait, 1);
    r.random();
    r.module_.game_->clearTexts();
}

// random goes on with the random number, from the PC's timer.
void Corridor::random() {
    Corridor r = *this;
    r.module_.game_->c->Out(0x43, 0);
    uint16_t timer = uint16_t(uint16_t(r.module_.game_->c->In(0x40)) << 8);
    timer |= uint16_t(r.module_.game_->c->In(0x40));
    uint32_t sum = uint32_t(r.module_.game_->d16(r.a + ringChance)) + uint32_t(timer);
    uint16_t n = uint16_t(uint16_t(sum << 1) | uint16_t(sum >> 16));
    n ^= r.module_.game_->d16(r.a + ringCells);
    r.module_.game_->p16(r.a + ringChance, uint16_t(n + r.module_.game_->d16(r.a + ringMoves)));
}

bool Corridor::step() {
    Corridor r = *this;
    if (r.module_.game_->d32(r.a + ringFilm) != 0) {
        return r.film();
    }
    if ((r.module_.game_->d8(r.module_.game_->vars() + keyLast) == keyEnter) && (r.module_.game_->d8(r.a + ringQuits) == 0)) {
        r.module_.game_->p8(r.a + ringQuits, 0xFF);
        r.startFilm(ringFilmQuit, filmQuit, soundQuit);
        return r.module_.game_->d8(r.a + ringOver) != 0;
    }
    Slice<uint8_t> upper = r.module_.game_->c->Mem.from(r.module_.game_->layer(pictureLayer)).sub(0, pictureRows * displayWidth);
    {
        const auto& s_1 = upper;
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            upper[i] = noDot;
        }
    }
    {
        uint8_t n = r.module_.game_->d8(r.a + ringPause);
        if (n != 0) {
            r.module_.game_->p8(r.a + ringPause, uint8_t(n - 1));
        }
    }
    r.module_.game_->p8(r.a + ringFrame, uint8_t(r.module_.game_->d8(r.a + ringFrame) + 1));
    uint16_t place = uint16_t(r.module_.game_->d16(r.a + ringPlace) + uint16_t(uint8_t(r.module_.game_->d8(r.a + ringSpeed) >> 1)));
    r.module_.game_->p16(r.a + ringPlace, uint16_t(place & 0x1FF));
    r.random();
    r.turn();
    r.pointArrow();
    uint8_t wait = uint8_t(r.module_.game_->d8(r.a + ringWait) - 1);
    r.module_.game_->p8(r.a + ringWait, wait);
    if (wait == 0) {
        uint32_t stage = (r.a + ringStages) + uint32_t(r.module_.game_->d8(r.a + ringStage));
        r.module_.game_->p8(r.a + ringWait, r.module_.game_->d8(stage));
        r.module_.game_->p8(r.a + ringSpeed, r.module_.game_->d8(stage + 1));
        r.module_.game_->p8(r.a + ringKind, r.module_.game_->d8(stage + 2));
        r.module_.game_->p32(r.a + ringMoves, r.module_.game_->d32(r.a + ringMoves) + 1);
        r.visitors();
    }
    r.look();
    r.drawAll();
    return r.module_.game_->d8(r.a + ringOver) != 0;
}

void Corridor::startFilm(uint32_t film, uint8_t frames, uint32_t sound) {
    Corridor r = *this;
    r.module_.game_->p8(r.a + ringLeft, frames);
    r.module_.game_->p32(r.a + ringFilm, r.module_.at(film));
    r.module_.game_->effect(r.module_.at(sound));
}

// film shows a picture of the one that runs, from its last one to its first.
bool Corridor::film() {
    Corridor r = *this;
    uint32_t film = r.module_.game_->d32(r.a + ringFilm);
    uint8_t left = r.module_.game_->d8(r.a + ringLeft);
    r.module_.game_->p8(r.a + ringLeft, uint8_t(left - 1));
    if (left != 0) {
        r.module_.game_->putPicture(r.module_.game_->gamePicture(r.module_.game_->d32(film + uint32_t(4 * uint32_t(left)))), 0, 0, displayWidth, pictureRows, false);
        return false;
    }
    r.module_.game_->p32(r.a + ringFilm, 0);
    if (r.module_.game_->d32(film) != r.module_.at(ringFilmDone)) {
        r.module_.game_->show(r.module_.at(ringLost));
        return true;
    }
    for (uint32_t i = 0; i < uint32_t(8); i++) {
        {
            uint32_t c = (r.a + ringCells) + i;
            if (uint8_t(r.module_.game_->d8(c) & ~nearness) == 0) {
                r.module_.game_->p8(c, 0);
            }
        }
    }
    r.module_.game_->p8(r.a + ringPause, restFrames);
    return false;
}

// turn starts, continues or ends one.
void Corridor::turn() {
    Corridor r = *this;
    uint8_t turning = r.module_.game_->d8(r.a + ringTurning);
    uint8_t facing = r.module_.game_->d8(r.a + ringFacing);
    uint8_t angle = uint8_t(r.module_.game_->d8(r.a + ringAngle) - turning);
    if (uint8_t(angle & 0x7F) != 0) {
        r.module_.game_->p8(r.a + ringAngle, uint8_t(angle & 0x7F));
        return;
    }
    if (turning != 0) {
        if (int8_t(turning) < 0) {
            facing++;
        }
        r.module_.game_->p8(r.a + ringTurning, 0);
        r.module_.game_->p8(r.a + ringFacing, uint8_t(facing & 7));
        r.module_.game_->p8(r.a + ringAngle, 0);
        return;
    }
    uint8_t speed = r.module_.game_->d8(r.a + ringSpeed);
    {
        uint32_t v = r.module_.game_->vars();
        if (r.module_.game_->d8(v + leftOn) != 0) {
            facing--;
        } else if (r.module_.game_->d8(v + rightOn) != 0) {
            speed = uint8_t(-speed);
        } else {
            speed = 0;
        }
    }
    r.module_.game_->p8(r.a + ringTurning, speed);
    r.module_.game_->p8(r.a + ringFacing, uint8_t(facing & 7));
    r.module_.game_->p8(r.a + ringAngle, uint8_t((uint8_t(angle - speed)) & 0x7F));
}

// pointArrow picks the arrow to the first one who is worth points: whether to
// turn left or right, and how far.
void Corridor::pointArrow() {
    Corridor r = *this;
    constexpr int each = 6;
    for (int i = 0; i < corridors; i++) {
        if (uint8_t(r.module_.game_->d8((r.a + ringBefore) + uint32_t(i)) & ~nearness) == 0) {
            continue;
        }
        r.module_.game_->p8(r.a + ringBusy, 0xFF);
        int from = int((corridors - 1) - i);
        int to = int((corridors - 1) - (int(uint8_t(r.module_.game_->d8(r.a + ringFacing) + 2)) & 7));
        int arrow = 0;
        if (from != to) {
            arrow = 1;
            if (from > to) {
                const int v_1 = to;
                const int v_2 = from;
                from = v_1;
                to = v_2;
                arrow = 3;
            }
            if ((to - from) < (corridors / 2)) {
                arrow++;
            }
        }
        r.module_.game_->p16(r.a + ringArrow, uint16_t(arrow * each));
        return;
    }
    r.module_.game_->p8(r.a + ringBusy, 0);
    r.module_.game_->p8(r.a + ringArrow, 0);
}

// visitors lets those come closer whose turn it is, and new ones come in.
void Corridor::visitors() {
    Corridor r = *this;
    uint32_t before = r.a + ringBefore;
    uint32_t cell = r.a + ringCells;
    r.module_.game_->p8(before, r.module_.game_->d8((cell + corridors) - 1));
    uint8_t facing = uint8_t(r.module_.game_->d8(r.a + ringFacing) + 1);
    if (r.module_.game_->d8(r.a + ringAngle) >= 0x40) {
        facing++;
    }
    uint32_t ahead = uint32_t(uint8_t(facing & 7));
    uint16_t moves = r.module_.game_->d16(r.a + ringMoves);
    const auto put = [&](uint8_t who) {
        r.module_.game_->p8(cell, who);
        cell++;
    };
    for (uint32_t i = 0; i < uint32_t(8); i++) {
        uint8_t who = r.module_.game_->d8(cell);
        if (who == 0) {
            put(r.visitor(before + i));
            continue;
        }
        if ((uint8_t(who & nearness) <= 7) && (uint16_t(moves & 1) != 0)) {
            continue;
        }
        who++;
        if (uint8_t(who & nearness) != 0) {
            put(who);
            continue;
        }
        put(0);
        if (i == ahead) {
            r.meet(uint8_t(who >> 4));
        }
    }
    r.module_.game_->p8(before, r.module_.game_->d8(before + corridors));
}

// visitor tells who comes into an empty corridor, if anyone.
uint8_t Corridor::visitor(uint32_t beside) {
    Corridor r = *this;
    constexpr int step = 0x5173;
    uint32_t sum = uint32_t(r.module_.game_->d16(r.a + ringChance)) + step;
    uint16_t n = uint16_t(uint16_t(sum) + uint16_t(sum >> 16));
    r.module_.game_->p16(r.a + ringChance, n);
    if ((uint16_t(n & 7) != 0) || (uint8_t(r.module_.game_->d8(beside) & nearness) > 2)) {
        return 0;
    } else if ((r.module_.game_->d8(r.a + ringBusy) == 0) && (uint16_t(n & 0x3000) != 0)) {
        r.module_.game_->p8(r.a + ringBusy, 0xFF);
        return uint8_t(0x21 + r.module_.game_->d8(r.a + ringKind));
    } else if (r.module_.game_->d8(r.a + ringPause) != 0) {
        return 0;
    }
    return 1;
}

// meet is what happens when one gets to the player who looks at it.
void Corridor::meet(uint8_t who) {
    Corridor r = *this;
    const uint8_t on_1 = who;
    if (on_1 == 1) {
        r.startFilm(ringFilmHit, filmHit, soundHurt);
    } else if (on_1 == 3 || on_1 == 5) {
        uint32_t points = r.a + ringPoints1;
        if (who == 5) {
            points = r.a + ringPoints2;
        }
        r.module_.game_->p8(r.a + ringStage, uint8_t(r.module_.game_->d8(r.a + ringStage) + 4));
        r.module_.game_->effect(r.module_.at(soundPoints));
        r.module_.game_->addDecimal(r.module_.game_->record() + 8, points);
    } else if (on_1 == 7) {
        r.module_.game_->show(r.module_.at(ringText));
        r.module_.game_->p8(r.a + ringOver, 0xFF);
    }
}

// look works out where the corridors in view are.
void Corridor::look() {
    Corridor r = *this;
    r.module_.game_->p32(r.a + ringAfter, r.module_.game_->d32(r.a + ringCells));
    r.module_.game_->p32((r.a + ringAfter) + 4, r.module_.game_->d32((r.a + ringCells) + 4));
    uint16_t bend = uint16_t(r.module_.game_->d8((r.a + ringBend) + uint32_t(r.module_.game_->d8(r.a + ringAngle))));
    for (uint32_t i = 0; i < uint32_t(5); i++) {
        r.module_.game_->p16((r.a + ringSides) + uint32_t(2 * i), uint16_t(uint16_t(uint16_t(uint16_t(i) * 128) - 256) - bend));
    }
}

void Corridor::drawAll() {
    Corridor r = *this;
    uint8_t rise = r.module_.game_->d8((r.a + ringRise) + uint32_t(r.module_.game_->d16(r.a + ringPlace)));
    {
        int rows = int(int8_t(uint8_t(6 - rise)));
        if (rows > 0) {
            Slice<uint8_t> way = r.module_.game_->gamePicture(uint32_t(pictureWay + uint32_t(uint16_t(r.module_.game_->d16(r.a + ringMoves) & 3))));
            r.module_.game_->putPicture(way, 0, int(pictureRows - rows), displayWidth, rows, false);
        }
    }
    uint32_t seen = (r.a + ringBefore) + uint32_t(int32_t(int8_t(r.module_.game_->d8(r.a + ringFacing))));
    for (const auto& i_ : go::list<uint32_t>({uint32_t(0), uint32_t(1), uint32_t(3), uint32_t(4), uint32_t(2)})) {
        uint32_t i = i_;
        r.drawVisitor(r.module_.game_->d8(seen + i), int(r.module_.game_->s16((r.a + ringSides) + uint32_t(2 * i))), int(rise));
    }
    r.module_.game_->putPicture(r.module_.game_->gamePicture(pictureYou), 72, 8, 16, 16, true);
    r.module_.game_->p32(regBall, r.module_.at(ringSizes));
    {
        uint32_t arrow = uint32_t(r.module_.game_->d16(r.a + ringArrow));
        if ((uint8_t(r.module_.game_->d8(r.a + ringFrame) & 3) != 0) && (arrow != 0)) {
            uint32_t picture = r.module_.game_->d32(r.module_.at(ringArrows) + arrow);
            r.module_.game_->putPicture(r.module_.game_->gamePicture(picture), int(r.module_.game_->d16((r.module_.at(ringArrows) + arrow) + 4)), 0, 16, pictureRows, true);
            r.module_.game_->p32(regBall, picture);
        }
    }
}

// drawVisitor draws one who is in a corridor at side.
void Corridor::drawVisitor(uint8_t who, int side, int rise) {
    Corridor r = *this;
    uint32_t picture = r.module_.game_->d32(r.module_.at(ringLooks) + uint32_t(4 * uint32_t(who)));
    if (picture == 0) {
        return;
    }
    int near_ = int(uint8_t(who & nearness));
    uint32_t size = r.module_.at(ringSizes) + uint32_t(4 * uint32_t(near_));
    int width = int(r.module_.game_->s16(size + 2)) - 8;
    if (width == 0) {
        return;
    }
    int hidden = go::shr<int>((int(nearness - rise)), (int(3 - (near_ >> 2))));
    int x = (((side * (near_ + 18)) / 62) + 48) + int(uint32_t(int32_t(r.module_.game_->s16(size))) >> 1);
    r.module_.game_->putPicture(r.module_.game_->gamePicture(picture).from(hidden * width), x, 0, width, pictureRows, true);
}

}  // namespace port
