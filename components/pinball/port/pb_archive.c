// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// After tools/pmax.py of https://github.com/voobrazimoe/pinball-illusions-native
// (66ea378).

#include "pb_archive.h"

#include <stdlib.h>
#include <string.h>

#include "pb_files.h"
#include "pb_platform.h"

// The archive: the number of files and the length of the list, two bytes each;
// then for each file its name (each byte turned left by 3 bits, 0 at the end),
// its place, size and packed size.
#define START     0x5C50
#define NAME      32
#define MOST_LIST 0x2000
#define MOST_FILE (4u << 20)

typedef struct {
    char     name[NAME];
    uint32_t place, size, packed;
} entry_t;

static entry_t* entries;
static int      count = -1;  // not looked

static uint32_t le32(const uint8_t* p) {
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void read_list(void) {
    count                 = 0;
    pb_part_t* const part = pb_part_open(PB_FILES_ILLUSIONS, "ILLUSION.EXE");
    uint8_t* const   list = malloc(MOST_LIST);
    uint8_t          head[4];
    if (part != NULL && list != NULL && pb_part_read(part, START, head, 4)) {
        const int    files = head[0] | head[1] << 8;
        const size_t size  = (size_t)(head[2] | head[3] << 8);
        entries            = files > 0 && files < 1000 ? calloc((size_t)files, sizeof(*entries)) : NULL;
        if (entries != NULL && size <= MOST_LIST && pb_part_read(part, START + 4, list, size)) {
            for (size_t at = 0; count < files;) {
                entry_t* const e = &entries[count];
                size_t         n = 0;
                while (at + n < size && list[at + n] != 0 && n < NAME) {
                    const uint8_t b = list[at + n];
                    const char    c = (char)(b >> 3 | b << 5);
                    e->name[n++]    = c == '\\' ? '/' : c >= 'a' && c <= 'z' ? (char)(c - 32) : c;
                }
                if (n == NAME || at + n + 13 > size) {
                    break;  // damaged from here on
                }
                e->place  = le32(list + at + n + 1);
                e->size   = le32(list + at + n + 5);
                e->packed = le32(list + at + n + 9);
                at += n + 13;
                count++;
            }
        }
    }
    free(list);
    pb_part_close(part);
}

static const entry_t* look(const char* name) {
    if (count < 0) {
        read_list();
    }
    for (int i = 0; i < count; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            return &entries[i];
        }
    }
    return NULL;
}

bool pb_archive_has(const char* name) {
    return pb_file_exists(PB_FILES_ILLUSIONS, name) || look(name) != NULL;
}

uint8_t* pb_archive_load(const char* name, size_t* size) {
    uint8_t* const loose = pb_file_load(PB_FILES_ILLUSIONS, name, size);
    if (loose != NULL) {
        return loose;
    }
    const entry_t* const e = look(name);
    if (e == NULL || e->size == 0 || e->size > MOST_FILE || e->packed > MOST_FILE) {
        return NULL;
    }
    pb_part_t* const part   = pb_part_open(PB_FILES_ILLUSIONS, "ILLUSION.EXE");
    uint8_t* const   packed = pbp_alloc(e->packed);
    uint8_t*         out    = pbp_alloc(e->size);
    if (part == NULL || packed == NULL || out == NULL || !pb_part_read(part, START + 4 + e->place, packed, e->packed) ||
        !pb_archive_unpack(packed, e->packed, out, e->size)) {
        free(out);
        out = NULL;
    }
    free(packed);
    pb_part_close(part);
    *size = e->size;
    return out;
}

// LZW with codes below 1F3Fh. An arithmetic coder codes them, for which all
// codes of the dictionary are equally likely.

#define CODES 0x1F3F

typedef struct {
    uint32_t code, low, high;
    const uint8_t *in, *end;
    uint64_t held;
    int      have;
    size_t   past;  // bytes read behind the end
} coder_t;

static inline void shift(coder_t* c, int n) {
    while (c->have < n) {
        c->held = c->held << 8 | (c->in < c->end ? *c->in++ : (c->past++, 0));
        c->have += 8;
    }
    c->have -= n;
    const uint32_t ones = (uint32_t)((1ull << n) - 1);
    c->code             = (uint32_t)((uint64_t)c->code << n) | ((uint32_t)(c->held >> c->have) & ones);
    c->low              = (uint32_t)((uint64_t)c->low << n);
    c->high             = (uint32_t)((uint64_t)c->high << n) | ones;
}

static inline int zeros(uint32_t v) {
    return v == 0 ? 32 : __builtin_clz(v);
}

bool pb_archive_unpack(const uint8_t* packed, size_t packed_size, uint8_t* out, size_t size) {
    typedef struct {
        uint32_t at, length;  // of a text in what is unpacked already
    } word_t;
    word_t* const words = malloc(CODES * sizeof(word_t));
    if (words == NULL) {
        return false;
    }
    coder_t c = {.high = UINT32_MAX, .in = packed, .end = packed + packed_size};
    shift(&c, 32);
    c.low          = 0;
    uint32_t known = 256, at = 0, last = 0, last_length = 0;  // last_length 0: none
    bool     late = false, good = true;
    while (at < size) {
        if (last_length != 0) {
            // The text before with the first byte of the one that comes now
            words[known++] = (word_t){last, last_length + 1};
        }
        const uint64_t span   = (uint64_t)c.high - c.low + 1;
        const uint32_t symbol = (uint32_t)((((uint64_t)(c.code - c.low) + 1) * known - 1) / span);
        if (symbol >= known || c.past > 8) {
            good = false;
            break;
        }
        c.high = c.low + (uint32_t)((symbol + 1) * span / known - 1);
        c.low += (uint32_t)(symbol * span / known);
        for (;;) {
            const int same = zeros(c.low ^ c.high);
            if (same == 0) {
                // The first bits differ. After them 1 in low and 0 in high say nothing yet.
                const int a = zeros(~c.low << 1), b = zeros(c.high << 1), n = a < b ? a : b;
                if (n > 0) {
                    late = true;
                    shift(&c, n);
                    c.code ^= 0x80000000u;
                    c.low ^= 0x80000000u;
                    c.high ^= 0x80000000u;
                }
                break;
            }
            if (!late) {
                shift(&c, same);
                break;
            }
            shift(&c, 1);
            late = false;
        }
        uint32_t length = 1;
        if (symbol < 256) {
            out[at] = (uint8_t)symbol;
        } else {
            const uint8_t* from = out + words[symbol].at;
            length              = words[symbol].length;
            length              = length < size - at ? length : (uint32_t)(size - at);
            for (uint32_t i = 0; i < length; i++) {  // it may reach into itself
                out[at + i] = from[i];
            }
        }
        last        = at;
        last_length = length;
        at += length;
        if (known >= CODES) {
            known       = 256;
            last_length = 0;
        }
    }
    free(words);
    return good;
}
