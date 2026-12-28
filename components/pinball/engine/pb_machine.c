// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// What a table asks of DOS, of the launcher and of the sound driver was read
// in the machine layers of pbf-table (Jeroen Domburg) and of Pinball
// Fantasies: Encore! (Pedro Catalão, tools/oracle). What Pinball Dreams Deluxe
// asks was read in its programs and in the notes of DropIn-Classics/pddnative.

#include "pb_machine.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cpu.h"
#include "cpu_addr_space.h"
#include "pb_epic_sound.h"
#include "pb_music.h"
#include "pb_vga.h"

#define PSP        0x0800u  // the program's prefix; the program follows it
#define BASE       (PSP + 0x10)
#define STUBS      0xF000u  // interrupt n is answered at STUBS:(n * 4)
#define DRAW_INT   0xF1u    // our own: draw_letter()
#define GATE_INT   0xF2u    // our own: epic_sound()
#define RETURN_SEG 0xF800u  // a callback returns to here
#define IRET       0xCF
#define NOP        0x90

uint8_t* pb_ram;
int      pb_loop_budget = 12000;
int      pb_loop_rounds = 8;
int      pb_dreams_budget = 60000;
int      pb_epic_budget   = 120000;

typedef struct {
    uint16_t line, seg, off;
    bool     on;
} callback_t;

#define MAX_LINES 4
#define MAX_KEYS  64

static struct {
    uint32_t*    vram;
    pb_start_t   s;
    bool         running, answered;
    int          rounds;    // of the program's loop since the last interrupt
    uint16_t     next_free;
    callback_t   blank, lines[MAX_LINES], jingle;
    uint8_t      keys[MAX_KEYS];
    int          key_count;
    uint8_t      key_port, last_key;
    uint8_t      highs[PB_HIGHS_MOST];
    uint32_t     highs_at;  // where the program has them, or 0
    int          file;      // what the open file is
    uint32_t     file_at;
    uint8_t*     data;      // of FILE_DATA
    size_t       data_size;
    uint32_t     chance;
    int          most_rounds;
    uint16_t     pick_ip, pick_list;  // find_pick()
    uint8_t*     tune;      // the module that Dreams asked for
    pb_options_t options;
    // Epic: its timer, in ticks of 1193182 Hz
    uint32_t     timer, timer_next, now;
    uint32_t     records;  // of the effects, in the table's memory
    bool         scored;   // the scores are at `records`
    uint8_t      timer_low;
    bool         timer_high, in_timer, saw_retrace;
    int          status_reads;  // of the program's loop, one after the other
    int          retrace;       // so many reads see the retrace
} m;
static pb_host_t   host;
static pb_counts_t counts;

enum { FILE_NONE, FILE_SOUND, FILE_HIGHS_READ, FILE_HIGHS_WRITE, FILE_OPTIONS, FILE_DATA };
#define HANDLE 5

void exec86_abort(void);

static void __attribute__((format(printf, 1, 2))) say(const char* format, ...) {
    if (host.log == NULL) {
        return;
    }
    char    line[160];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    host.log(line);
}

static void lock(void) {
    if (host.lock) {
        host.lock();
    }
}

static void unlock(void) {
    if (host.unlock) {
        host.unlock();
    }
}

static uint32_t linear(uint16_t seg, uint16_t off) {
    return ((uint32_t)seg << 4) + off;
}

static void unknown(const char* what) {
    if (counts.unknown++ < 20) {
        say("%s: ax=%04x bx=%04x cx=%04x dx=%04x", what, CPU_AX, CPU_BX, CPU_CX, CPU_DX);
    }
}

// The caller's flags are on its stack, above the return address.
static void set_carry(bool on) {
    const uint32_t at = linear(CPU_SS, (uint16_t)(CPU_SP + 4));
    write86(at, (uint8_t)((read86(at) & ~1) | (on ? 1 : 0)));
}

static void text_at(uint16_t seg, uint16_t off, char* out, size_t size) {
    size_t n = 0;
    for (; n + 1 < size; n++) {
        const char c = (char)read86(linear(seg, (uint16_t)(off + n)));
        if (c == '\0') {
            break;
        }
        out[n] = c;
    }
    out[n] = '\0';
}

static bool ends_with(const char* text, const char* end) {
    const size_t a = strlen(text), b = strlen(end);
    if (a < b) {
        return false;
    }
    for (size_t i = 0; i < b; i++) {
        char c = text[a - b + i];
        c      = c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
        if (c != end[i]) {
            return false;
        }
    }
    return true;
}

static void close_file(void) {
    free(m.data);
    m.data      = NULL;
    m.data_size = 0;
    m.file      = FILE_NONE;
    m.file_at   = 0;
}

size_t pb_highs_size(pb_game_t game) {
    return game == PB_ILLUSIONS ? 50 : game == PB_FANTASIES || game == PB_EPIC ? 64 : 144;
}

