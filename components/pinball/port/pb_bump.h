// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// A bump of the badge, from the samples of its accelerometer.
//
// Only the two axes along the panel count: a player who bumps a table pushes
// it along its surface, and a finger on a key pushes through it.

#pragma once

#include <stdbool.h>

#define PB_BUMP_RATE 100  // samples a second

typedef struct {
    float rest_x, rest_y;  // gravity along the panel: follows the way the badge is held
    int   settle;          // samples until a bump can count
    float size;            // of the last sample without gravity, m/s2
} pb_bump_t;

void pb_bump_reset(pb_bump_t* b);

// The next sample, in m/s2. True: a bump of at least `threshold` begins here.
bool pb_bump_sample(pb_bump_t* b, float x, float y, float threshold);
