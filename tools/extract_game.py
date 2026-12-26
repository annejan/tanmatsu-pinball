#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Takes the files of Pinball Fantasies that the badge needs out of the CD
# image of the GOG release (game.gog, a raw image with 2352 bytes a sector).
#   tools/extract_game.py <folder with game.gog, or an image> <output folder> [--all]
#
# --all keeps every file of the folder FANTASY. The program checks each file
# that it knows and says when one is not the file of the GOG release.
import hashlib
import struct
import sys
from pathlib import Path

NEEDED = {
    "TABLE1.PRG": "bf6057d58f22ac31526007ee8669fce210023ccc43f64c8659596b5cbf7daa85",
    "TABLE2.PRG": "47efd95bdaae6a410cdda3e032ffff447cb62428f06e3b6f94ec5034d1411e5c",
    "TABLE3.PRG": "413e6c70d6a22629f903eaec6c1af10366b68beaedd93a4b6df489044359e0fd",
    "TABLE4.PRG": "805953261e89b3e22360e7e9867c41f6a73dec4902700e723f919fc142670f60",
    "TABLE1.MOD": "a0877e4372abe64b70d9e361bf257ea5a84c948771f0eace3433d5f6399060b5",
    "TABLE2.MOD": "728629c54311386781271308e181ac0435f0582e90870accff0a42270d467529",
    "TABLE3.MOD": "fb7bfd1c96a462cb03999d2e6f843a20d3de69ba05fcbd384a9f1c131b9a563a",
    "TABLE4.MOD": "31ad7e671ae77c07c3d075e2f1fecd3d918fd921fa23acd9a1b0b6fc07fbbcea",
}


class Image:
    """The first data track: 2352 bytes a sector (Mode 1 or Mode 2), or 2048."""

    def __init__(self, path):
        self.data = path.read_bytes()
        for self.size, self.skip in ((2352, 24), (2352, 16), (2048, 0)):
            if self.sector(16)[1:6] == b"CD001":
                return
        raise SystemExit(f"{path}: not a CD image with files")

    def sector(self, n):
        at = n * self.size + self.skip
        return self.data[at : at + 2048]

    def read(self, first, length):
        count = (length + 2047) // 2048
        return b"".join(self.sector(first + i) for i in range(count))[:length]

    def folder(self, first, length):
        """name: (first sector, length, is a folder)"""
        raw, out, at = self.read(first, length), {}, 0
        while at < len(raw):
            size = raw[at]
            if size == 0:  # the rest of this sector is empty
                at = (at // 2048 + 1) * 2048
                continue
            where, = struct.unpack_from("<I", raw, at + 2)
            count, = struct.unpack_from("<I", raw, at + 10)
            name = raw[at + 33 : at + 33 + raw[at + 32]]
            if name not in (b"\0", b"\1"):
                out[name.decode("latin1").split(";")[0].upper()] = (where, count, bool(raw[at + 25] & 2))
            at += size
        return out

    def root(self):
        record = self.sector(16)[156:190]
        return self.folder(struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0])


def find(image, folder, name):
    for key, (first, length, is_folder) in folder.items():
        if is_folder:
            inside = image.folder(first, length)
            found = inside if name in inside else find(image, inside, name)
            if found:
                return found
    return None


def main():
    args = [a for a in sys.argv[1:] if a != "--all"]
    if len(args) != 2:
        raise SystemExit("usage: extract_game.py <folder with game.gog, or an image> <output folder> [--all]")
    source, out = Path(args[0]), Path(args[1])
    if source.is_dir():
        source = source / "game.gog"
    if not source.is_file():
        raise SystemExit(f"{source}: no such file")
    image = Image(source)
    files = find(image, image.root(), "TABLE1.PRG")
    if files is None:
        raise SystemExit(f"{source}: TABLE1.PRG is not in this image")
    out.mkdir(parents=True, exist_ok=True)
    bad = 0
    for name in sorted(files if "--all" in sys.argv else NEEDED):
        if name not in files:
            print(f"{name}: missing")
            bad += 1
            continue
        data = image.read(*files[name][:2])
        same = NEEDED.get(name) in (None, hashlib.sha256(data).hexdigest())
        bad += not same
        (out / name).write_bytes(data)
        print(f"{name:12} {len(data):8}  {'ok' if same else 'NOT the file of the GOG release'}")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
