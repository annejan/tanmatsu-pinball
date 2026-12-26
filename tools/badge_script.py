#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Input for a run on the badge with nobody at the keys, some 100 seconds
# (components/pinball/port/pb_script.h says what the lines mean): each table
# for 20 seconds with random flippers, the first two in the scrolling view, the
# others with the whole table, then the end. Copy it to /sd/pinball/script.txt.
#   tools/badge_script.py > script.txt
import random

r = random.Random(1)
lines = [(500, "shot")]
at = 1000
for table in range(4):
    lines.append((at, f"key {table + 2:02X}"))
    if table == 2:
        lines.append((at + 2000, "key 0F"))
    lines += [(at + 4000, "key 3B"), (at + 6000, "down E050"), (at + 7000, "up E050")]
    t = at + 7500
    while t < at + 19000:
        key = r.choice(("2A", "36"))
        held = r.randint(60, 200)
        lines += [(t, f"down {key}"), (t + held, f"up {key}")]
        t += held + r.randint(100, 500)
    lines += [(at + 3000, "shot"), (at + 14000, "shot")]
    lines += [(at + 21000, "down 01"), (at + 22500, "up 01")]
    at += 24000
lines.append((at + 1000, "end"))
for when, what in sorted(lines, key=lambda l: l[0]):
    print(when, what)
