// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The PC around the tables: what internal/dos, internal/vga and the skipped
// parts of internal/port of pinball-illusions-native do there.

#include "engine.h"

#include <csetjmp>
#include <cstdio>
#include <vector>

#include "gen/port.h"
#include "sound.h"

using namespace port;

namespace {

// The program's image is not at 0, so that a pointer of 0 is not in it.
constexpr uint32_t BASE = 0x1000, PAGE = 0x1000;
constexpr uint32_t HEADER = 0x24, IMAGE_MOST = 0x80000;
constexpr uint32_t MEMORY = 0x380000;

constexpr uint16_t SEL_CODE = 0x08, SEL_DATA = 0x10, SEL_VIDEO = 0x30, FIRST_SELECTOR = 0x48;

// variables of the program
constexpr uint32_t GAME_STATE = 0xCBCC, LAST_KEY2 = 0xCC2F, KEY_STATE = 0xD984, KEY_TOGGLES = 0xDA84;
constexpr uint32_t MUSIC_KIND = 0xF5C2, MUSIC_ORDER = 0xF5C6, MUSIC_SLOT = 0xF5C8, MUSIC_TRACK = 0xF5BE;
constexpr uint32_t MUSIC_OPTIONS = 0xCB97, FIRST_MUSIC = 0xF470, NEXT_MODULE = 0x9CE6;
constexpr uint32_t OPTION_TILT = 0xA1, FIRST_SCORES = 0x8AC;

struct Block {
    uint32_t at, size;
    bool     used;
};

struct Engine {
    ill_start_t start;
    CPU         c;
    Game        g;
    uint8_t*    memory;
    uint32_t    heap, image, most;
    std::vector<Block> blocks;  // from the image's end on, without holes
    bool        taken[CPU::SELECTORS];

    std::vector<Routine> routines;  // by address
    uint32_t vector_at;
    uint16_t vector_sel;
    bool     on_frame, on_retrace, on_jingle;  // what the driver calls
    bool     undrawn, timer, ready;
    uint32_t frames;

    sound::Driver* sound;
    struct {
        uint16_t order, slot;
        uint8_t  options;
        bool     repeat;
    } music;
    bool change, again;
    int  rest;
    bool typing;  // a name

