// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the tables' code sees of the PC: some registers for its calls of the
// DOS extender and the sound driver, the memory by selector, the ports and the
// video card. The names are those of pinball-illusions-native.

#pragma once

#include "go.h"

namespace port {

using namespace go;

// The card's memory with the four planes side by side: a table's row is 336
// bytes that follow each other.
struct Card {
    uint8_t* pixels = nullptr;  // 0x40000
    uint8_t  dac[768];
    uint32_t dacCount;
    uint8_t  seq[8], crtc[32], attr[32];
    uint8_t  seqAt, crtcAt, attrAt, misc, status;
    bool     attrData;
    int      dacWrite;

    void Mode(uint16_t ax);
    void Out(uint16_t port, uint8_t v);
    uint8_t In(uint16_t port);
    void Write(uint16_t a, uint8_t v) {
        uint8_t* const p    = pixels + (uint32_t)a * 4;
        const uint8_t  mask = seq[2];
        if (mask & 1) p[0] = v;
        if (mask & 2) p[1] = v;
        if (mask & 4) p[2] = v;
        if (mask & 8) p[3] = v;
    }
};

struct CPU {
    uint32_t EAX, EBX, ECX, EDX, ESI;
    uint16_t CS, DS, ES, FS;
    uint32_t CSB, DSB, ESB, FSB;
    bool     CF, ZF, SF;

    Slice<uint8_t> Mem;
    Card           Video;

    static constexpr int SELECTORS = 128;
    uint32_t Bases[SELECTORS];

    uint16_t AX() const { return (uint16_t)EAX; }
    uint16_t BX() const { return (uint16_t)EBX; }
    uint16_t CX() const { return (uint16_t)ECX; }
    uint8_t  AL() const { return (uint8_t)EAX; }
    uint8_t  BL() const { return (uint8_t)EBX; }
    uint8_t  CL() const { return (uint8_t)ECX; }
    uint8_t  DL() const { return (uint8_t)EDX; }
    uint8_t  AH() const { return (uint8_t)(EAX >> 8); }
    uint8_t  BH() const { return (uint8_t)(EBX >> 8); }
    uint8_t  CH() const { return (uint8_t)(ECX >> 8); }
    void SetAX(uint16_t v) { EAX = (EAX & 0xFFFF0000u) | v; }
    void SetBX(uint16_t v) { EBX = (EBX & 0xFFFF0000u) | v; }
    void SetCX(uint16_t v) { ECX = (ECX & 0xFFFF0000u) | v; }
    void SetDX(uint16_t v) { EDX = (EDX & 0xFFFF0000u) | v; }
    void SetAL(uint8_t v) { EAX = (EAX & 0xFFFFFF00u) | v; }
    void SetBL(uint8_t v) { EBX = (EBX & 0xFFFFFF00u) | v; }
    void SetCL(uint8_t v) { ECX = (ECX & 0xFFFFFF00u) | v; }
    void SetDL(uint8_t v) { EDX = (EDX & 0xFFFFFF00u) | v; }
    void SetAH(uint8_t v) { EAX = (EAX & 0xFFFF00FFu) | (uint32_t)v << 8; }
    void SetBH(uint8_t v) { EBX = (EBX & 0xFFFF00FFu) | (uint32_t)v << 8; }
    void SetCH(uint8_t v) { ECX = (ECX & 0xFFFF00FFu) | (uint32_t)v << 8; }

    uint32_t Base(uint16_t s) const {
        GO_IN_RANGE((s >> 3) < SELECTORS, "selector");
        return Bases[s >> 3];
    }
    void SetCS(uint16_t s) { CS = s, CSB = Base(s); }
    void SetDS(uint16_t s) { DS = s, DSB = Base(s); }
    void SetES(uint16_t s) { ES = s, ESB = Base(s); }
    void SetFS(uint16_t s) { FS = s, FSB = Base(s); }
    void SetGS(uint16_t) {}

    uint16_t R16(uint32_t a) const {
        GO_IN_RANGE((uint64_t)a + 2 <= (uint64_t)Mem.n, "R16");
        return little16(Mem.p + a);
    }
    uint32_t R32(uint32_t a) const {
        GO_IN_RANGE((uint64_t)a + 4 <= (uint64_t)Mem.n, "R32");
        return little32(Mem.p + a);
    }

    // engine.cpp
    void    Int(uint8_t n);
    void    Out(uint16_t port, uint8_t v) { Video.Out(port, v); }
    uint8_t In(uint16_t port);
    bool    Hook(uint32_t address);
};

// A table's video game (Go's interface).
struct VideoGame {
    std::function<void()> begin;
    std::function<bool()> step;
    VideoGame() = default;
    template <typename T, typename = decltype(std::declval<T&>().step())>
    VideoGame(T game) : begin([game]() mutable { game.begin(); }), step([game]() mutable { return game.step(); }) {}
};

}  // namespace port
