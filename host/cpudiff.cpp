// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Runs random instructions on two processors that have nothing in common:
// Fake86 with this port's changes, and the one of Pinball Fantasies: Encore!
// Registers, defined flags and memory must be the same after each.
//   cpudiff [instructions] [seed]

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "oracle/Cpu.h"

extern "C" {
#include "cpu.h"
#include "cpu_addr_space.h"
int      exec86(uint32_t);
uint8_t* pb_ram;
uint8_t  pb_high_read(uint32_t) { return 0xFF; }
void     pb_high_write(uint32_t, uint8_t) {}
uint8_t  portin(uint16_t p) { return (uint8_t)(p * 7 + 1); }
uint16_t portin16(uint16_t p) { return (uint16_t)(portin(p) | portin(p + 1) << 8); }
static uint32_t ports;
void     portout(uint16_t p, uint8_t v) { ports = ports * 31 + p * 256u + v; }
void     portout16(uint16_t p, uint16_t v) { portout(p, (uint8_t)v); portout(p + 1, (uint8_t)(v >> 8)); }
int      cpu_hlt_handler(void) { return 0; }
}

namespace {
constexpr uint32_t kSize = 0x100000;
struct TestBus : oracle::Bus {
    std::vector<uint8_t>  mem = std::vector<uint8_t>(kSize);
    std::vector<uint32_t> written;
    uint32_t              ports = 0, last = 0;
    bool                  wrapped = false;  // a word lay over the end of its segment
    void see(uint32_t a) {
        wrapped |= last == a + 0xFFFF;
        last = a;
    }
    uint8_t read(uint32_t a) override {
        see(a); return a % kSize < PB_RAM_SIZE ? mem[a % kSize] : 0xFF; }
    void    write(uint32_t a, uint8_t v) override {
        see(a);
        a %= kSize;
        if (a < PB_RAM_SIZE) { mem[a] = v; written.push_back(a); }
    }
    uint8_t portIn(uint16_t p) override { return (uint8_t)(p * 7 + 1); }
    void    portOut(uint16_t p, uint8_t v) override { ports = ports * 31 + p * 256u + v; }
    bool    interrupt(uint8_t) override { return false; }
};

uint32_t state;
uint32_t rnd() { state ^= state << 13; state ^= state >> 17; state ^= state << 5; return state; }
// Edge values more often than chance would give them
uint16_t value() {
    static const uint16_t edge[] = {0, 1, 0x7F, 0x80, 0xFF, 0x100, 0x7FFF, 0x8000, 0xFFFF, 0xFFFE, 0x0F, 0x10, 0xFF00, 0x00FE};
    return rnd() % 4 == 0 ? edge[rnd() % (sizeof(edge) / 2)] : (uint16_t)rnd();
}

constexpr uint16_t CF = 1, PF = 4, AF = 0x10, ZF = 0x40, SF = 0x80, DF = 0x400, IF = 0x200, OF = 0x800;
constexpr uint16_t kAll = CF | PF | AF | ZF | SF | DF | IF | OF;

// The flags that an instruction leaves in a defined state
uint16_t defined(uint8_t op, uint8_t modrm, unsigned count) {
    const int  sub   = (modrm >> 3) & 7;
    const bool logic = (op < 0x40 && ((op >> 3) == 1 || (op >> 3) == 4 || (op >> 3) == 6) && (op & 7) < 6) ||
                       (op >= 0x80 && op <= 0x83 && (sub == 1 || sub == 4 || sub == 6)) || op == 0x84 || op == 0x85 ||
                       op == 0xA8 || op == 0xA9 || ((op == 0xF6 || op == 0xF7) && sub < 2);
    if (logic) return kAll & ~AF;
    if (op == 0xF6 || op == 0xF7) {
        if (sub == 4 || sub == 5) return CF | OF | DF | IF;
        if (sub >= 6) return DF | IF;
    }
    if (op == 0x69 || op == 0x6B) return CF | OF | DF | IF;
    if (op == 0xC0 || op == 0xC1 || (op >= 0xD0 && op <= 0xD3)) {
        const unsigned n    = count & 31;
        const unsigned bits = (op & 1) ? 16 : 8;
        if (n == 0) return kAll;
        uint16_t f = sub < 4 ? kAll : (uint16_t)(kAll & ~AF);
        if (n != 1) f &= ~OF;
        if (sub >= 4 && sub != 7 && n > bits) f &= ~CF;
        return f;
    }
    // The other processor forgets the borrow of the low digit in DAS; the
    // manual of the 386 has it in the carry.
    if (op == 0x2F) return kAll & ~OF & ~CF;
    if (op == 0x27) return kAll & ~OF;
    if (op == 0x37 || op == 0x3F) return CF | AF | DF | IF;
    if (op == 0xD4 || op == 0xD5) return PF | ZF | SF | DF | IF;
    return kAll;
}

bool wanted(uint8_t op) {
    switch (op) {
        case 0x0F: case 0x26: case 0x2E: case 0x36: case 0x3E:  // the test puts these prefixes itself
        case 0x62: case 0x63: case 0x64: case 0x65: case 0x66: case 0x67:
        case 0x6C: case 0x6D: case 0x6E: case 0x6F:
        case 0x82: case 0x9B: case 0xC8: case 0xCC: case 0xCD: case 0xCE: case 0xD6:
        case 0xD8: case 0xD9: case 0xDA: case 0xDB: case 0xDC: case 0xDD: case 0xDE: case 0xDF:
        case 0xF0: case 0xF1: case 0xF2: case 0xF3: case 0xF4: return false;
        default: return true;
    }
}
}  // namespace