// The 13 bytes that the menu of Dreams writes to DDPCOPTN.BIN: balls (1:
// three), music (1: on), colours (1: grey), slope, four keys of two bytes as
// places in the program's table of keys (left and right Shift, space, arrow
// down), lines (1: 200, 2: 350).
static void dreams_options(uint8_t* o) {
    static const uint8_t keys[8] = {0x05, 0x04, 0x06, 0x40, 0x07, 0x02, 0x1A, 0x01};
    o[0]                         = m.options.balls ? 2 : 1;
    o[1]                         = m.options.music_off ? 2 : 1;
    o[2]                         = m.options.mono ? 1 : 2;
    o[3]                         = m.options.angle ? 1 : 2;
    memcpy(o + 4, keys, sizeof(keys));
    o[12] = m.options.high ? 2 : 1;
}

// Dreams opens a file for reading, and goes on without one that is not there.
static void open_for_dreams(const char* name) {
    if (ends_with(name, ".PD1") || ends_with(name, ".PD2")) {
        // The program reads all its files with the buffer in DI.
        m.highs_at = linear(CPU_DS, CPU_DI);
        m.file     = m.s.highs != NULL ? FILE_HIGHS_READ : FILE_NONE;
    } else if (ends_with(name, "DDPCOPTN.BIN")) {
        m.file = FILE_OPTIONS;
    } else if (m.s.load != NULL) {
        m.data = m.s.load(name, &m.data_size);
        m.file = m.data != NULL ? FILE_DATA : FILE_NONE;
    }
}

static void dos(void) {
    // The name of a sound driver, as the game's SOUND.CFG has it. The program
    // starts that driver; here the answer is "started".
    static const uint8_t sound_cfg[20] = "SB16.SDR";
    char                 name[64];
    switch (CPU_AH) {
        case 0x09: {
            for (size_t i = 0; i < sizeof(name) - 1; i++) {
                name[i]     = (char)read86(linear(CPU_DS, (uint16_t)(CPU_DX + i)));
                name[i + 1] = '\0';
                if (name[i] == '$') {
                    break;
                }
            }
            say("the program says: %s", name);
            break;
        }
        case 0x25: {
            const uint32_t at = CPU_AL * 4u;
            writew86(at, CPU_DX);
            writew86(at + 2, CPU_DS);
            break;
        }
        case 0x30: CPU_AX = 5; break;  // DOS 5.0
        case 0x35: {
            const uint32_t at = CPU_AL * 4u;
            CPU_BX            = readw86(at);
            CPU_ES            = readw86(at + 2);
            break;
        }
        case 0x3C:
        case 0x3D: {
            const bool create = CPU_AH == 0x3C;
            text_at(CPU_DS, CPU_DX, name, sizeof(name));
            close_file();
            if (ends_with(name, "SOUND.CFG") && !create) {
                m.file = FILE_SOUND;
            } else if (m.s.game != PB_FANTASIES) {
                if (create) {
                    m.file = FILE_HIGHS_WRITE;
                } else {
                    open_for_dreams(name);
                }
            } else if (ends_with(name, ".HI")) {
                // Always there: the read tells where the program keeps them.
                m.file = create ? FILE_HIGHS_WRITE : FILE_HIGHS_READ;
            }
            if (m.file == FILE_NONE) {
                say("no file %s", name);
                CPU_AX = 2;
                set_carry(true);
            } else {
                CPU_AX = HANDLE;
                set_carry(false);
            }
            break;
        }
        case 0x3E:
            close_file();
            set_carry(false);
            break;
        case 0x3F: {
            const uint8_t* from = NULL;
            uint32_t       size = 0;
            uint8_t        options[13];
            if (m.file == FILE_SOUND) {
                from = sound_cfg;
                size = sizeof(sound_cfg);
            } else if (m.file == FILE_HIGHS_READ) {
                m.highs_at = linear(CPU_DS, CPU_DX);
                if (m.s.highs != NULL) {
                    from = m.s.highs;
                    size = (uint32_t)pb_highs_size(m.s.game);
                }
            } else if (m.file == FILE_OPTIONS) {
                dreams_options(options);
                from = options;
                size = sizeof(options);
            } else if (m.file == FILE_DATA) {
                from = m.data;
                size = (uint32_t)m.data_size;
            }
            uint32_t n = size > m.file_at ? size - m.file_at : 0;
            n          = n < CPU_CX ? n : CPU_CX;
            for (uint32_t i = 0; i < n; i++) {
                write86(linear(CPU_DS, (uint16_t)(CPU_DX + i)), from[m.file_at + i]);
            }
            if (m.file == FILE_HIGHS_READ) {
                for (uint32_t i = 0; i < pb_highs_size(m.s.game); i++) {
                    m.highs[i] = read86(m.highs_at + i);
                }
            }
            m.file_at += n;
            CPU_AX = (uint16_t)n;
            set_carry(false);
            break;
        }
        case 0x40:
            if (m.file == FILE_HIGHS_WRITE) {
                m.highs_at = linear(CPU_DS, CPU_DX);
            }
            CPU_AX = CPU_CX;
            set_carry(false);
            break;
        case 0x48: {
            const uint32_t want = CPU_BX;
            if (m.next_free + want + 1 > 0xA000) {
                CPU_AX = 8;
                CPU_BX = (uint16_t)(0xA000 - m.next_free - 1);
                set_carry(true);
            } else {
                CPU_AX      = m.next_free;
                m.next_free = (uint16_t)(m.next_free + want + 1);
                set_carry(false);
            }
            break;
        }
        case 0x0E: CPU_AL = 5; break;
        case 0x19: CPU_AL = 3; break;     // Dreams runs on the CD, D:
        case 0x62: CPU_BX = PSP; break;
        case 0x3B:
        case 0x49:
        case 0x4A:
        case 0x4B: set_carry(false); break;
        case 0x4C:
            say("the program ends: %d", CPU_AL);
            m.scored = m.s.game == PB_EPIC && read86(m.records) == 'S' && read86(m.records + 1) == 'C';
            m.running = false;
            exec86_abort();
            break;
        default: unknown("int 21h"); break;
    }
}

