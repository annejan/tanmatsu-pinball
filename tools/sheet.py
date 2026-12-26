#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Puts the pictures of a run of build-host/pbhost on one sheet.
#   tools/sheet.py <output.png> <picture.ppm> ...
import sys
from pathlib import Path

from PIL import Image, ImageDraw

pictures = [(Path(p).stem, Image.open(p)) for p in sys.argv[2:]]
w = max(i.width for _, i in pictures) + 4
h = max(i.height for _, i in pictures) + 14
across = max(1, min(len(pictures), 1600 // w))
sheet = Image.new("RGB", (w * across, h * ((len(pictures) + across - 1) // across)), (60, 60, 60))
for n, (name, image) in enumerate(pictures):
    at = (n % across * w, n // across * h)
    sheet.paste(image, (at[0], at[1] + 12))
    ImageDraw.Draw(sheet).text(at, name, fill=(255, 255, 0))
sheet.save(sys.argv[1])