    uint8_t highs[ILL_HIGHS_SIZE];
    jmp_buf out;
};

Engine* e;
ill_counts_t counts;

[[noreturn]] void leave(ill_result_t result) { longjmp(e->out, 1 + (int)result); }

[[noreturn]] void stop(const char* why) {
    char line[96];
    snprintf(line, sizeof(line), "Illusions stops: %s", why);
    if (e == nullptr) {
        abort();
    }
    e->start.log(line);
#ifdef GO_CHECK
    abort();
#endif
    leave(ILL_FAILED);
}

struct Locked {
    Locked() { e->start.lock(); }
    ~Locked() { e->start.unlock(); }
};

// Memory, in pages

uint32_t allocate(uint32_t bytes) {
    const uint32_t n = std::max((bytes + PAGE - 1) & ~(PAGE - 1), PAGE);
    size_t         i = 0;
    while (i < e->blocks.size() && (e->blocks[i].used || e->blocks[i].size < n)) {
        i++;
    }
    if (i == e->blocks.size()) {
        if (bytes > MEMORY || n > MEMORY - e->heap) {
            stop("out of memory");
        }
        e->blocks.push_back({e->heap, n, true});
        e->heap += n;
        e->most = std::max(e->most, e->heap);
    } else {
        if (e->blocks[i].size > n) {
            const Block rest = {e->blocks[i].at + n, e->blocks[i].size - n, false};
            e->blocks[i].size = n;
            e->blocks.insert(e->blocks.begin() + (int)i + 1, rest);
        }
        e->blocks[i].used = true;
    }
    memset(e->memory + e->blocks[i].at, 0, n);
    return e->blocks[i].at;
}

void release(uint32_t at) {
    for (size_t i = 0; i < e->blocks.size(); i++) {
        if (e->blocks[i].at == at && e->blocks[i].used) {
            e->blocks[i].used = false;
            for (size_t k = i + 1; k-- > (i > 0 ? i - 1 : 0);) {
                if (k + 1 < e->blocks.size() && !e->blocks[k].used && !e->blocks[k + 1].used) {
                    e->blocks[k].size += e->blocks[k + 1].size;
                    e->blocks.erase(e->blocks.begin() + (int)k + 1);
                }
            }
            return;
        }
    }
}

uint16_t selector(uint32_t base) {
    for (int i = FIRST_SELECTOR >> 3; i < CPU::SELECTORS; i++) {
        if (!e->taken[i]) {
            e->taken[i]   = true;
            e->c.Bases[i] = base;
            return (uint16_t)(i << 3);
        }
    }
    stop("out of selectors");
}

bool own(uint16_t s) { return s >= FIRST_SELECTOR && (s >> 3) < CPU::SELECTORS && e->taken[s >> 3]; }

// Files

uint8_t* open_file(uint32_t at, size_t* size, char name[32]) {
    int n = 0;
    for (; n < 31 && e->c.Mem[at + (uint32_t)n] != 0; n++) {
        const char ch = (char)e->c.Mem[at + (uint32_t)n];
        name[n]       = ch == '\\' ? '/' : ch >= 'a' && ch <= 'z' ? (char)(ch - 32) : ch;
    }
    name[n] = '\0';
    return e->start.load(name, size);
}

void missing(const char* name) {
    char line[64];
    snprintf(line, sizeof(line), "not there: %s", name);
    e->start.log(line);
}

void load_file() {
    CPU&      c = e->c;
    char      name[32];
    size_t    size;
    const uint32_t at = c.DSB + c.EDX;
    if (strcmp((const char*)&c.Mem[at], "NOSOUND.SDR") == 0) {  // ours
        c.SetAX(selector(allocate(16)));
        c.EDX = 16;
        return;
    }
    uint8_t* const data = open_file(at, &size, name);
    if (data == nullptr) {
        missing(name);
        c.CF = true;
        return;
    }
    const uint32_t to = allocate((uint32_t)size);
    memcpy(e->memory + to, data, size);
    free(data);
    c.SetAX(selector(to));
    c.EDX = (uint32_t)size;
}

// Frames

void show_drawn() {
    if (e->undrawn && !e->start.drawn()) {
        leave(ILL_LEFT);
    }
    e->undrawn = false;
}

void next_frame() {
    if (!e->start.frame()) {
        leave(ILL_LEFT);
    }
    e->frames++;
    counts.frames++;
    if (e->on_frame) {
        e->g.countFrame();
    }
    if (e->on_retrace) {
        e->g.moveScreen();
    }
}

// Music. The CD version plays tracks for the longer pieces, but each of these
// is in the modules too.

void ask_first() {
    Game&          g = e->g;
    const uint32_t r = g.d32(FIRST_MUSIC);
    e->music         = {g.d16(r + 4), g.d16(r + 6), g.d8(r + 10), true};
}

void ask_again() {
    e->g.p16(MUSIC_KIND, 0xFFFE);
    e->g.p16(MUSIC_ORDER, e->music.order);
    e->g.p16(MUSIC_SLOT, e->music.slot);
}

// The tune of a game's end goes on with the table's first music by itself on
// tables 1 and 3. On 2 and 4 it stops, and the original stays silent then.
void attract_again() {
    constexpr int REST = 60;  // frames for the last notes
    if (e->g.d16(GAME_STATE) != stateAttract || !e->sound->Halted()) {
        e->rest = 0;
        return;
    }
    if (++e->rest < REST) {
        return;
    }
    e->rest = 0;
    ask_first();
    e->change = true;
}

void music_frame() {
    Game&         g     = e->g;
    const int16_t kind  = g.s16(MUSIC_KIND);
    const bool    track = g.d16(MUSIC_TRACK) != 0;
    if (e->again) {
        g.p16(NEXT_MODULE, 0);
        e->again = false;
    }
    if (kind == 0 && !track) {
        attract_again();
    }
    if (kind < 0 || (kind == 0 && track)) {
        e->music  = {g.d16(MUSIC_ORDER), g.d16(MUSIC_SLOT), g.d8(MUSIC_OPTIONS), false};
        e->change = false;
    } else if (kind == 0 && e->change && !e->sound->InJingle()) {
        ask_again();
        g.p8(MUSIC_OPTIONS, e->music.options);
        e->change = false;
        e->again  = e->music.repeat;
    }
    g.p16(MUSIC_TRACK, 0);
}

}  // namespace