static void launcher(void) {
    const uint32_t at = linear(CPU_ES, CPU_BX);
    uint8_t*       o  = (uint8_t*)&m.options;
    switch (CPU_AX) {
        case 0x0000:
            CPU_BL = (uint8_t)m.s.table;
            break;
        case 0x0100:
            for (uint32_t i = 0; i < 6; i++) {
                o[i] = read86(at + i);
            }
            break;
        case 0x0200:
            for (uint32_t i = 0; i < 6; i++) {
                write86(at + i, o[i]);
            }
            break;
        case 0xFFFF: break;  // the program to run next
        default:             // the last key, once
            CPU_AX     = m.last_key;
            m.last_key = 0;
            break;
    }
}

static void driver(void) {
    uint8_t result = 0;
    switch (CPU_AL) {
        case 0x00:
        case 0x0D:
            m.blank.on = false;
            memset(m.lines, 0, sizeof(m.lines));
            if (CPU_AL == 0) {
                lock();
                pb_music_stop();
                unlock();
            }
            break;
        case 0x04:
            lock();
            pb_music_start();
            unlock();
            break;
        case 0x06:
            lock();
            pb_music_volume(CPU_CX);
            unlock();
            break;
        case 0x08:
            // Time for a driver without interrupts. The program's loop calls it
            // once each time round, some 250 times a frame when it has nothing
            // to do: that is the sign to stop.
            if (m.s.game == PB_FANTASIES && ++m.rounds >= m.most_rounds) {
                exec86_abort();
            }
            break;
        case 0x09:
            CPU_AX = (uint16_t)pb_music_position();
            return;
        case 0x0B: m.blank = (callback_t){0, CPU_ES, CPU_DX, true}; break;
        case 0x0C: {
            // One that is at this line already is taken away instead.
            callback_t* room = NULL;
            for (int i = 0; i < MAX_LINES; i++) {
                if (m.lines[i].on && m.lines[i].line == CPU_CX) {
                    m.lines[i].on = false;
                    room          = NULL;
                    break;
                }
                if (!m.lines[i].on && room == NULL) {
                    room = &m.lines[i];
                }
                if (i == MAX_LINES - 1 && room != NULL) {
                    *room = (callback_t){CPU_CX, CPU_ES, CPU_DX, true};
                }
            }
            break;
        }
        case 0x0F:
            lock();
            pb_music_stop();
            unlock();
            break;
        case 0x10:
            lock();
            result = pb_music_jump(CPU_BX);
            unlock();
            break;
        case 0x11:
            lock();
            pb_music_effect(CPU_CL, CPU_BL, CPU_BH, CPU_DL);
            unlock();
            break;
        case 0x12: {
            uint8_t* const old = m.tune;
            if (m.s.game != PB_FANTASIES) {
                char name[64];
                text_at(CPU_DS, CPU_DX, name, sizeof(name));
                m.tune     = m.s.load != NULL ? m.s.load(name, &m.s.module_size) : NULL;
                m.s.module = m.tune;
            }
            lock();
            const bool ok = m.s.module != NULL && pb_music_load(m.s.module, m.s.module_size);
            unlock();
            free(old);
            result = ok ? 0 : 4;
            break;
        }
        case 0x13: m.jingle = (callback_t){0, CPU_ES, CPU_DX, true}; break;
        case 0x15: result = 7; break;  // bit 3: the driver without sound
        case 0x16: {
            const uint32_t t = pb_music_ticks();
            CPU_AX           = (uint16_t)t;
            CPU_DX           = (uint16_t)(t >> 16);
            return;
        }
        default: unknown("int 66h"); break;
    }
    CPU_AL = result;
}

