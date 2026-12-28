// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "pb_files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "pb_platform.h"

// The image: sectors of 2352 bytes with 2048 bytes of a file system (ISO
// 9660) in each, 24 (Mode 2) or 16 (Mode 1) bytes from the start.
#define SECTOR 2352
#define DATA   2048

typedef struct {
    const char* folder;  // in the data folder, with a slash
    const char* image;
    const char* program;  // the folder of the image that has this file
    uint32_t    sector, size;  // of that folder; sector 0: not looked, 1: not there
    int         skip;
} set_t;

static set_t sets[PB_FILE_SETS] = {
    {"", "game.gog", "TABLE1.PRG", 0, 0, 24},
    {"DREAMS1/", "dreams.gog", "PD.EXE", 0, 0, 24},
    {"DREAMS2/", "dreams.gog", "PD2.EXE", 0, 0, 24},
    {"EPIC/", NULL, NULL, 0, 0, 0},  // not on a CD image
    {"ILLUSION/", "illusions.gog", "ILLUSION.EXE", 0, 0, 24},
};

static uint32_t le32(const uint8_t* p) {
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static FILE* image(const set_t* set) {
    if (set->image == NULL) {
        return NULL;
    }
    char path[128];
    snprintf(path, sizeof(path), "%s/%s", pbp_data_dir(), set->image);
    return fopen(path, "rb");
}

static bool sector(FILE* f, const set_t* set, uint32_t n, uint8_t* out) {
    return fseek(f, (long)n * SECTOR + set->skip, SEEK_SET) == 0 && fread(out, 1, DATA, f) == DATA;
}

static bool same(const uint8_t* name, size_t length, const char* want) {
    size_t i = 0;
    for (; i < length && name[i] != ';'; i++) {
        const char c = name[i] >= 'a' && name[i] <= 'z' ? (char)(name[i] - 32) : (char)name[i];
        if (want[i] == '\0' || c != want[i]) {
            return false;
        }
    }
    return want[i] == '\0';
}

// Looks for a name in a folder of the image, and in the folders in it.
static bool find(FILE* f, const set_t* set, uint32_t first, uint32_t size, const char* want, int deep, uint32_t* at,
                 uint32_t* length, uint32_t* in, uint32_t* in_size) {
    uint8_t* const s     = malloc(DATA);
    bool           found = false;
    for (uint32_t n = 0; s != NULL && !found && n < (size + DATA - 1) / DATA && n < 64; n++) {
        for (int pass = 0; pass < 2 && !found; pass++) {  // files first, then folders
            if (!sector(f, set, first + n, s)) {
                break;
            }
            for (size_t p = 0; p + 34 < DATA && s[p] >= 34 && p + s[p] <= DATA && !found; p += s[p]) {
                const bool     is_folder = s[p + 25] & 2;
                const uint32_t where = le32(s + p + 2), bytes = le32(s + p + 10);
                if (pass == 0 && !is_folder && 33u + s[p + 32] <= s[p] && same(s + p + 33, s[p + 32], want)) {
                    *at      = where;
                    *length  = bytes;
                    *in      = first;
                    *in_size = size;
                    found    = true;
                } else if (pass == 1 && is_folder && deep > 0 && s[p + 33] > 1) {
                    found = find(f, set, where, bytes, want, deep - 1, at, length, in, in_size);
                }
            }
        }
    }
    free(s);
    return found;
}

static bool in_image(FILE* f, set_t* set, const char* name, uint32_t* at, uint32_t* length) {
    uint32_t in = 0, in_size = 0;
    if (set->sector == 0) {
        set->sector = 1;
        uint8_t* s  = malloc(DATA);
        if (s != NULL) {
            for (set->skip = 24; set->skip >= 16; set->skip -= 8) {
                if (sector(f, set, 16, s) && memcmp(s + 1, "CD001", 5) == 0) {
                    if (find(f, set, le32(s + 156 + 2), le32(s + 156 + 10), set->program, 3, at, length, &in,
                             &in_size)) {
                        set->sector = in;
                        set->size   = in_size;
                    }
                    break;
                }
            }
            free(s);
        }
    }
    return set->sector > 1 && find(f, set, set->sector, set->size, name, 0, at, length, &in, &in_size);
}

static FILE* loose(const set_t* set, const char* name) {
    char path[128];
    snprintf(path, sizeof(path), "%s/%s%s", pbp_data_dir(), set->folder, name);
    return fopen(path, "rb");
}

bool pb_file_exists(pb_files_t files, const char* name) {
    set_t* const set = &sets[files];
    FILE*        f   = loose(set, name);
    if (f != NULL) {
        fclose(f);
        return true;
    }
    uint32_t at, length;
    f               = image(set);
    const bool here = f != NULL && in_image(f, set, name, &at, &length);
    if (f != NULL) {
        fclose(f);
    }
    return here;
}

#define MOST (4u << 20)  // larger than any file of the game

uint8_t* pb_file_load(pb_files_t files, const char* name, size_t* size) {
    set_t* const set  = &sets[files];
    uint8_t*     data = NULL;
    FILE*        f    = loose(set, name);
    if (f != NULL) {
        fseek(f, 0, SEEK_END);
        const long length = ftell(f);
        rewind(f);
        if (length > 0 && length < (long)MOST && (data = pbp_alloc((size_t)length)) != NULL) {
            *size = fread(data, 1, (size_t)length, f);
            if (*size != (size_t)length) {
                free(data);
                data = NULL;
            }
        }
        fclose(f);
        return data;
    }
    f = image(set);
    if (f == NULL) {
        return NULL;
    }
    uint32_t at, length;
    if (in_image(f, set, name, &at, &length) && length > 0 && length < MOST && (data = pbp_alloc(length)) != NULL) {
        // 16 sectors at a time: one read of the card each, not one a sector
        enum { AT_ONCE = 16 };
        uint8_t* raw  = malloc(AT_ONCE * SECTOR);
        uint32_t done = 0;
        bool     good = raw != NULL && fseek(f, (long)at * SECTOR, SEEK_SET) == 0;
        while (good && done < length) {
            const uint32_t left  = (length - done + DATA - 1) / DATA;
            const uint32_t count = left < AT_ONCE ? left : AT_ONCE;
            good                 = fread(raw, SECTOR, count, f) == count;
            for (uint32_t i = 0; good && i < count; i++) {
                const uint32_t n = length - done < DATA ? length - done : DATA;
                memcpy(data + done, raw + i * SECTOR + (uint32_t)set->skip, n);
                done += n;
            }
        }
        free(raw);
        *size = length;
        if (!good) {
            free(data);
            data = NULL;
        }
    }
    fclose(f);
    return data;
}

struct pb_part {
    FILE*    f;
    uint32_t sector, size;  // sector 0: a loose file
    int      skip;
    uint32_t have;  // the number of the sector that is in `data`, plus 1
    uint8_t  data[DATA];
};

pb_part_t* pb_part_open(pb_files_t files, const char* name) {
    set_t* const     set  = &sets[files];
    pb_part_t* const part = calloc(1, sizeof(*part));
    if (part == NULL) {
        return NULL;
    }
    part->f = loose(set, name);
    if (part->f != NULL) {
        fseek(part->f, 0, SEEK_END);
        part->size = (uint32_t)ftell(part->f);
        return part;
    }
    part->f = image(set);
    if (part->f != NULL && in_image(part->f, set, name, &part->sector, &part->size)) {
        part->skip = set->skip;
        return part;
    }
    pb_part_close(part);
    return NULL;
}

bool pb_part_read(pb_part_t* part, uint32_t at, void* to, size_t size) {
    if (at > part->size || size > part->size - at) {
        return false;
    }
    if (part->sector == 0) {
        return fseek(part->f, (long)at, SEEK_SET) == 0 && fread(to, 1, size, part->f) == size;
    }
    for (uint8_t* out = to; size > 0;) {
        const uint32_t n = at / DATA, from = at % DATA;
        const size_t   count = size < DATA - from ? size : DATA - from;
        if (part->have != n + 1) {
            part->have = 0;
            if (fseek(part->f, (long)(part->sector + n) * SECTOR + part->skip, SEEK_SET) != 0 ||
                fread(part->data, 1, DATA, part->f) != DATA) {
                return false;
            }
            part->have = n + 1;
        }
        memcpy(out, part->data + from, count);
        out += count;
        at += (uint32_t)count;
        size -= count;
    }
    return true;
}

void pb_part_close(pb_part_t* part) {
    if (part != NULL && part->f != NULL) {
        fclose(part->f);
    }
    free(part);
}

bool pb_file_save(const char* path, const void* data, size_t size) {
    char next[128];
    if (snprintf(next, sizeof(next), "%s.new", path) >= (int)sizeof(next)) {
        return false;
    }
    FILE* f = fopen(next, "wb");
    if (f == NULL) {
        return false;
    }
    bool good = fwrite(data, 1, size, f) == size;
    good      = fflush(f) == 0 && good;
    good      = fsync(fileno(f)) == 0 && good;
    good      = fclose(f) == 0 && good;
    if (!good) {
        unlink(next);
        return false;
    }
    unlink(path);  // FAT does not rename over a file that is there
    return rename(next, path) == 0;
}