// What go.h leaves open

namespace go {

namespace {
struct Link {
    Link *before, *after;
};
Link all_blocks = {&all_blocks, &all_blocks};
constexpr size_t LINK = (sizeof(Link) + 7) & ~(size_t)7;
}  // namespace

void fatal(const char* where) { stop(where); }

void* take(size_t bytes) {
    Link* const b = (Link*)calloc(1, LINK + bytes);
    if (b == nullptr) {
        stop("no memory for a list");
    }
    *b                       = {&all_blocks, all_blocks.after};
    all_blocks.after->before = b;
    all_blocks.after         = b;
    return (char*)b + LINK;
}

void give(void* p) {
    Link* const b    = (Link*)((char*)p - LINK);
    b->before->after = b->after;
    b->after->before = b->before;
    free(b);
}

// leave() jumps over the ends of functions, and their lists stay.
static void give_all() {
    while (all_blocks.after != &all_blocks) {
        give((char*)all_blocks.after + LINK);
    }
}

Slice<uint8_t> AppendUint(Slice<uint8_t> s, uint64_t v, int) {
    char digits[24];
    snprintf(digits, sizeof(digits), "%llu", (unsigned long long)v);
    for (const char* p = digits; *p; p++) {
        s = append(s, (uint8_t)*p);
    }
    return s;
}

}  // namespace go