// The inner loop of Dreams that draws one letter of the display, one plane of
// it: two thirds of all its instructions. 16 parts of a letter, each a colour
// at DS:BP and a list at DS:SI: the number of bytes to set, how far it is to the
// next list, and where the bytes are. A part that has its colour is left out.
static void draw_letter(void) {
    uint16_t       si = CPU_SI;
    const uint32_t ds = (uint32_t)CPU_DS << 4, es = (uint32_t)CPU_ES << 4;
    for (int part = 0; part < 16; part++) {
        uint16_t count = readw86(ds + si);
        si             = (uint16_t)(si + 2);
        if (count == 0) {
            continue;
        }
        const uint8_t  colour = read86(ds + (uint16_t)(CPU_BP + part));
        const uint16_t first  = readw86(ds + (uint16_t)(si + 2));
        if (read86(es + (uint16_t)(first + CPU_DI)) == colour) {
            si = (uint16_t)(si + readw86(ds + si));
            continue;
        }
        si = (uint16_t)(si + 2);
        do {
            write86(es + (uint16_t)(readw86(ds + si) + CPU_DI), colour);
            si = (uint16_t)(si + 2);
        } while (--count != 0);
    }
    CPU_SI = si;
}

#define RECORD_SIZE 96  // of an effect: its number of beats a second is at 45h

// Epic Pinball: its front end gives a table one address for all music and
// effects. BX is the function.
static void epic_sound(void) {
    lock();
    switch (CPU_BX) {
        case 0x09: pb_epic_sound_music(false); break;
        case 0x0A: pb_epic_sound_music(true); break;
        case 0x0C: {  // the effect with its record at ES:DI
            const uint32_t at = linear(CPU_ES, CPU_DI);
            CPU_AL = at < m.records ? PB_EPIC_NO_VOICE
                                    : pb_epic_sound_effect((int)((at - m.records) / RECORD_SIZE), readw86(at + 0x45));
            break;
        }
        case 0x0F: pb_epic_sound_end(CPU_AL); break;
        case 0x11: pb_epic_sound_place(CPU_AL, (int16_t)CPU_CX); break;
        case 0x1C: break;  // the table ends
        default: unknown("music"); break;
    }
    unlock();
}

static void service(uint8_t number) {
    switch (number) {
        case 0x10:
            if (CPU_AH == 0) {
                pb_vga_mode(CPU_AL);
            } else if (CPU_AH == 0x0F) {
                CPU_AX = 0x5003;  // text, 80 columns
                CPU_BH = 0;
            }
            break;
        case 0x20:
            m.running = false;
            exec86_abort();
            break;
        case 0x21: dos(); break;
        case 0x33:  // no mouse
            if (CPU_AX == 0) {
                CPU_BX = 0;
            }
            break;
        case 0x65: launcher(); break;
        case 0x66: driver(); break;
        case DRAW_INT: draw_letter(); break;
        case GATE_INT: epic_sound(); break;
        case 0x08:
        case 0x09:
        case 0x1C: break;
        default: unknown("interrupt"); break;
    }
}

// cpu_addr_space.h

uint8_t pb_high_read(uint32_t a) {
    if (a < 0xB0000) {
        return pb_vga_read(a - 0xA0000);
    }
    // The processor fetches the first byte of a service: this is the call.
    if (CPU_CS == STUBS && a == linear(STUBS, CPU_IP) && a < linear(STUBS, 0x400)) {
        if ((a & 3) == 0) {
            service((uint8_t)((a - linear(STUBS, 0)) >> 2));
        }
        return IRET;
    }
    if (CPU_CS == RETURN_SEG && a == linear(RETURN_SEG, 0)) {
        m.answered = true;
        exec86_abort();
        return NOP;
    }
    return 0xFF;
}

void pb_high_write(uint32_t a, uint8_t v) {
    if (a < 0xB0000) {
        pb_vga_write(a - 0xA0000, v);
    }
}

// cpu.c

// Epic waits for the retrace in two places. Its timer interrupt does, and
// that is the end of a picture. The program itself does, in a fade; its game
// loop also looks at what the interrupt says. Some looks in a row are the sign
// that it waits.
static uint8_t epic_status(void) {
    pb_vga.attr_flip = 0;
    if (m.in_timer) {
        m.saw_retrace = true;
        return 9;
    }
    if (m.retrace > 0) {
        m.retrace--;
        return 9;
    }
    if (++m.status_reads >= 6) {
        exec86_abort();
    }
    return 0;
}

static void epic_timer(uint8_t value) {
    if (!m.timer_high) {
        m.timer_low = value;
    } else {
        const uint32_t n = m.timer_low | ((uint32_t)value << 8);
        m.timer          = n != 0 ? n : 0x10000;
        m.timer_next     = m.now + m.timer;
    }
    m.timer_high = !m.timer_high;
}

uint8_t portin(uint16_t port) {
    if (m.s.game == PB_EPIC) {
        if (port == 0x3DA) {
            return epic_status();
        }
        if (port == 0x201) {
            return 0xF0;  // no joystick
        }
    }
    if (port >= 0x3C0 && port <= 0x3DF) {
        return pb_vga_in(port);
    }
    switch (port) {
        case 0x60: return m.key_port;
        case 0x61:
        case 0x21:
        case 0xA1: return 0;
        default: return 0xFF;
    }
}

