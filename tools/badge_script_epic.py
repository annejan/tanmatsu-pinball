#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# As badge_script.py, for Epic Pinball: four tables for 15 seconds each with
# random flippers, the first three with the whole table, then the end. Some 80
# seconds. The three letters after a game are for a new high score; the menu does
# not know them. It starts from the menu of Pinball Fantasies.
#   tools/badge_script_epic.py > script.txt
import random

LEFT, TAB = "E04B", "0F"
TABLES = [([TAB], 2), ([], 7), ([], 12), ([TAB, TAB], 1)]

r = random.Random(1)
lines = [(500, f"key {LEFT}"), (700, "shot"), (900, "key E050"), (1000, "key E048")]
at = 1500
for tabs, table in TABLES:
    if table < 10:
        lines.append((at, f"key {table + 1:02X}"))
    else:  # no digit: down from the seventh, which the game before left the cursor on
        lines += [(at - 1200 + i * 200, "key E050") for i in range(table - 7)] + [(at, "key 1C")]
    lines += [(at + 2500 + i * 300, f"key {k}") for i, k in enumerate(tabs)]
    for pull in (4000, 7000, 10000, 13000):
        lines += [(at + pull, "down E050"), (at + pull + 1200, "up E050")]
    t = at + 5500
    while t < at + 15000:
        key = r.choice(("2A", "36"))
        held = r.randint(60, 200)
        lines += [(t, f"down {key}"), (t + held, f"up {key}")]
        t += held + r.randint(100, 500)
    lines.append((at + 9000, "shot"))
    lines += [(at + 15500, "down 01"), (at + 17000, "up 01")]
    lines += [(at + 17500 + i * 200, "key 1E") for i in range(3)]
    at += 20000
lines.append((at + 1000, "end"))
for when, what in sorted(lines, key=lambda l: l[0]):
    print(when, what)
