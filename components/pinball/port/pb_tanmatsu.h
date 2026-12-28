// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#define PB_SD_MOUNT "/sd"
#define PB_FOLDER   "/pinball"  // as the player sees it on the card
#define PB_GAME_DIR PB_SD_MOUNT PB_FOLDER
#if PB_TEST
#define PB_SAVE_DIR PB_GAME_DIR "/save-test"
#else
#define PB_SAVE_DIR PB_GAME_DIR "/save"
#endif
#define PB_RECORD   PB_GAME_DIR "/record.txt"

// Shows a text, waits for a key and starts the launcher
typedef void (*pb_fatal_fn)(const char* message);

void pb_tanmatsu_start(pb_fatal_fn fatal);
void pb_tanmatsu_leave(void);  // the power button