uint16_t portin16(uint16_t port) {
    const uint8_t low = portin(port);
    return (uint16_t)(low | (portin((uint16_t)(port + 1)) << 8));
}

void portout(uint16_t port, uint8_t val) {
    if (port >= 0x3C0 && port <= 0x3DF) {
        pb_vga_out(port, val);
    } else if (m.s.game == PB_EPIC) {
        if (port == 0x43) {
            m.timer_high = false;
        } else if (port == 0x40) {
            epic_timer(val);
        }
    }
}

void portout16(uint16_t port, uint16_t val) {
    portout(port, (uint8_t)val);
    portout((uint16_t)(port + 1), (uint8_t)(val >> 8));
}

int cpu_hlt_handler(void) {
    return 0;  // go on: the next interrupt is the machine's, not the program's
}

// Runs at most so many instructions. The number that ran.
static uint32_t run(uint32_t limit) {
    const uint32_t left = (uint32_t)exec86(limit);
    counts.instructions += limit - left;
    return limit - left;
}

// Calls a routine of the program from outside, as an interrupt does. What it
// leaves in AX. The program goes on where it was.
static uint16_t call(uint16_t seg, uint16_t off, uint16_t ax, int extra, bool interrupt) {
    const struct cpu was = cpu;
    if (interrupt) {
        cpu_push(makeflagsword());
    }
    for (int i = 0; i < extra; i++) {
        cpu_push(0);
    }
    cpu_push(RETURN_SEG);
    cpu_push(0);
    CPU_CS = seg;
    CPU_IP = off;
    CPU_AX = ax;
    if (interrupt) {
        cpu.ifl = 0;
    }
    m.answered   = false;
    uint32_t all = 0;
    while (!m.answered && m.running && all < 5000000) {
        all += run(20000);
    }
    if (!m.answered && m.running) {
        say("a callback at %04x:%04x does not return", seg, off);
        m.running = false;
    }
    counts.callbacks += all;
    const uint16_t result = CPU_AX;
    cpu                   = was;
    return result;
}

static void call_back(const callback_t* c) {
    if (c->on && m.running) {
        // The driver has one word on the stack: 0, nothing was missed.
        call(c->seg, c->off, 0, 1, false);
    }
}

// Dreams takes the nth thing from a list, round and round, with n from 0 to 7.
// LOOP makes 65536 of the 0: a third of a million instructions, a halt that a
// PC of 1994 had too. Whole rounds change nothing, so they can be left out.
static void find_pick(void) {
    static const uint8_t code[] = {0x8B, 0x17, 0x83, 0xC3, 0x02, 0x85, 0xD2, 0x78, 0xF3, 0xE2, 0xF5};
    const uint8_t* const from   = pb_ram + BASE * 16;
    for (uint32_t i = 4; i < 0x8000; i++) {
        // before it: mov bx, [list]
        if (memcmp(from + i, code, sizeof(code)) == 0 && from[i - 4] == 0x8B && from[i - 3] == 0x1E) {
            m.pick_ip   = (uint16_t)i;
            m.pick_list = (uint16_t)(from[i - 2] | (from[i - 1] << 8));
            return;
        }
    }
    say("the pick from a list was not found");
}

// Puts draw_letter() in the place of the program's loop: an interrupt and a
// jump to the loop's end.
static void replace_draw(void) {
    static const uint8_t code[] = {0x8B, 0x0C, 0x46, 0x46, 0xE3, 0x20, 0x3E, 0x8A, 0x46, 0x00, 0x8B, 0x5C, 0x02, 0x26, 0x38,
                                   0x01, 0x74, 0x12, 0x46, 0x46, 0x8B, 0x1C, 0x26, 0x88, 0x01, 0x46, 0x46, 0xE2, 0xF7, 0x45,
                                   0xFE, 0xCC, 0x75, 0xDE, 0xEB, 0x07, 0x03, 0x34, 0x45, 0xFE, 0xCC, 0x75, 0xD5};
    uint8_t* const       from   = pb_ram + BASE * 16;
    for (uint32_t i = 0; i < 0x8000; i++) {
        if (memcmp(from + i, code, sizeof(code)) == 0) {
            from[i]     = 0xCD;
            from[i + 1] = DRAW_INT;
            from[i + 2] = 0xEB;
            from[i + 3] = (uint8_t)(sizeof(code) - 4);
            return;
        }
    }
    say("the loop that draws the display was not found");
}

static void shorten_pick(void) {
    if (m.pick_ip == 0 || CPU_CX < 1000 || CPU_CS != BASE || CPU_IP < m.pick_ip || CPU_IP > m.pick_ip + 9) {
        return;
    }
    const uint16_t list = readw86(linear(CPU_DS, m.pick_list));
    uint16_t       n    = 0;
    while (n < 500 && (readw86(linear(CPU_DS, (uint16_t)(list + n * 2))) & 0x8000) == 0) {
        n++;
    }
    if (n > 0 && n < 500) {
        CPU_CX = (uint16_t)(CPU_CX - (CPU_CX - 2) / n * n);
    }
}

