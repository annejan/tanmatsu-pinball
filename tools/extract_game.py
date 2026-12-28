#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-FileCopyrightText: 2026 voobrazimoe
# SPDX-License-Identifier: MIT
#
# Takes the files that the badge needs out of the CD image of the GOG release
# (game.gog, a raw image with 2352 bytes a sector) of Pinball Fantasies or of
# Pinball Dreams Deluxe. Those of Dreams go into the folders DREAMS1 and
# DREAMS2 of the output folder. Epic Pinball has no CD image: its files come
# out of GOG's installer for Linux (a .sh file; it is read, not run) or out of a
# folder with the installed game, and go into the folder EPIC. Pinball Illusions
# keeps its files packed in ILLUSION.EXE; they go into the folder ILLUSION, with
# the folders that they have in it.
#   tools/extract_game.py <folder with the game, an image, or a .sh> <output folder> [--all]
#
# --all keeps every file of those folders of the CD. The program checks each file
# that it knows and says when one is not the file of the GOG release.
import hashlib
import struct
import sys
import zipfile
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
EPIC = {
    "EP1.EXE": "74386323e39a039e2864db852a178a7f0829a33490ced83420179f331837365f",
    "SONG1.PSM": "e320c93cb015fbc7bbdd4928fdfb32bc1ebd6ff4fef14e9c0ba2613f5ccc2286",
    "SFX1.PIN": "a198385798919521319497c282e242be63a7c82b29212e47e702d4150a75feaf",
    "EP2.EXE": "e1dda05a10b5486fb5fcb3de7ea239910f8463339d152674dc6ec0c88e8fb5df",
    "SONG2.PSM": "a6de15a5fd288def6d0dfb09f71733098d3ab9122327cc28a308112c2923925b",
    "SFX2.PIN": "d2d110e52f847b496cb00b9d90258487e626e2ba21d08de2f82dad9d30164583",
    "EP3.EXE": "e361922d1b0dcab6e974bc189cf12ef35600f27213ed605c7205e9047c9a64c2",
    "SONG3.PSM": "8534267781f3892431ab0f071e5877aea4040c92fccace83496f63554e881d2b",
    "SFX3.PIN": "6ff6730be46a91218d5903685e3feef87c6addb21ff1388ed34e9d1d21fe0bb1",
    "EP4.EXE": "cc7a8a888192ce4e2251266aefbce9c769b9a79493f86c6346506569c19443e3",
    "SONG4.PSM": "895f534aa42c6a79eac0b9eb92a60e3f310a6c2c2e60cb0510f4b8d5330a8f62",
    "SFX4.PIN": "50c3ab93cd4e3af47e1d012538db04fac9e103f3be0f7b521aeec2db6b775b65",
    "EP5.EXE": "9ca3bc107f71b6680244d83efbbd48cd49f4905d028a598be26183a96224aff5",
    "SONG5.PSM": "ffd19d3e1172a267ad96710322fe229007f045260222082a444ba6582c690505",
    "SFX5.PIN": "fa0900eb986fb39c39f0f22cb0caded08bfc9bbabb89219d6e2117822b98511e",
    "EP6.EXE": "8f4293af29d1bb4d4745a228d186c937a2a7f3af199434fccd1bc9080a2307b5",
    "SONG6.PSM": "7d24144febb433eb2974cf9c48183faf344451462107f6f4de14af224b4f0db1",
    "SFX6.PIN": "8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f",
    "EP7.EXE": "d369f9a34d31580b1db7083cd0d268ac47f8ef0d502a3d7675c78b962d14496a",
    "SONG7.PSM": "d667540aab3240c7859dd0f8fff7ff0feb90c0cd3f0765e41e9638d949662431",
    "SFX7.PIN": "cbfc528a248ea6d8d9b6e37cb7fca1277b95339ac329e46d094b555fd93084d9",
    "EP8.EXE": "6bf4afd450756c22d9577c496b2cb03593b2d59431e3acc473838fe104aaccf2",
    "SONG8.PSM": "143d6a11ee5a7da62d8ecb3066190d07c3f082f750042ba5cc2713f43d274618",
    "SFX8.PIN": "56f3b380cba4943cca133db8055a257570084af6c2fbd30de5d3d0680528cd46",
    "EP9.EXE": "c429a0415f4e10d90fdfb2ec33feea9513cfe26050e9ddfb87c873a2fc4c208b",
    "SONG9.PSM": "94156973feb31b81284466472159ee6be66b01319917df2c129a484f14200c40",
    "SFX9.PIN": "bc3e227f4b2bc6aeb0baf7ec4c007065a45bfc7324a3f66f69100f11ee490e20",
    "EP10.EXE": "f59471b61375d720049fbd220d09809085653becb2f04cf322ddbb1f692c9a9c",
    "SONG10.PSM": "fe534cc519ebca0d3f69f60401c2d3e16c9384eca9434193349c90020cd7df60",
    "SFX10.PIN": "acbc5a5492866d16d81eeed0aff7670de67c9b23a8fb23f4a7935fe2f782eaa0",
    "EP11.EXE": "2cf73ea34b276fea0ac867fe5ebc02e3d542f64e02efde368dd59f45ed0e374d",
    "SONG11.PSM": "b80aaa41ff6c9f0387e3019040ef650f091422305aecc2cada5a8abdea7cd09a",
    "SFX11.PIN": "04216882538f597da7a74df949f276e3f3e9ca86859c2f5bf6b5d2c93d067086",
    "EP12.EXE": "f57ef937218233e4953eaaf158bacbbea9c3441891eb3b414b019f794deec20b",
    "SONG12.PSM": "fb3b520a1e85e9479ef3edeb11f994840d1fddb08f29f3c8b8490cd343937c0b",
    "SFX12.PIN": "e3a36bdb6827065bb9d447ab2bd36419354f46323619f50dcc0c47f02a9dc573",
    "EP13.EXE": "523b476df68efde7c538c0a1454020d4ed841c129c575917ab9769e89f532dbd",
    "SONG13.PSM": "93bfcfb3106844a57015c52605186cbaa2904b1915b9279e7d24cccec95eec70",
    "SFX13.PIN": "8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f",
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


def epic_files(source):
    """name: a function that reads it, for each file of Epic Pinball there"""
    if source.is_dir():
        return {p.name.upper(): p.read_bytes for p in source.iterdir() if p.name.upper() in EPIC}
    if zipfile.is_zipfile(source):
        z = zipfile.ZipFile(source)
        return {n.split("/")[-1].upper(): (lambda n=n: z.read(n)) for n in z.namelist() if n.split("/")[-1].upper() in EPIC}
    return {}


class Illusions:
    """The archive in ILLUSION.EXE, behind the DOS extender pMAX: the number of
    files, the length of the list, then for each file its name (each byte turned
    left by 3 bits, 0 at the end), place, size and packed size. After
    tools/pmax.py of https://github.com/voobrazimoe/pinball-illusions-native
    (66ea378, MIT licence)."""

    START = 0x5C50

    def __init__(self, path):
        self.data = path.read_bytes()
        count, _ = struct.unpack_from("<HH", self.data, self.START)
        at, self.files = self.START + 4, {}
        for _ in range(count):
            end = self.data.index(0, at)
            name = bytes((b >> 3 | b << 5) & 0xFF for b in self.data[at:end]).decode("latin1").replace("\\", "/")
            self.files[name.upper()] = struct.unpack_from("<III", self.data, end + 1)
            at = end + 13

    def read(self, name):
        place, size, packed = self.files[name]
        at = self.START + place + 4
        return self.unpack(self.data[at : at + packed], size)

    @staticmethod
    def unpack(packed, size):
        """LZW with codes below 1F3Fh. An arithmetic coder codes them, for which all
        codes of the dictionary are equally likely."""
        word, top = 0xFFFFFFFF, 0x80000000
        pieces, have, held = bytes(packed) + bytes(64), 0, 0
        code, place = int.from_bytes(pieces[:4], "big"), 4
        low, high, late = 0, word, False
        out, words, last = bytearray(), [bytes([i]) for i in range(256)], None

        def shift(n):
            nonlocal code, low, high, place, have, held
            while have < n:
                held = held << 8 | pieces[place] if place < len(pieces) else held << 8
                place += 1
                have += 8
            have -= n
            code = (code << n | held >> have) & word
            held &= (1 << have) - 1
            low = low << n & word
            high = (high << n | (1 << n) - 1) & word

        while len(out) < size:
            count = len(words) + (last is not None)
            span = high - low + 1
            symbol = ((code - low + 1) * count - 1) // span
            high = low + (symbol + 1) * span // count - 1
            low += symbol * span // count
            while True:
                same = 32 - (low ^ high).bit_length()
                if same == 0:
                    # The first bits differ. After them 1 in low and 0 in high say nothing yet.
                    n = 31 - max((~low << 1 & word).bit_length(), (high << 1 & word).bit_length(), 0) + 1
                    if n:
                        late = True
                        shift(n)
                        code, low, high = code ^ top, low ^ top, high ^ top
                    break
                if late:
                    shift(1)
                    late = False
                    continue
                shift(same)
                break
            if last is None:
                text = words[symbol]
            else:
                text = words[symbol] if symbol < len(words) else last + last[:1]
                words.append(last + text[:1])
            out += text
            last = text
            if len(words) >= 0x1F3F:
                words, last = words[:256], None
        return bytes(out[:size])


def write(path, data, digest):
    """Writes a file and says whether it is the known one."""
    same = digest in (None, hashlib.sha256(data).hexdigest())
    path.write_bytes(data)
    print(f"{path.name:12} {len(data):8}  {'ok' if same else 'NOT the file of the GOG release'}")
    return same


def main():
    args = [a for a in sys.argv[1:] if a != "--all"]
    if len(args) != 2:
        raise SystemExit("usage: extract_game.py <folder with the game, an image, or a .sh> <output folder> [--all]")
    source, out = Path(args[0]), Path(args[1])
    epic = epic_files(source)
    if "EP1.EXE" in epic:
        (out / "EPIC").mkdir(parents=True, exist_ok=True)
        good = [write(out / "EPIC" / name, epic[name](), EPIC[name]) for name in EPIC if name in epic]
        missing = [name for name in EPIC if name not in epic]
        if missing:
            print("missing:", *missing)
        raise SystemExit(0 if all(good) and not missing else 1)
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
            bad += not write(out / folder / name, data, needed.get(name))
    if not found:
        raise SystemExit(f"{source}: no pinball game in this image")
    raise SystemExit(1 if bad else 0)


if __name__ == "__main__":
    main()
