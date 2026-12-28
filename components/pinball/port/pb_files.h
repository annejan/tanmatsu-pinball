// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The games' files. Each set of files that belongs together has its own
// folder, for the names of the two parts of Pinball Dreams are the same. They
// are loose files, or are inside the CD image of the GOG release: game.gog,
// that of Dreams under the name dreams.gog, that of Illusions as illusions.gog.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    PB_FILES_FANTASIES,  // in the data folder itself
    PB_FILES_DREAMS1,    // in DREAMS1
    PB_FILES_DREAMS2,    // in DREAMS2
    PB_FILES_EPIC,       // in EPIC, loose files only
    PB_FILES_ILLUSIONS,  // in ILLUSION
    PB_FILE_SETS,
} pb_files_t;

bool     pb_file_exists(pb_files_t set, const char* name);
uint8_t* pb_file_load(pb_files_t set, const char* name, size_t* size);  // free() it; NULL: not there

// Parts of a file, for one that is an archive. NULL: not there
typedef struct pb_part pb_part_t;
pb_part_t* pb_part_open(pb_files_t set, const char* name);
bool       pb_part_read(pb_part_t* part, uint32_t at, void* to, size_t size);
void       pb_part_close(pb_part_t* part);

// Writes a file so that a loss of power leaves the old one or the new one.
bool pb_file_save(const char* path, const void* data, size_t size);
