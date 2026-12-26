#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Input for a run on the badge with nobody at the keys, some 100 seconds
# (components/pinball/port/pb_script.h says what the lines mean): four tables
# for 20 seconds each with random flippers, the first and third in the
# scrolling view, the others with the whole table, then the end. Two tables
# are of Dreams; "fantasies" as an argument takes all four of Fantasies.
# Copy it to /sd/pinball/script.txt.
#   tools/badge_script.py [fantasies] > script.txt
import random
import sys

RIGHT, TAB = "E04D", "0F"
# Keys before the table's number, and that number. Safari costs most.
TABLES = [("", 1), (TAB, 4), (RIGHT + " " + TAB + " " + TAB, 1), (RIGHT + " " + TAB, 2)]
if sys.argv[1:] == ["fantasies"]:
    TABLES = [("", 1), ("", 2), (TAB, 3), ("", 4)]

r = random.Random(1)
lines = [(500, "shot")]
at = 1000
for before, table in TABLES:
    keys = before.split()
    lines += [(at + i * 100, f"key {k}") for i, k in enumerate(k for k in keys if k != TAB)]
    lines.append((at + 500, f"key {table + 1:02X}"))
    lines += [(at + 2000 + i * 300, f"key {k}") for i, k in enumerate(k for k in keys if k == TAB)]
    lines += [(at + 4000, "key 3B")]
    for pull in (6000, 9000, 12000, 15000):  # Dreams is ready for the first later than Fantasies
        lines += [(at + pull, "down E050"), (at + pull + 1000, "up E050")]
    t = at + 7500
    while t < at + 19000:
        key = r.choice(("2A", "36"))
        held = r.randint(60, 200)
        lines += [(t, f"down {key}"), (t + held, f"up {key}")]
        t += held + r.randint(100, 500)
    lines += [(at + 3000, "shot"), (at + 17500, "shot")]
    lines += [(at + 21000, "down 01"), (at + 22500, "up 01")]
    at += 24000
lines.append((at + 1000, "end"))
for when, what in sorted(lines, key=lambda l: l[0]):
    print(when, what)