namespace port {

// The video card: the registers that a table reads back or that say what is on
// the screen.

void Card::Mode(uint16_t ax) {
    if (ax >> 8 != 0) {
        return;
    }
    misc    = 0x63;
    seq[2]  = 15;
    seq[4]  = 0x0E;
    attr[0x13] = 0;
    memset(crtc, 0, sizeof(crtc));
    if ((ax & 0x80) == 0) {
        memset(pixels, 0, 0x40000);
    }
}

void Card::Out(uint16_t port, uint8_t v) {
    switch (port) {
        case 0x3C0:
            if (attrData) {
                attr[attrAt & 31] = v;
            } else {
                attrAt = v;
            }
            attrData = !attrData;
            break;
        case 0x3C2: misc = v; break;
        case 0x3C4: seqAt = v; break;
        case 0x3C5: seq[seqAt & 7] = v; break;
        case 0x3C8: dacWrite = v * 3; break;
        case 0x3C9:
            dac[dacWrite % 768] = v & 63;
            dacWrite++;
            dacCount++;
            break;
        case 0x3D4: crtcAt = v; break;
        case 0x3D5:
            if (crtcAt >= 7 || !(crtc[0x11] & 0x80)) {
                crtc[crtcAt & 31] = v;
            }
            break;
        default: break;
    }
}

uint8_t Card::In(uint16_t port) {
    switch (port) {
        case 0x3C5: return seq[seqAt & 7];
        case 0x3CC: return misc;
        case 0x3D5: return crtc[crtcAt & 31];
        case 0x3DA:
            attrData = false;
            status ^= 9;
            return status;
        default: return 0;
    }
}

uint8_t CPU::In(uint16_t port) {
    if (port == 0x40) {  // the timer, read after one frame
        const uint16_t n = (uint16_t)(-(1193180 / ill_rate()) - 1);
        e->timer         = !e->timer;
        return (uint8_t)(e->timer ? n : n >> 8);
    }
    return Video.In(port);
}

// The DOS extender: int 92h memory, 93h selectors and vectors, 94h files
void CPU::Int(uint8_t n) {
    CF = false;
    if (n == 0x10) {
        Video.Mode(AX());
        return;
    }
    const uint16_t s = BX();
    switch (n << 8 | AH()) {
        case 0x9202: release(EBX); break;
        case 0x9205:
            if (own(s)) {
                release(Base(s));
                e->taken[s >> 3] = false;
            }
            break;
        case 0x9209: EAX = allocate(EBX); break;
        case 0x920A: SetAX(selector(allocate(EBX))); break;
        case 0x9303:
            SetES(e->vector_sel);
            EDX = e->vector_at;
            break;
        case 0x9304:
            e->vector_sel = ES;
            e->vector_at  = EDX;
            break;
        case 0x9305: SetAX(SEL_VIDEO); break;
        case 0x9308: SetAX(selector(Base(s))); break;
        case 0x930D:
            if (own(s)) {
                e->taken[s >> 3] = false;
            }
            break;
        case 0x9401: load_file(); break;
        case 0x9405: copy(Mem.from(DSB + EDX), text("NOSOUND.SDR\0")); break;
        case 0x9406: break;  // the record: ill_highs() has the scores
        default: {
            char line[40];
            snprintf(line, sizeof(line), "int %02X AX=%04X", n, AX());
            stop(line);
        }
    }
}

bool CPU::Hook(uint32_t address) {
    switch (address) {
        case 0x3D372:  // a frame of a fade
            e->undrawn = true;
            show_drawn();
            next_frame();
            break;
        case 0x298BC:  // the wait for the next frame
            while (e->g.mem[frameDone] != 0xFF) {
                show_drawn();
                next_frame();
                e->undrawn = true;
            }
            break;
        case 0x298EE:  // balls, flippers and lamps are drawn
            e->ready = true;
            show_drawn();
            break;
        case 0x9BE5:  // the module, not the CD's track
            ask_first();
            e->g.p16(MUSIC_TRACK, 0);
            ask_again();
            return true;
        case 0x9DC7: music_frame(); break;
        default: stop("an unknown hook");
    }
    return false;
}

// The sound driver's one entry
void Game::driver(uint32_t function) {
    sound::Driver* const d = e->sound;
    // A module is read from the card without the lock: it takes some time.
    sound::Module* module = nullptr;
    if (function == drvLoad) {
        char   name[32];
        size_t size;
        uint8_t* const data = open_file(c->ESB + c->EDX, &size, name);
        if (data != nullptr) {
            module = sound::decode(data, size);
            ::free(data);
        }
        if (module == nullptr) {
            missing(name);
        }
    }
    const Locked locked;
    switch (function) {
        case drvInit: break;
        case drvStart: d->Start(); break;
        case drvPause: d->Pause(); break;
        case drvSilent: d->Stop(); break;
        case drvLoad: sound::load(d, c->BL(), module); break;
        case drvUnload: sound::unload(d, c->BL()); break;
        case drvPoll:
            if (e->on_jingle && d->Ended()) {
                p8(jingleEnded, 0xFF);
            }
            break;
        case drvSample: d->Sample(c->DL(), c->CH(), c->CL(), c->BL(), c->BH()); break;
        case drvPlay: d->Play(c->CL(), c->BL()); break;
        case drvRaw: {
            const uint32_t at = c->FSB + c->ESI;
            d->Raw(c->DL(), c->Mem.sub(at, (int64_t)at + c->ECX), c->BL(), c->BH());
            break;
        }
        case drvJingle: d->Jingle(c->CL(), c->BL()); break;
        case drvEnd:
            d->Stop();
            e->on_frame = e->on_retrace = e->on_jingle = false;
            break;
        case drvVolume: d->SetVolume(c->BX()); break;
        case drvTicks: c->EAX = (uint32_t)((uint64_t)e->frames * 50 / (uint32_t)ill_rate()); break;
        case drvFrame: e->on_frame = c->EDX != UINT32_MAX; break;
        case drvScreen: e->on_retrace = c->EDX != UINT32_MAX; break;
        case drvEnded: e->on_jingle = c->EDX != UINT32_MAX; break;
        case drvBusy: c->EAX = d->Busy(c->DL()) ? 1 : 0; break;
        default: stop("an unknown function of the sound driver");
    }
}

void Game::loadDriver(uint32_t name, uint32_t file, uint32_t) { load(name, file); }

// The table's own routines, in its module

constexpr uint32_t SET_GAME = 0xB5;  // where the routine for a new game is

Module Game::module(bool* ok) {
    const uint32_t base = d32(vars() + resetTable) - SET_GAME;
    const auto     at   = modules.find(d32(vars() + bonusCount) - base);
    *ok                 = at != modules.end();
    return Module{this, base, *ok ? at->second : nullptr};
}

// Lets the player type three letters. Enter ends it at once. A letter that was
// chosen and not taken yet stands in the name already.
void Game::typeName() {
    constexpr uint16_t LETTERS = 3;
    p16(nameLength, 0);
    memset(&mem[nameTyped], ' ', LETTERS);
    const auto ask = [this] {
        clearDisplay();
        print(textEnter);
        print(textEnterName);
    };
    ask();
    p8(keyTyped, 0);
    e->typing = true;
    while (d16(nameLength) < LETTERS) {
        const uint16_t n = d16(nameLength);
        print(textName);
        if (pressed(keyDelete) && n != 0) {
            p8(nameTyped + n, ' ');
            p16(nameLength, n - 1);
            p8(nameTyped + n - 1, ' ');
        } else if (pressed(launchKey)) {
            e->typing = false;
            return;
        } else if (const uint8_t key = d8(keyTyped); key != 0) {
            const uint8_t letter = d8(nameKeys + key);
            if ((letter & 0x80) == 0) {
                p8(nameTyped + n, letter);
                p16(nameLength, n + 1);
            }
        }
        p8(keyTyped, 0);
        nameWait(1);
        ask();
    }
    e->typing = false;
    print(textName);
    nameWait(frames(3));
}

// Runs the routine that the program has at an address.
void Game::run(uint32_t address) {
    const auto at = std::lower_bound(e->routines.begin(), e->routines.end(), address,
                                     [](const Routine& r, uint32_t a) { return r.Addr < a; });
    if (at != e->routines.end() && at->Addr == address) {
        at->Run();
        return;
    }
    bool   ok;
    Module m = module(&ok);
    if (ok) {
        const ModuleData& d = *m.data;
        if (address == d32(vars() + bonusCount)) {
            m.showCount(d.count);
            return;
        }
        if (address == m.base + SET_GAME) {
            if (d.newGame) d.newGame(m);
            return;
        }
        if (address == m.base + d.setBall) {
            if (d.newBall) d.newBall(m);
            return;
        }
        if (d.video && address == m.base + d.begin) {
            d.video(m).begin();
            return;
        }
        if (d.video && address == m.base + d.step) {
            c->ZF = !d.video(m).step();
            return;
        }
    }
    char line[32];
    snprintf(line, sizeof(line), "no routine at %X", (unsigned)address);
    stop(line);
}

}  // namespace port