// Does the program wait in a loop of a few instructions that changes nothing?
// The flags count: stopped between a test and its jump, only they tell that
// the test now ends the wait. Takes the instructions it runs from the limit.
static bool waiting(uint32_t* limit) {
    const uint16_t ip = CPU_IP, cs = CPU_CS, flags = makeflagsword();
    uint16_t       was[8];
    memcpy(was, cpu.regs.wordregs, sizeof(was));
    for (int i = 0; i < 6 && *limit > 0 && m.running; i++) {
        run(1);
        --*limit;
        if (CPU_IP == ip && CPU_CS == cs) {
            return flags == makeflagsword() && memcmp(was, cpu.regs.wordregs, sizeof(was)) == 0;
        }
    }
    return false;
}

// The program's own loop, until it has nothing to do.
static void run_loop(uint32_t limit) {
    if (m.s.game != PB_FANTASIES) {
        while (limit > 0 && m.running && !waiting(&limit)) {
            shorten_pick();
            const uint32_t ran = run(limit < 250 ? limit : 250);
            limit -= ran < limit ? ran : limit;
        }
        return;
    }
    // The game counts the rounds, and takes that number for chance: its lowest
    // bit picks a direction. So the number must not be the same each time.
    m.chance      = m.chance * 1103515245u + 12345u;
    m.most_rounds = pb_loop_rounds + (int)((m.chance >> 16) & 7);
    m.rounds      = 0;
    while (limit > 0 && m.running && m.rounds < m.most_rounds) {
        const uint32_t ran = run(limit);
        limit -= ran < limit ? ran : limit;
    }
}

static void wait_for_interrupts(void);

// Puts epic_sound() in the place of the routine that calls the front end, and
// gives the table its command line: a player, two addresses (eight digits
// each, the first is zero up to '?' for fifteen), the options.
static void epic_prepare(void) {
    static const uint8_t code[] = {0x55, 0x8B, 0xEC, 0x1E, 0x56, 0x57, 0x66, 0x51, 0x66, 0x8B, 0x4E, 0x06};
    bool                 found  = false;
    for (uint32_t i = BASE * 16; i + sizeof(code) < PB_RAM_SIZE; i++) {
        if (memcmp(pb_ram + i, code, sizeof(code)) == 0) {
            pb_ram[i]     = 0xCD;
            pb_ram[i + 1] = GATE_INT;
            pb_ram[i + 2] = 0xCB;
            found         = true;
            break;
        }
    }
    if (!found) {
        say("the way to the music was not found");
    }
    // The records of the effects. At the end the table leaves its scores there.
    const uint16_t records = m.next_free;
    m.next_free            = (uint16_t)(m.next_free + PB_EPIC_EFFECTS * RECORD_SIZE / 16);
    m.records              = linear(records, 0);
    const int players      = m.s.players < 1 ? 1 : m.s.players > PB_EPIC_PLAYERS ? PB_EPIC_PLAYERS : m.s.players;
    char      tail[40];
    int       n = snprintf(tail, sizeof(tail), " %d00000001", players);
    // An address is written low byte first, a digit for four bits
    const uint8_t at[4] = {0, 0, (uint8_t)records, (uint8_t)(records >> 8)};
    for (int i = 0; i < 4; i++) {
        tail[n++] = (char)('0' + (at[i] >> 4));
        tail[n++] = (char)('0' + (at[i] & 15));
    }
    while (n < 1 + 0x1C) {
        tail[n++] = ' ';
    }
    tail[n++]               = '@';
    tail[n++]               = m.options.balls ? '5' : '3';
    tail[n++]               = m.options.angle ? '0' : '1';      // less steep, as it is, steeper
    tail[n++]               = m.options.music_off ? '1' : '3';  // 1: effects, 2: music
    pb_ram[PSP * 16 + 0x80] = (uint8_t)n;
    memcpy(pb_ram + PSP * 16 + 0x81, tail, (size_t)n);
    pb_ram[PSP * 16 + 0x81 + n] = '\r';
    pb_epic_sound_load(m.s.module, m.s.module_size, m.s.effects, m.s.effects_size, m.s.rate);
    m.timer = m.timer_next = 0x10000;
}

// The loop of the program until it waits
static void epic_run(uint32_t limit) {
    while (limit > 0 && m.running) {
        m.status_reads     = 0;
        const uint32_t ran = run(limit < 2000 ? limit : 2000);
        limit -= ran < limit ? ran : limit;
        if (m.status_reads >= 6 || waiting(&limit)) {
            break;
        }
    }
}

static void give_keys(void);

#define EPIC_RATE    60
#define EPIC_PICTURE (1193182u / EPIC_RATE)

