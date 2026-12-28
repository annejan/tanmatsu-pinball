// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "pb_bump.h"

#include <math.h>

#define FOLLOW 0.05f                    // a fifth of a second to follow a new position
#define SETTLE (PB_BUMP_RATE * 3 / 10)  // after a start
#define PAUSE  (PB_BUMP_RATE * 4 / 10)  // after a bump: the badge swings back

void pb_bump_reset(pb_bump_t* b) {
    *b = (pb_bump_t){.settle = -1};
}

bool pb_bump_sample(pb_bump_t* b, float x, float y, float threshold) {
    if (b->settle < 0) {
        b->rest_x = x;
        b->rest_y = y;
        b->settle = SETTLE;
    }
    const float dx = x - b->rest_x, dy = y - b->rest_y;
    b->rest_x += dx * FOLLOW;
    b->rest_y += dy * FOLLOW;
    b->size = sqrtf(dx * dx + dy * dy);
    if (b->settle > 0) {
        b->settle--;
        return false;
    }
    if (b->size < threshold) {
        return false;
    }
    b->settle = PAUSE;
    return true;
}