// The way in

namespace {

bool load_program() {
    size_t         size;
    uint8_t* const d = e->start.load("ILLUSION.386", &size);
    if (d == nullptr) {
        missing("ILLUSION.386");
        return false;
    }
    const uint32_t image = size > HEADER ? little32(d + 4) : 0;
    bool good = size > HEADER && image > 0x40000 && image <= IMAGE_MOST && size >= HEADER + image &&
                memcmp(d + HEADER + 0x7B4, "Thank you", 9) == 0;
    if (good) {
        uint8_t* const to = e->memory + BASE;
        memcpy(to, d + HEADER, image);
        for (size_t r = HEADER + image; r + 5 <= size; r += 5) {
            const uint32_t at = little32(d + r);
            if (at > image - 2) {
                good = false;
                break;
            }
            memcpy(to + at, &SEL_DATA, 2);
        }
    }
    free(d);
    if (!good) {
        e->start.log("ILLUSION.386 is another version, or damaged");
        return false;
    }
    e->image = BASE + image;
    e->heap  = (e->image + PAGE - 1) & ~(PAGE - 1);
    return true;
}

void set_options() {
    Game&              g = e->g;
    const ill_start_t& s = e->start;
    // The scores of all tables are the game's own at first.
    copy(g.mem.sub(optionScores, optionScores + 4 * ILL_HIGHS_SIZE), g.mem.from(FIRST_SCORES));
    if (s.highs != nullptr) {
        memcpy(&g.mem[optionScores + ILL_HIGHS_SIZE * (s.table - 1)], s.highs, ILL_HIGHS_SIZE);
    }
    g.p8(optionBalls, s.balls);
    g.p8(optionAngle, s.angle);
    g.p8(optionScroll, s.scrolling);
    g.p8(optionMost, 0);
    g.p8(OPTION_TILT, 0);
    g.p8(optionMode, s.high ? 0 : mode320);
    memcpy(e->highs, &g.mem[optionScores + ILL_HIGHS_SIZE * (s.table - 1)], ILL_HIGHS_SIZE);
}

}  // namespace

