// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// In port::Game: the routines written by hand.

uint8_t  d8(uint32_t a) const { return mem[a]; }
uint16_t d16(uint32_t a) const {
    GO_IN_RANGE((uint64_t)a + 2 <= (uint64_t)mem.n, "d16");
    return little16(mem.p + a);
}
int16_t  s16(uint32_t a) const { return (int16_t)d16(a); }
uint32_t d32(uint32_t a) const {
    GO_IN_RANGE((uint64_t)a + 4 <= (uint64_t)mem.n, "d32");
    return little32(mem.p + a);
}
void p8(uint32_t a, uint8_t v) { mem[a] = v; }
void p16(uint32_t a, uint16_t v) {
    GO_IN_RANGE((uint64_t)a + 2 <= (uint64_t)mem.n, "p16");
    memcpy(mem.p + a, &v, 2);
}
void p32(uint32_t a, uint32_t v) {
    GO_IN_RANGE((uint64_t)a + 4 <= (uint64_t)mem.n, "p32");
    memcpy(mem.p + a, &v, 4);
}
uint16_t big16(uint32_t a) const { return (uint16_t)__builtin_bswap16(d16(a)); }
uint32_t big32(uint32_t a) const { return __builtin_bswap32(d32(a)); }

void run(uint32_t address);
void typeName();
void driver(uint32_t function);
void loadDriver(uint32_t name, uint32_t file, uint32_t entry);
Module module(bool* ok);

// There is no CD.
void askCD(uint32_t) {}
void setCDVolume(uint8_t) {}