int main(int argc, char** argv) {
    const long total = argc > 1 ? atol(argv[1]) : 3000000;
    state            = argc > 2 ? (uint32_t)atol(argv[2]) : 12345;
    TestBus     bus;
    oracle::Cpu other(bus);
    pb_ram = (uint8_t*)malloc(PB_RAM_SIZE + 16);
    for (uint32_t i = 0; i < PB_RAM_SIZE; i++) pb_ram[i] = bus.mem[i] = (uint8_t)rnd();
    std::map<int, long> bad;
    long                ran = 0, all_bad = 0, wraps = 0;
    for (long n = 0; n < total; n++) {
        uint8_t op;
        do op = (uint8_t)rnd(); while (!wanted(op));
        uint8_t modrm = (uint8_t)rnd();
        // Instructions that do not exist
        const int sub = (modrm >> 3) & 7;
        if (op == 0xFE && sub > 1) modrm &= 0xCF;
        if (op == 0xFF && (sub == 7 || ((sub == 3 || sub == 5) && modrm >= 0xC0))) modrm = 0xC0;
        if ((op == 0xC4 || op == 0xC5 || op == 0x8D) && modrm >= 0xC0) modrm &= 0x3F;
        if (op == 0x8C || op == 0x8E) modrm &= 0xDF;
        if (op == 0x8E && ((modrm >> 3) & 3) == 1) modrm |= 0x10;  // not: mov cs
        if (op == 0xC6 || op == 0xC7 || op == 0x8F) modrm &= 0xC7;
        if ((op == 0xC0 || op == 0xC1 || (op >= 0xD0 && op <= 0xD3)) && sub == 6) modrm &= 0xCF;

        if (op == 0xD4 && modrm == 0) modrm = 10;

        const uint16_t cs = (uint16_t)(0x1000 + rnd() % 0x1000), ip = (uint16_t)(rnd() % 0xFF00);
        uint8_t        code[12];
        int            len = 0;
        if (rnd() % 5 == 0) code[len++] = (uint8_t)(0x26 + 8 * (rnd() % 4));
        const bool string = (op >= 0xA4 && op <= 0xA7) || (op >= 0xAA && op <= 0xAF);
        bool       rep    = false;
        if (string && rnd() % 2) { code[len++] = (uint8_t)(0xF2 + rnd() % 2); rep = true; }
        code[len++] = op;
        code[len++] = modrm;
        while (len < 12) { const uint16_t v = value(); code[len++] = (uint8_t)v; }
        for (int i = 0; i < 12; i++) {
            const uint32_t a = (uint32_t)cs * 16 + ip + (uint32_t)i;
            pb_ram[a] = bus.mem[a] = code[i];
        }
        memset(&cpu, 0, sizeof(cpu));
        for (int i = 0; i < 8; i++) other.r[i] = cpu.regs.wordregs[i] = value();
        if (rep) other.r[1] = cpu.regs.wordregs[1] = (uint16_t)(rnd() % 20);
        // Words that lie over the end of a segment are a difference between
        // real processors too: not in this test.
        for (int i : {4, 5, 6, 7, 3}) {
            uint16_t& v = cpu.regs.wordregs[i];
            if (i == 4 || string) v = (uint16_t)(0x200 + v % 0xF000);
            other.r[i] = v;
        }
        for (int i = 0; i < 4; i++) other.s[i] = cpu.segregs[i] = (uint16_t)(0x100 + rnd() % 0x8F00);
        other.s[1] = cpu.segregs[1] = cs;
        other.ip = cpu.ip = ip;
        const uint16_t flags = (uint16_t)((rnd() & (CF | PF | AF | ZF | SF | DF | IF | OF)) | 2);
        other.flags = flags;
        decodeflagsword(flags);
        other.halted = false;
        bus.written.clear();
        bus.wrapped = false;
        bus.ports = ports = 0;
        const unsigned count = op == 0xC0 || op == 0xC1 ? 0 : (op >= 0xD2 ? other.r[1] & 0xFF : 1);
        // A division that has no answer goes to interrupt 0, with return
        // addresses that differ between processors.
        const auto divide = [&] {
            if ((op != 0xF6 && op != 0xF7) || ((modrm >> 3) & 7) < 6) return false;
            return true;
        }();
        for (uint32_t i = 0; i < 0x400; i++) pb_ram[i] = bus.mem[i] = 0;
        const struct cpu before = cpu;
        bool overflow = false;
        try {
            other.step();
        } catch (const oracle::CpuError& e) {
            overflow = divide;  // that processor stops there; a real one goes to interrupt 0
            if (!divide) {
                printf("%02x: %s\n", op, e.what());
                return 1;
            }
        }
        int guard = 0;
        do exec86(1); while (rep && ++guard < 64 && cpu.ip == ip && cpu.segregs[1] == cs);
        ran++;
        const bool trapped = overflow || (divide && other.s[1] == 0 && other.ip == 0);
        bool       same    = true;
        const char* why    = "";
        if (trapped) {
            same = cpu.segregs[1] == 0 && cpu.ip == 0;
            why  = "trap";
        } else {
            unsigned c = count;
            if (op == 0xC0 || op == 0xC1) {  // the count is the last byte
                c = 255;
                const uint32_t end = (uint32_t)cs * 16 + (uint16_t)(other.ip - 1);
                c = bus.mem[end];
            }
            const uint16_t mask = defined(op, modrm, c);
            for (int i = 0; i < 8; i++) if (other.r[i] != cpu.regs.wordregs[i]) { same = false; why = "register"; }
            for (int i = 0; i < 4; i++) if (other.s[i] != cpu.segregs[i]) { same = false; why = "segment"; }
            if (other.ip != cpu.ip) { same = false; why = "ip"; }
            if (((other.flags ^ makeflagsword()) & mask) != 0 && op != 0xCF && op != 0x9D) { same = false; why = "flags"; }
            if (bus.ports != ports) { same = false; why = "ports"; }
        }
        if (!trapped) for (uint32_t a : bus.written) if (bus.mem[a] != pb_ram[a] && op != 0x9C) { same = false; why = "memory"; }
        bool own_code = false;
        for (uint32_t a : bus.written) own_code |= a - ((uint32_t)cs * 16 + ip) < 12;
        if (bus.wrapped || own_code) {
            // A word over the end of its segment: a 386 stops there (interrupt
            // 13). An instruction that writes over itself: no two processors
            // do the same.
            wraps++;
            same = true;
            memcpy(pb_ram, bus.mem.data(), PB_RAM_SIZE);
        }
        if (!same) {
            all_bad++;
            const bool group = (op >= 0x80 && op <= 0x83) || op == 0xF6 || op == 0xF7 || op == 0xFE || op == 0xFF ||
                               op == 0xC0 || op == 0xC1 || (op >= 0xD0 && op <= 0xD3);
            const int id = op * 8 + (group ? (modrm >> 3) & 7 : 0);
            if (bad[id]++ < 2) {
                printf("%02x /%d %-8s rep %d ax %04x cx %04x dx %04x bx %04x flags %04x -> flags %04x want %04x, "
                       "ax %04x want %04x, cx %04x want %04x, ip %04x want %04x\n",
                       op, (modrm >> 3) & 7, why, rep, before.regs.wordregs[0], before.regs.wordregs[1],
                       before.regs.wordregs[2], before.regs.wordregs[3], flags, makeflagsword(), other.flags,
                       cpu.regs.wordregs[0], other.r[0], cpu.regs.wordregs[1], other.r[1], cpu.ip, other.ip);
            }
        }
        // The same memory again for the next one
        for (uint32_t a : bus.written) pb_ram[a] = bus.mem[a];
        if (n % 4096 == 0 || trapped || !same) memcpy(pb_ram, bus.mem.data(), PB_RAM_SIZE);
    }
    printf("%ld instructions (%ld left out), %ld differ, in %zu kinds\n", ran, wraps, all_bad,
           bad.size());
    return all_bad == 0 ? 0 : 1;
}
