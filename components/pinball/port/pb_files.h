// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The game's files: as files in the data folder, or inside game.gog, the CD
// image that the GOG release has, in the same folder.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool     pb_file_exists(const char* name);
uint8_t* pb_file_load(const char* name, size_t* size);  // free() it; NULL: not there

// Writes a file so that a loss of power leaves the old one or the new one.
bool pb_file_save(const char* path, const void* data, size_t size);
