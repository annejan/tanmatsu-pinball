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

static uint32_t folder_sector, folder_size;  // where the tables are; 0: not looked, 1: no image
static int      skip = 24;

static uint32_t le32(const uint8_t* p) {
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static FILE* image(void) {
    char path[128];
    snprintf(path, sizeof(path), "%s/game.gog", pbp_data_dir());
    return fopen(path, "rb");
}

static bool sector(FILE* f, uint32_t n, uint8_t* out) {
    return fseek(f, (long)n * SECTOR + skip, SEEK_SET) == 0 && fread(out, 1, DATA, f) == DATA;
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
static bool find(FILE* f, uint32_t first, uint32_t size, const char* want, int deep, uint32_t* at, uint32_t* length,
                 uint32_t* in, uint32_t* in_size) {
    uint8_t* const s     = malloc(DATA);
    bool           found = false;
    for (uint32_t n = 0; s != NULL && !found && n < (size + DATA - 1) / DATA && n < 64; n++) {
        for (int pass = 0; pass < 2 && !found; pass++) {  // files first, then folders
            if (!sector(f, first + n, s)) {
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
                    found = find(f, where, bytes, want, deep - 1, at, length, in, in_size);
                }
            }
        }
    }
    free(s);
    return found;
}

static bool in_image(FILE* f, const char* name, uint32_t* at, uint32_t* length) {
    uint32_t in = 0, in_size = 0;
    if (folder_sector == 0) {
        folder_sector = 1;
        uint8_t* s    = malloc(DATA);
        if (s != NULL) {
            for (skip = 24; skip >= 16 && folder_sector == 1; skip -= 8) {
                if (sector(f, 16, s) && memcmp(s + 1, "CD001", 5) == 0) {
                    if (find(f, le32(s + 156 + 2), le32(s + 156 + 10), "TABLE1.PRG", 3, at, length, &in, &in_size)) {
                        folder_sector = in;
                        folder_size   = in_size;
                    }
                    break;
                }
            }
            free(s);
        }
    }
    return folder_sector > 1 && find(f, folder_sector, folder_size, name, 0, at, length, &in, &in_size);
}

static FILE* loose(const char* name) {
    char path[128];
    snprintf(path, sizeof(path), "%s/%s", pbp_data_dir(), name);
    return fopen(path, "rb");
}

bool pb_file_exists(const char* name) {
    FILE* f = loose(name);
    if (f != NULL) {
        fclose(f);
        return true;
    }
    uint32_t at, length;
    f               = image();
    const bool here = f != NULL && in_image(f, name, &at, &length);
    if (f != NULL) {
        fclose(f);
    }
    return here;
}

#define MOST (4u << 20)  // larger than any file of the game

uint8_t* pb_file_load(const char* name, size_t* size) {
    uint8_t* data = NULL;
    FILE*    f    = loose(name);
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
    f = image();
    if (f == NULL) {
        return NULL;
    }
    uint32_t at, length;
    if (in_image(f, name, &at, &length) && length > 0 && length < MOST && (data = pbp_alloc(length)) != NULL) {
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
                memcpy(data + done, raw + i * SECTOR + (uint32_t)skip, n);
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
