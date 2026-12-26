#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# A script for pbhost: somebody who hits the flippers at random, pulls the
# plunger every few seconds, nudges now and then, and starts a new game.
#   host/randomplay.py <seconds> <seed> [frames between pictures] > script.txt
import random
import sys

seconds, seed = int(sys.argv[1]), int(sys.argv[2])
every = int(sys.argv[3]) if len(sys.argv) > 3 else 0
r = random.Random(seed)
lines = []
end = seconds * 60
for at in range(200, end, 1500):
    lines.append((at, "key 3B"))
for at in range(400, end, 300):
    lines += [(at, "down E050"), (at + r.randint(20, 90), "up E050")]
at = 420
while at < end:
    key = r.choice(("2A", "36", "2A", "36", "1D", "39") if r.random() < 0.05 else ("2A", "36"))
    lines += [(at, "down " + key), (at + r.randint(3, 15), "up " + key)]
    at += r.randint(6, 45)
if every:
    lines += [(at, "shot") for at in range(every, end, every)]
for at, what in sorted(lines, key=lambda l: l[0]):
    print(at, what)