ill_result_t ill_play(const ill_start_t* start) {
    volatile ill_result_t result = ILL_FAILED;  // stop() comes back here by longjmp
    if (start->table < 1 || start->table > ILL_TABLES || start->rate != sound::Rate) {
        return result;
    }
    e         = new Engine{};
    e->start  = *start;
    e->memory = (uint8_t*)start->allocate(MEMORY);
    if (e->memory == nullptr) {
        start->log("no memory for Illusions");
        delete e;
        e = nullptr;
        return result;
    }
    CPU& c         = e->c;
    c.Mem          = Slice<uint8_t>(e->memory, MEMORY);
    c.Video.pixels = start->pixels;
    c.Bases[SEL_CODE >> 3] = c.Bases[SEL_DATA >> 3] = BASE;
    c.SetCS(SEL_CODE);
    c.SetDS(SEL_DATA);
    c.SetES(SEL_DATA);
    e->g.c   = &c;
    e->g.mem = c.Mem.from(BASE);
    const int end = setjmp(e->out);
    if (end == 0) {
        if (load_program()) {
            sound::Driver* const d = sound::create();
            const bool           off = start->music_off;
            d->Silent = [off](bool jingle) { return off && !jingle; };
            for (const Routine& r : e->g.Routines()) {
                e->routines.push_back(r);
            }
            std::sort(e->routines.begin(), e->routines.end(),
                      [](const Routine& a, const Routine& b) { return a.Addr < b.Addr; });
            start->lock();
            e->sound = d;
            start->unlock();
            set_options();
            c.Video.Mode(0x13);
            e->g.playTable((uint8_t)start->table);
            result = e->ready ? ILL_ENDED : ILL_FAILED;
        }
    } else {
        result = (ill_result_t)(end - 1);
    }
    counts.memory          = e->most;
    sound::Driver* const d = e->sound;
    Engine* const        was = e;
    start->lock();  // the sound's task looks at these
    e->sound = nullptr;
    e        = nullptr;
    start->unlock();
    if (d != nullptr) {
        sound::unload(d, 0);
        sound::unload(d, 1);
        delete d;
    }
    free(was->memory);
    delete was;
    go::give_all();
    return result;
}

