// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <stdbool.h>

// The menu and the tables, until the player leaves. NULL, or what went wrong.
const char* pb_app_run(void);

// Is there a table to play in the data folder?
bool pb_app_has_data(void);