static bool epic_frame(void) {
    give_keys();
    uint32_t left  = (uint32_t)pb_epic_budget;
    bool     ended = false;
    m.now          = 0;
    while (!ended && m.running) {
        const uint32_t next  = m.timer_next < EPIC_PICTURE ? m.timer_next : EPIC_PICTURE;
        const uint32_t share = (uint32_t)((uint64_t)pb_epic_budget * (next - m.now) / EPIC_PICTURE);
        epic_run(share < left ? share : left);
        left -= share < left ? share : left;
        m.now = next;
        if (m.timer_next > EPIC_PICTURE) {
            break;
        }
        m.timer_next += m.timer;
        wait_for_interrupts();
        m.in_timer    = true;
        m.saw_retrace = false;
        // The interrupt goes on after the retrace: what it asks of the timer
        // counts from there.
        const uint32_t before = counts.callbacks;
        call(readw86(8 * 4 + 2), readw86(8 * 4), CPU_AX, 0, true);
        m.in_timer = false;
        // The retrace takes 64 us. Is it still there after a short interrupt?
        m.retrace = m.saw_retrace && counts.callbacks - before < 150 ? 2 : 0;
        ended      = m.saw_retrace || m.now >= EPIC_PICTURE;
    }
    // From here in the ticks of the next picture
    const uint32_t end = m.saw_retrace ? m.now : EPIC_PICTURE;
    if (!m.saw_retrace) {
        m.retrace = 2;
    }
    m.timer_next       = m.timer_next > end ? m.timer_next - end : 1;
    m.saw_retrace      = false;
    return m.running;
}

static void wait_for_interrupts(void) {
    for (int i = 0; i < 20000 && !cpu.ifl && m.running; i++) {
        run(8);
    }
}

bool pb_machine_init(void* (*allocate)(size_t bytes)) {
    if (pb_ram == NULL) {
        pb_ram = allocate(PB_RAM_SIZE + 16);
    }
    if (m.vram == NULL) {
        m.vram = allocate(PB_VGA_WORDS * 4);
    }
    return pb_ram != NULL && m.vram != NULL;
}

uint32_t* pb_machine_vram(void) {
    return m.vram;
}

void pb_machine_host(const pb_host_t* h) {
    host = *h;
}

static uint32_t le16(const uint8_t* p) {
    return p[0] | ((uint32_t)p[1] << 8);
}

bool pb_machine_start(const pb_start_t* start) {
    uint32_t* const vram = m.vram;
    close_file();
    free(m.tune);
    memset(&m, 0, sizeof(m));
    m.vram    = vram;
    m.s       = *start;
    m.options = start->options;
    memset(&counts, 0, sizeof(counts));
    memset(pb_ram, 0, PB_RAM_SIZE);
    pb_vga_reset(vram);

    const uint8_t* const p    = start->program;
    const size_t         size = start->program_size;
    if (p == NULL || size < 0x1C || p[0] != 'M' || p[1] != 'Z') {
        say("not a program");
        return false;
    }
    const size_t header = le16(p + 8) * 16, last = le16(p + 2);
    size_t       end = le16(p + 4) * 512;
    end -= last ? 512 - last : 0;
    if (end > size || header >= end || (size_t)BASE * 16 + (end - header) > PB_RAM_SIZE) {
        say("a program of the wrong size");
        return false;
    }
    memcpy(pb_ram + BASE * 16, p + header, end - header);
    const size_t table = le16(p + 0x18), relocations = le16(p + 6);
    for (size_t i = 0; i < relocations; i++) {
        if (table + i * 4 + 4 > size) {
            return false;
        }
        const uint8_t* e  = p + table + i * 4;
        const size_t   at = (BASE + le16(e + 2)) * 16 + le16(e);
        if (at + 2 > PB_RAM_SIZE) {
            return false;
        }
        writew86((uint32_t)at, (uint16_t)(readw86((uint32_t)at) + BASE));
    }
    pb_ram[PSP * 16]     = 0xCD;  // int 20h
    pb_ram[PSP * 16 + 1] = 0x20;
    if (m.s.game == PB_EPIC) {
        m.next_free = (uint16_t)(BASE + (end - header + 15) / 16 + 0x101);
        epic_prepare();
    } else if (m.s.game != PB_FANTASIES) {
        // The command line: the table, from 0
        pb_ram[PSP * 16 + 0x80] = 2;
        pb_ram[PSP * 16 + 0x81] = ' ';
        pb_ram[PSP * 16 + 0x82] = (uint8_t)('0' + m.s.table - 1);
        pb_ram[PSP * 16 + 0x83] = '\r';
        find_pick();
        replace_draw();
    }
    writew86(0x463, 0x3D4);  // the BIOS's note of the card's port
    for (uint32_t n = 0; n < 256; n++) {
        writew86(n * 4, (uint16_t)(n * 4));
        writew86(n * 4 + 2, STUBS);
    }
    if (m.s.game != PB_EPIC) {
        m.next_free = (uint16_t)(BASE + (end - header + 15) / 16 + le16(p + 0x0A) + 1);
    }

    memset(&cpu, 0, sizeof(cpu));
    CPU_DS = CPU_ES = PSP;
    CPU_SS          = (uint16_t)(BASE + le16(p + 0x0E));
    CPU_SP          = (uint16_t)le16(p + 0x10);
    CPU_CS          = (uint16_t)(BASE + le16(p + 0x16));
    CPU_IP          = (uint16_t)le16(p + 0x14);
    cpu.ifl         = 1;
    m.running       = true;
    return true;
}

