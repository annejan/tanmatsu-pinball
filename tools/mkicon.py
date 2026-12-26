#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Draws the app's icons (metadata/icon16.png, icon32.png, icon64.png): two
# flippers, a ball above them and a bumper. Own art, nothing from the game.
# Run from the repository root.
from PIL import Image, ImageDraw

S = 16  # drawn at 64 units, S times as large, then made small

img = Image.new("RGBA", (64 * S, 64 * S), (0, 0, 0, 0))
d = ImageDraw.Draw(img)
d.rounded_rectangle((0, 0, 64 * S - 1, 64 * S - 1), 10 * S, fill=(20, 60, 96, 255))


def disc(x, y, r, colour):
    d.ellipse(((x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S), fill=colour)


def flipper(x, y, tip_x, tip_y, colour, shrink):
    """A bar from a thick round end to a thin one."""
    steps = 60
    for i in range(steps + 1):
        t = i / steps
        disc(x + (tip_x - x) * t, y + (tip_y - y) * t, 5.6 - 2.6 * t - shrink, colour)


# the walls that lead to the flippers
for a, b in ((0, 1), (64, -1)):
    d.polygon([(a * S, 34 * S), ((a + b * 9) * S, 40 * S), ((a + b * 9) * S, 64 * S), (a * S, 64 * S)],
              fill=(236, 150, 40, 255))
# the bumper
disc(19, 18, 11, (250, 244, 230, 255))
disc(19, 18, 8.5, (206, 40, 46, 255))
disc(19, 18, 4, (255, 206, 70, 255))
for x, tip in ((12, 27.5), (52, 36.5)):
    flipper(x, 44, tip, 54, (206, 40, 46, 255), 0)
    flipper(x, 44, tip, 54, (250, 244, 230, 255), 1.7)
# the ball
disc(42, 30, 8, (120, 130, 146, 255))
disc(41.3, 29.2, 7, (190, 198, 210, 255))
disc(39.4, 27, 2.6, (255, 255, 255, 255))

mask = Image.new("L", img.size, 0)
ImageDraw.Draw(mask).rounded_rectangle((0, 0, 64 * S - 1, 64 * S - 1), 10 * S, fill=255)
img.putalpha(mask)
for size in (16, 32, 64):
    img.resize((size, size), Image.LANCZOS).save(f"metadata/icon{size}.png")
