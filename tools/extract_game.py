#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# Takes the files that the badge needs out of the CD image of the GOG release
# (game.gog, a raw image with 2352 bytes a sector) of Pinball Fantasies or of
# Pinball Dreams Deluxe. Those of Dreams go into the folders DREAMS1 and
# DREAMS2 of the output folder.
#   tools/extract_game.py <folder with game.gog, or an image> <output folder> [--all]
#
# --all keeps every file of those folders of the CD. The program checks each file
# that it knows and says when one is not the file of the GOG release.
import hashlib
import struct
import sys
from pathlib import Path

FANTASIES = {
    "TABLE1.PRG": "bf6057d58f22ac31526007ee8669fce210023ccc43f64c8659596b5cbf7daa85",
    "TABLE2.PRG": "47efd95bdaae6a410cdda3e032ffff447cb62428f06e3b6f94ec5034d1411e5c",
    "TABLE3.PRG": "413e6c70d6a22629f903eaec6c1af10366b68beaedd93a4b6df489044359e0fd",
    "TABLE4.PRG": "805953261e89b3e22360e7e9867c41f6a73dec4902700e723f919fc142670f60",
    "TABLE1.MOD": "a0877e4372abe64b70d9e361bf257ea5a84c948771f0eace3433d5f6399060b5",
    "TABLE2.MOD": "728629c54311386781271308e181ac0435f0582e90870accff0a42270d467529",
    "TABLE3.MOD": "fb7bfd1c96a462cb03999d2e6f843a20d3de69ba05fcbd384a9f1c131b9a563a",
    "TABLE4.MOD": "31ad7e671ae77c07c3d075e2f1fecd3d918fd921fa23acd9a1b0b6fc07fbbcea",
}
DREAMS1 = {
    "FLIPPERS.SPR": "cd181a5ac8f77b8e1a215a9b45d122063c8453c28b2e7b7ea94eafbc80085e3e",
    "LEVEL1.MOD": "ede1dbcd7130230d31f0d9ac348a5cd9698a882b5e51515e12472158c9f950ac",
    "LEVEL2.MOD": "1764f1fd2c07634b335f511fc7582e5369e4970a633740ab06309caba50fbc0a",
    "LEVEL3.MOD": "6096e60788c11faef7959c65546ec8e10149248cce711062d4e8e956a649e1ac",
    "LEVEL4.MOD": "cfbc351ee15ee371a0a02ac57ae14b303296315bffb158872d62594a808faadf",
    "PD.EXE": "84cc7432d5d45c381c4555abfc04827224a201d79a1b87c308c511810785f6e1",
    "TABLE2M.BBX": "54788a2058138736fd4d362a47fc5de57e6ff40b6fbc02c6d7cd16148cf441c6",
    "TABLE2M.IGN": "2bd3cc57870f9aab06c9be4e140aebf81fadcfb643117b45a6c431f6b321f255",
    "TABLE2M.NTM": "d1af671fe1089cc55ee8ecd52afe3d14d9734a0c830e7888721e2326face54d0",
    "TABLE2M.STW": "0fe9c172a3517e6ae1e42b2f40ed2e934befe349b6acb803b9b62c86c1eb31ef",
    "TBLDETHI.BBX": "661ea45f63538a0b1c65503a66bb30dccc5a6290a7c5fd59ff42314a3c1e9ff5",
    "TBLDETHI.NTM": "f6e76c385605a74f64c3ab7b556adabb9361f830fe8acfa3bef71aea5c764876",
    "TBLDETHI.STW": "75b2fbc19e3ecae466bc4d7656642a8598be1fd51ca92d51b917587c6d499913",
    "TBLDETLO.BBX": "15991bae0471607cb5d0fb91dc356b8995d97d25b4c5bd6608614594c86f5b5a",
    "TBLDETLO.IGN": "eac4fc8a5feca29a000ca8c86b0379289ffa100c80896b5b081e1d7f7c3c0160",
    "TBLDETLO.NTM": "b28cd3347ce8c3deb06de2b2be17ecc1337b55b74911a9b3d6c9ebc4d7e3e511",
    "TBLDETLO.STW": "ed4fddcbe6d1a1df5c9a5d020223debdaf662f93d5543a42faf541edc01baa2a",
}
DREAMS2 = {
    "FLIPPERS.SPR": "557c740219499ef698077546f1002ee39de852f4fc5996e95a67231b78ed5ef5",
    "LEVEL1.MOD": "bb70e2029eb00d1ac549ba44c8eafa31b34211ff32f52d07fb7ebb9acde21a6d",
    "LEVEL2.MOD": "3ee397c9f4e711fbdb70299e09ceee618fd75ec2bd7be46d62ff68b3c290a9a3",
    "LEVEL3.MOD": "0e37494e9f0a83e9a357839ded00dfb2ff02cd5fed217c0988dc5581f3cec655",
    "LEVEL4.MOD": "d40a386abe45e2505339d314d11e6e86662b5f051710ec9463becce5b0410d3b",
    "PD2.EXE": "7ed99d1efeffd9a429e161d581a492dd64314649c23068a8d8dfbec2490e3c1d",
    "TABLE2M.MNG": "23df65adccd4cb40db8552aaa9ae0b92654f94bed751f22beca72c8388cae7e6",
    "TABLE2M.SFR": "bc2009c6441a52286cb43b7192f10a1ae646a32fb0c4f0d5994671a04a2fa48b",
    "TABLE2M.STT": "5536a7fbfcfba96d33b56bba9c684f4a32f8b487ec8c3c728da5d2c86d9a78c3",
    "TABLE2M.UND": "4562ce51caa7d46631f60c6a438e08c2d4bfdd006c572226ba9e3ead1fb0513d",
    "TBLDETHI.MNG": "ce81b344c3959f2f185ccc1037c4e40e540facd24576cf1920908e7cc911a841",
    "TBLDETHI.SFR": "51c0f5e8505d401dd62f94f0380186ff14a6f1bdee960c34d7a1d15d563ea7cd",
    "TBLDETHI.STT": "e5beda0915a80e31503a1fed3162e5d442917ff3453a5cabe3b695ebdc861149",
    "TBLDETHI.UND": "7f076ed25dbc448c1699ab981d15e6e4ca231ed7ec7f23472569b12767dc222f",
    "TBLDETLO.MNG": "ead0b6fc6864206dbffa90758e6045fe32f12c954649f3e13b151b60df7d123d",
    "TBLDETLO.SFR": "359142fce2077d3f0fd829a1e1340857b74215fabb9cf81fce8c4014815eabf9",
    "TBLDETLO.STT": "86b26d3620a2ad2785b582d68efa4442d3e6b425edb277d98a342b75814c31c8",
    "TBLDETLO.UND": "d3eb4c5cf754d86dcf8a2d1a6f25c5886bd26b1e90a0254093617679b51ac30b",
}
# The file to look for, the folder to write, the files with their hashes
SETS = [("TABLE1.PRG", "", FANTASIES), ("PD.EXE", "DREAMS1", DREAMS1), ("PD2.EXE", "DREAMS2", DREAMS2)]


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
    bad, found = 0, False
    for program, folder, needed in SETS:
        files = find(image, image.root(), program)
        if files is None:
            continue
        found = True
        (out / folder).mkdir(parents=True, exist_ok=True)
        for name in sorted(files if "--all" in sys.argv else needed):
            if name not in files:
                print(f"{name}: missing")
                bad += 1
                continue
            data = image.read(*files[name][:2])
            same = needed.get(name) in (None, hashlib.sha256(data).hexdigest())
            bad += not same
            (out / folder / name).write_bytes(data)
            print(f"{name:12} {len(data):8}  {'ok' if same else 'NOT the file of the GOG release'}")
    if not found:
        raise SystemExit(f"{source}: no pinball game in this image")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
