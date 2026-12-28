// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The files of Pinball Illusions. All of them are packed in ILLUSION.EXE,
// behind the DOS extender pMAX. tools/extract_game.py can unpack them on a PC:
// a file that is there by itself comes first.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Names are in capitals with slashes: DATA/S001/MUSIC.MOD
bool     pb_archive_has(const char* name);
uint8_t* pb_archive_load(const char* name, size_t* size);  // free() it; NULL: not there or damaged

// Unpacks `size` bytes. False: the packed data are too short or damaged.
bool pb_archive_unpack(const uint8_t* packed, size_t packed_size, uint8_t* out, size_t size);
