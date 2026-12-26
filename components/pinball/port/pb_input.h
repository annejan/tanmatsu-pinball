// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "pb_platform.h"

void     pb_input_start(void);
void     pb_input_stop(void);
bool     pb_input_poll(pbp_event_t* ev);
uint32_t pb_input_pad(void);
