# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The changes to Fake86 (sources.cmake). engine/cpu_fixes.h has the new code
# and says why. "return" or "break" before old code: the old code stays in the
# copy and is not reached.

pb_replace("#include \"cpu_addr_space.h\"\n" "#include <stdbool.h>\n#include \"cpu_addr_space.h\"\n")
# After the helpers that the new code needs, before the first shift
pb_replace("static IRAM_ATTR uint8_t op_grp2_8(uint8_t cnt) {\n"
           "#include \"cpu_fixes.h\"\n\nstatic IRAM_ATTR uint8_t op_grp2_8(uint8_t cnt) {\n\treturn (uint8_t)fix_shift(oper1b, cnt, 8);\n")
pb_replace("static IRAM_ATTR uint16_t op_grp2_16(uint8_t cnt) {\n"
           "static IRAM_ATTR uint16_t op_grp2_16(uint8_t cnt) {\n\treturn (uint16_t)fix_shift(oper1, cnt, 16);\n")
pb_replace("static inline void op_sbb8(void) {"
           "static inline void fix_sbb8(uint8_t a, uint8_t b, uint8_t carry);\nstatic inline void fix_sbb16(uint16_t a, uint16_t b, uint16_t carry);\n\nstatic inline void op_sbb8(void) {")
pb_replace("\tflag_sbb8(oper1b, oper2b, cpu.cf);" "\tfix_sbb8(oper1b, oper2b, cpu.cf);")
pb_replace("\tflag_sbb16(oper1, oper2, cpu.cf);" "\tfix_sbb16(oper1, oper2, cpu.cf);")
pb_replace("static inline void op_idiv8(uint16_t valdiv, uint8_t divisor) {\n"
           "static inline void op_idiv8(uint16_t valdiv, uint8_t divisor) {\n\tfix_idiv8(valdiv, divisor);\n\treturn;\n")
pb_replace("static void op_idiv16(uint32_t valdiv, uint16_t divisor) {\n"
           "static void op_idiv16(uint32_t valdiv, uint16_t divisor) {\n\tfix_idiv16(valdiv, divisor);\n\treturn;\n")
pb_replace("static IRAM_ATTR inline void op_grp3_8(void) {\n"
           "static IRAM_ATTR inline void op_grp3_8(void) {\n\tif (reg == 5) {\n\t\tfix_imul8(oper1b);\n\t\treturn;\n\t}\n")
pb_replace("static IRAM_ATTR inline void op_grp3_16(void) {\n"
           "static IRAM_ATTR inline void op_grp3_16(void) {\n\tif (reg == 5) {\n\t\tfix_imul16(oper1);\n\t\treturn;\n\t}\n")
pb_replace("if (temp3 & 0xFFFF0000L) {" "if ((int32_t)temp3 != (int16_t)temp3) {")
pb_replace("case 0x27: /* 27 DAA */" "case 0x27: /* 27 DAA */\n\t\t\tfix_daa();\n\t\t\tbreak;")
pb_replace("case 0x2F: /* 2F DAS */" "case 0x2F: /* 2F DAS */\n\t\t\tfix_das();\n\t\t\tbreak;")
pb_replace("case 0x37: /* 37 AAA ASCII */" "case 0x37: /* 37 AAA ASCII */\n\t\t\tfix_aaa(0x106);\n\t\t\tbreak;")
pb_replace("case 0x3F: /* 3F AAS ASCII */" "case 0x3F: /* 3F AAS ASCII */\n\t\t\tfix_aaa(-0x106);\n\t\t\tbreak;")
# PUSH SP puts the old value on the stack since the 286.
pb_replace("push(cpu.regs.wordregs[regsp] - 2);" "push(cpu.regs.wordregs[regsp]);")
# PUSH of a byte keeps its sign.
pb_replace("push(getmem8(cpu.segregs[regcs], cpu.ip));" "push(signext(getmem8(cpu.segregs[regcs], cpu.ip)));")
pb_replace("oper1b = getreg8(reg);\n\t\t\tsetreg8(reg, readrm8(rm));\n\t\t\twriterm8(rm, oper1b);" "fix_xchg8();")
pb_replace("oper1 = getreg16(reg);\n\t\t\tsetreg16(reg, readrm16(rm));\n\t\t\twriterm16(rm, oper1);" "fix_xchg16();")
# AAM and AAD: the flags are those of AL.
pb_replace("flag_szp16(cpu.regs.wordregs[regax]);\n\t\t\tbreak;\n\n\t\tcase 0xD5:" "flag_szp8(cpu.regs.byteregs[regal]);\n\t\t\tbreak;\n\n\t\tcase 0xD5:")
pb_replace("cpu.regs.byteregs[regal]);\n\t\t\tcpu.sf = 0;" "cpu.regs.byteregs[regal]);\n\t\t\tflag_szp8(cpu.regs.byteregs[regal]);")
pb_replace("read86(cpu.useseg * 16 + (cpu.regs.wordregs[regbx]) +\n\t\t\t\t   cpu.regs.byteregs[regal]);"
           "read86(cpu.useseg * 16 + (uint16_t)(cpu.regs.wordregs[regbx] + cpu.regs.byteregs[regal]));")
