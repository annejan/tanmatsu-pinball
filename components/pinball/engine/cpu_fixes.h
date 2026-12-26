// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Instructions that Fake86 (fake86/cpu.c) does in another way than the 386 of
// a PC of 1994. cpu_changes.cmake puts this file into the build's copy of
// cpu.c. host/cpudiff.cpp found them and checks them.

// The carry was added to the second value first, which lost it for 0xFF + 1.
static inline void fix_sbb8(uint8_t a, uint8_t b, uint8_t carry) {
    const uint16_t r = (uint16_t)(a - b - carry);
    flag_szp8((uint8_t)r);
    cpu.cf = (r >> 8) & 1;
    cpu.of = ((r ^ a) & (a ^ b) & 0x80) != 0;
    cpu.af = ((a ^ b ^ r) >> 4) & 1;
}

static inline void fix_sbb16(uint16_t a, uint16_t b, uint16_t carry) {
    const uint32_t r = (uint32_t)a - b - carry;
    flag_szp16((uint16_t)r);
    cpu.cf = (r >> 16) & 1;
    cpu.of = ((r ^ a) & (a ^ b) & 0x8000) != 0;
    cpu.af = ((a ^ b ^ r) >> 4) & 1;
}

// The scores are decimal digits. The carry from before was lost when the low
// digit was adjusted.
static void fix_daa(void) {
    const uint8_t was   = cpu.regs.byteregs[regal];
    const bool    carry = cpu.cf;
    uint8_t       al    = was;
    cpu.cf              = 0;
    if ((al & 0x0F) > 9 || cpu.af) {
        cpu.cf = carry || al > 0xF9;
        al += 6;
        cpu.af = 1;
    } else {
        cpu.af = 0;
    }
    if (was > 0x99 || carry) {
        al += 0x60;
        cpu.cf = 1;
    }
    cpu.regs.byteregs[regal] = al;
    flag_szp8(al);
}

static void fix_das(void) {
    const uint8_t was   = cpu.regs.byteregs[regal];
    const bool    carry = cpu.cf;
    uint8_t       al    = was;
    cpu.cf              = 0;
    if ((al & 0x0F) > 9 || cpu.af) {
        cpu.cf = carry || al < 6;
        al -= 6;
        cpu.af = 1;
    } else {
        cpu.af = 0;
    }
    if (was > 0x99 || carry) {
        al -= 0x60;
        cpu.cf = 1;
    }
    cpu.regs.byteregs[regal] = al;
    flag_szp8(al);
}

// The adjustment goes over from AL to AH.
static void fix_aaa(int by) {
    if ((cpu.regs.byteregs[regal] & 0x0F) > 9 || cpu.af) {
        cpu.regs.wordregs[regax] = (uint16_t)(cpu.regs.wordregs[regax] + by);
        cpu.af = cpu.cf = 1;
    } else {
        cpu.af = cpu.cf = 0;
    }
    cpu.regs.byteregs[regal] &= 0x0F;
}

// Counts are taken modulo 32, a count of 0 leaves the flags as they are, and
// a rotation changes the overflow flag only when it is by 1.
static IRAM_ATTR uint32_t fix_shift(uint32_t v, unsigned count, unsigned bits) {
    const uint32_t top = 1u << (bits - 1), mask = (top << 1) - 1;
    count &= 31;
    if (count == 0) {
        return v;
    }
    const uint32_t was = v;
    switch (reg) {
        case 0:
            count &= bits - 1;
            v      = ((v << count) | (v >> (bits - count))) & mask;
            cpu.cf = v & 1;
            cpu.of = ((v & top) != 0) ^ cpu.cf;
            return v;
        case 1:
            count &= bits - 1;
            v      = ((v >> count) | (v << (bits - count))) & mask;
            cpu.cf = (v & top) != 0;
            cpu.of = ((v ^ (v << 1)) & top) != 0;
            return v;
        case 2:
            for (; count > 0; count--) {
                const uint32_t out = (v & top) != 0;
                v                  = ((v << 1) | cpu.cf) & mask;
                cpu.cf             = (uint8_t)out;
            }
            cpu.of = ((v & top) != 0) ^ cpu.cf;
            return v;
        case 3:
            for (; count > 0; count--) {
                const uint32_t out = v & 1;
                v                  = (v >> 1) | (cpu.cf ? top : 0);
                cpu.cf             = (uint8_t)out;
            }
            cpu.of = ((v ^ (v << 1)) & top) != 0;
            return v;
        case 5:
            cpu.cf = (v >> (count - 1)) & 1;
            cpu.of = (was & top) != 0;
            v >>= count;
            break;
        case 7: {
            const int32_t s = bits == 8 ? (int32_t)(int8_t)v : (int32_t)(int16_t)v;
            cpu.cf          = (uint8_t)((s >> (count - 1)) & 1);
            cpu.of          = 0;
            v               = (uint32_t)(s >> count) & mask;
            break;
        }
        default: {
            const uint64_t s = (uint64_t)v << count;
            cpu.cf           = (uint8_t)((s >> bits) & 1);
            v                = (uint32_t)s & mask;
            cpu.of           = ((v & top) != 0) ^ cpu.cf;
            break;
        }
    }
    if (bits == 8) {
        flag_szp8((uint8_t)v);
    } else {
        flag_szp16((uint16_t)v);
    }
    return v;
}

// Carry and overflow say that the upper half is more than the sign.
static inline void fix_imul8(uint8_t by) {
    const int32_t r          = (int32_t)(int8_t)cpu.regs.byteregs[regal] * (int8_t)by;
    cpu.regs.wordregs[regax] = (uint16_t)r;
    cpu.cf = cpu.of = r != (int8_t)r;
}

static inline void fix_imul16(uint16_t by) {
    const int32_t r          = (int32_t)(int16_t)cpu.regs.wordregs[regax] * (int16_t)by;
    cpu.regs.wordregs[regax] = (uint16_t)r;
    cpu.regs.wordregs[regdx] = (uint16_t)((uint32_t)r >> 16);
    cpu.cf = cpu.of = r != (int16_t)r;
}

// The rest of a division has the sign of the value that is divided. The
// divisor of the byte form lost its sign.
static void fix_idiv8(uint16_t value, uint8_t by) {
    const int32_t a = (int16_t)value, b = (int8_t)by;
    if (b == 0 || a / b > 127 || a / b < -128) {
        intcall86(0);
        return;
    }
    cpu.regs.byteregs[regal] = (uint8_t)(a / b);
    cpu.regs.byteregs[regah] = (uint8_t)(a % b);
}

static void fix_idiv16(uint32_t value, uint16_t by) {
    const int64_t a = (int32_t)value, b = (int16_t)by;
    if (b == 0 || a / b > 32767 || a / b < -32768) {
        intcall86(0);
        return;
    }
    const int32_t n = (int32_t)value, d = (int16_t)by;
    cpu.regs.wordregs[regax] = (uint16_t)(n / d);
    cpu.regs.wordregs[regdx] = (uint16_t)(n % d);
}

// The address of an exchange can use the register that it changes.
static inline void fix_xchg8(void) {
    const uint8_t a = getreg8(reg), b = readrm8(rm);
    if (mode < 3) {
        write86(ea, a);
    } else {
        setreg8(rm, a);
    }
    setreg8(reg, b);
}

static inline void fix_xchg16(void) {
    const uint16_t a = getreg16(reg), b = readrm16(rm);
    if (mode < 3) {
        writew86(ea, a);
    } else {
        setreg16(rm, a);
    }
    setreg16(reg, b);
}