int ill_rate(void) { return (e->c.Video.misc & 0xC0) == 0xC0 ? 60 : 70; }

bool ill_typing(void) { return e->typing && e->g.d16(nameLength) < 3; }

// The keys that choose a letter. False: not one of them
static bool choose(uint8_t code) {
    static const char letters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    constexpr int     COUNT = sizeof(letters) - 1;
    Game&             g     = e->g;
    const uint16_t    n     = g.d16(nameLength);
    uint8_t&          now   = g.mem[nameTyped + n];
    if (code == 0x2A || code == 0x36) {
        const char* const at = strchr(letters, now);
        now = (uint8_t)letters[((at != nullptr ? at - letters : 0) + (code == 0x36 ? 1 : COUNT - 1)) % COUNT];
        return true;
    }
    if ((code == 0x1C || code == 0x39) && now != ' ') {
        g.p16(nameLength, n + 1);
        return true;
    }
    return false;
}

void ill_key(uint8_t code, bool down) {
    Game& g = e->g;
    if (e->vector_at != tableKeys || (down && ill_typing() && choose(code))) {
        return;
    }
    if (!down) {
        g.p8(KEY_STATE + code, 0);
        g.p8(nothingHeld, 0xFF);
        return;
    }
    g.p8(KEY_STATE + code, 0xFF);
    g.p8(nothingHeld, 0);
    g.p8(KEY_TOGGLES + code, g.d8(KEY_TOGGLES + code) ^ 0xFF);
    g.p8(keyTyped, code & 0x7F);
    g.p8(LAST_KEY2, code & 0x7F);
}

bool ill_no_game(void) { return e->ready && e->g.d16(GAME_STATE) == stateAttract; }

void ill_sound(int16_t* out, int frames) {
    if (e == nullptr || e->sound == nullptr) {
        memset(out, 0, (size_t)frames * 4);
        return;
    }
    sound::render(e->sound, out, frames);
}

const uint8_t* ill_highs(void) {
    if (e == nullptr || !e->ready) {
        return nullptr;
    }
    const uint8_t* const now = &e->g.mem[e->g.vars() + highScores];
    if (memcmp(now, e->highs, ILL_HIGHS_SIZE) == 0) {
        return nullptr;
    }
    memcpy(e->highs, now, ILL_HIGHS_SIZE);
    return e->highs;
}

bool ill_get_high(const uint8_t* highs, int n, uint8_t digits[12], char name[4]) {
    static const uint8_t order[6] = {5, 4, 9, 8, 7, 6};
    const uint8_t* const p        = highs + n * 10;
    bool                 good     = true;
    for (int i = 0; i < 6; i++) {
        digits[i * 2]     = p[order[i]] >> 4;
        digits[i * 2 + 1] = p[order[i]] & 15;
        good              = good && digits[i * 2] <= 9 && digits[i * 2 + 1] <= 9;
    }
    for (int i = 0; i < 3; i++) {
        name[i] = p[i] >= ' ' && p[i] <= '~' ? (char)p[i] : ' ';
    }
    name[3] = '\0';
    return good;
}

void ill_video(ill_video_t* out) {
    const Card&      v = e->c.Video;
    const VideoMode& m = videoModes[e->start.high ? 0 : mode320];
    const int        lines = e->start.high ? 1 : 2;
    out->dac       = v.dac;
    out->dac_count = v.dacCount;
    out->width     = e->start.high ? 336 : 320;
    out->height    = e->start.high ? 350 : 240;
    out->start     = v.crtc[0x0C] << 8 | v.crtc[0x0D];
    out->split     = m.split / lines + 1;
    out->pan       = v.attr[0x13] >> 1 & 3;
}

void ill_counts(ill_counts_t* out) {
    *out          = counts;
    counts.frames = 0;
}