void pb_machine_end(void) {
    m.running = false;
    lock();
    pb_music_load(NULL, 0);
    pb_epic_sound_unload();
    unlock();
    close_file();
    free(m.tune);
    m.tune = NULL;
}

void pb_machine_key(uint8_t code) {
    if (m.key_count < MAX_KEYS) {
        m.keys[m.key_count++] = code;
    }
}

static void give_keys(void) {
    for (int i = 0; i < m.key_count && m.running; i++) {
        wait_for_interrupts();
        m.key_port = m.keys[i];
        m.last_key = m.keys[i];
        call(readw86(9 * 4 + 2), readw86(9 * 4), CPU_AX, 0, true);
    }
    m.key_count = 0;
}

bool pb_machine_frame(void) {
    counts.frames++;
    pb_vga.status_reads = 0;
    if (m.s.game == PB_EPIC) {
        return epic_frame();
    }
    if (!m.blank.on) {
        // The program starts, or ends: as fast as it goes.
        for (int i = 0; i < 100 && !m.blank.on && m.running; i++) {
            run(3000);
        }
        give_keys();
        return m.running;
    }
    lock();
    const int place = pb_music_question();
    unlock();
    if (place >= 0 && m.jingle.on) {
        wait_for_interrupts();
        const uint8_t to = (uint8_t)call(m.jingle.seg, m.jingle.off, (uint16_t)place, 0, false);
        lock();
        pb_music_answer(to);
        unlock();
    }
    give_keys();
    // The refresh starts with the retrace; then the lines of the screen.
    wait_for_interrupts();
    call_back(&m.blank);
    pb_vga_layout_t v;
    pb_vga_layout(&v);
    const int budget = m.s.game == PB_FANTASIES ? pb_loop_budget : pb_dreams_budget;
    int       done   = 0;
    for (int from = 0;;) {
        const callback_t* next = NULL;
        for (int i = 0; i < MAX_LINES; i++) {
            if (m.lines[i].on && m.lines[i].line >= from && (next == NULL || m.lines[i].line < next->line)) {
                next = &m.lines[i];
            }
        }
        if (next == NULL || !m.running) {
            break;
        }
        const callback_t c  = *next;
        int              at = v.height > 0 ? budget * c.line / v.height : 0;
        at                  = at > budget ? budget : at;
        if (at > done) {
            run_loop((uint32_t)(at - done));
            done = at;
        }
        wait_for_interrupts();
        call_back(&c);
        from = c.line + 1;
    }
    if (m.running && done < budget) {
        run_loop((uint32_t)(budget - done));
    }
    return m.running;
}

int pb_machine_rate(void) {
    if (m.s.game == PB_EPIC) {
        return EPIC_RATE;
    }
    return m.options.high || m.s.game != PB_FANTASIES ? 70 : 60;
}

// A picture of Epic's table: 400 lines of 80 words. The second one follows it.
#define EPIC_HEAD   20
#define EPIC_SECOND ((EPIC_HEAD + 400) * 80)

int pb_machine_table_lines(void) {
    if (m.s.game == PB_EPIC) {
        return EPIC_HEAD + 400;
    }
    return m.s.game == PB_FANTASIES ? 33 + 576 : 24 + 512;
}

void pb_machine_table_place(int* lines, uint32_t* further) {
    pb_vga_layout_t v;
    pb_vga_layout(&v);
    *lines   = EPIC_HEAD;
    *further = m.s.game == PB_EPIC && v.start >= EPIC_SECOND ? EPIC_SECOND - EPIC_HEAD * 80 : 0;
}

void pb_machine_sound(int16_t* out, int frames) {
    if (m.s.game == PB_EPIC) {
        pb_epic_sound_render(out, frames);
    } else {
        pb_music_render(out, frames);
    }
}

bool pb_machine_scores(uint32_t scores[PB_EPIC_PLAYERS]) {
    for (int i = 0; m.scored && i < PB_EPIC_PLAYERS; i++) {
        const uint32_t at = m.records + 2 + (uint32_t)i * 4;
        scores[i]         = readw86(at) | ((uint32_t)readw86(at + 2) << 16);
    }
    return m.scored;
}

const uint8_t* pb_machine_highs(void) {
    if (m.s.game == PB_EPIC) {
        return NULL;
    }
    const size_t size = pb_highs_size(m.s.game);
    if (m.highs_at == 0 || m.highs_at + size > PB_RAM_SIZE || memcmp(m.highs, pb_ram + m.highs_at, size) == 0) {
        return NULL;
    }
    memcpy(m.highs, pb_ram + m.highs_at, size);
    return m.highs;
}

void pb_machine_counts(pb_counts_t* out) {
    *out = counts;
    memset(&counts, 0, sizeof(counts));
}
