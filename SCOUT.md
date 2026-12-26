# Scout: Pinball Fantasies on the Tanmatsu

**Go.** The app emulates the player's own table programs. With the files of
GOG all four tables play on a PC, and the badge build links. It has not run on
a badge.

## Approach

| Candidate | Licence | Result |
|---|---|---|
| Spritetm/pbf-table e49ed89 | Fake86 GPL-2.0-or-later, ibxm BSD-3-Clause, the rest Beer-ware; `original_pbf_src` has no licence | **Its way is used.** ESP32-S3 on its own board, 2 MB PSRAM or more. An 8086 emulator runs the unchanged `TABLEn.PRG` of the GOG release. Only `cpu.c` and `cpu.h` are copied: the repository also has source text and pictures of the game. |
| pedrocatalao/pinball-fantasies-encore cf54291 | code GPL-3.0-or-later, art CC BY-SA 4.0 | Native C++20. Needs SDL3 and OpenGL, and refuses the GOG release by its file hashes. Its music driver is the model for ours; its processor is our test reference. |
| pbfandroid 1d39fb5 | the translated code is "for preservation and study only" | A static translation: 6.5 MB as RV32, over the limit of 3.2 MB. |
| voobrazimoe/pinball-fantasies-native | MIT | Go: does not run on the badge. |
| historicalsource/pinballfantasies | none | Reference for behaviour only. |

No GPU is needed. The app repository has no pinball port.

**Completeness:** it is the original program, so rules, physics, scores and
dot matrix are the game's. Not there: the intro (`INTRO.PRG`), replaced by our
own menu, and the mouse.

## Measured on a PC, with the GOG files

- Four tables, 10 minutes each of random flippers: no unknown DOS, sound or
  launcher call, no stop. 90 s of each with address and undefined-behaviour
  sanitizers: clean.
- Emulated instructions a frame at 60 Hz: 5,300 to 5,900 on average over 5
  minutes, 32,917 in the worst frame seen in any run. At 350 lines and 70 Hz:
  5,800 to 7,000.
- Host instructions a frame (x86, callgrind): machine 591,000, scrolling view
  523,000, whole table 993,000, sound 80,000 or less.
- Input: a flipper key moves the flipper in the next emulated frame, and it is
  fully up 5 frames after the key.
- Music: our player and Encore's gave the same song position in 12,000 of
  12,000 ticks on each module, with jumps and effects, and a correlation of
  0.9995 or more when both took the nearest sample. Ours interpolates. No
  clipping.
- High scores: read, beaten, name typed, saved, read again. Settings also.
- 30,000,000 random instructions on our processor and Encore's: 0 differ.

RV32 size (`-O2`, ESP-IDF 6.0.2): processor 37.9 KB, the rest of the engine
13.6 KB, app and badge layer 15.3 KB. App: 723,520 bytes debug, 557,008 bytes
release (9 AppFS pages).

## Estimated, not measured

- Badge time a frame: 5 to 9 ms of 16.7 ms on one core. From the host's
  instruction counts, with 0.7 instructions a cycle at 360 MHz and some time
  for PSRAM. The worst emulated frames can take over 10 ms.
- Memory: about 4.5 MB of PSRAM: 640 KB and 256 KB for the PC, 0.75 MB for a
  table's files, 1.5 MB for pictures, 1.5 MB for the panel.
- Key to light: 2 to 3 frames, 35 to 50 ms.

## Not tested

The badge: speed, sound, keys, gamepad, card, picture. How it feels to play:
no human has played it. The floppy version of 1994.

## Game files

Eight files, 2,941,358 bytes: `TABLE1` to `TABLE4`, `.PRG` and `.MOD`.
NOTES.md has the hashes. GOG's Deluxe edition holds exactly these, inside the
CD image `game.gog` (raw sectors). The app also reads that image itself. The
floppy version is not needed. The OGG tracks are not used.

## The screen

| View | Picture | For | Against |
|---|---|---|---|
| Scrolling, landscape | 320x240 x 2 = 640x480 | as in 1994; both Shift keys are the flippers; sharp whole pixels | about a third of the table at once |
| Whole table, badge upright | 609x320 x 1.3125 = 799x420 | nothing scrolls; the largest whole table | the keyboard is at the side: needs a gamepad or a stand; uneven pixels |
| Whole table, landscape | 0.79 of its size, 252 pixels wide | no turning | small, loses pixels, and the kit does not scale below 1 |

**Recommended:** scrolling as the default, the whole table upright with one key
(Tab), top left or top right. Both are in the build.

GOG's "Full Table" mode is the same game with 29 other bytes in each table
program: it stops the scrolling and sets a video mode of 609 lines. So the
table is always whole in video memory, and our view needs no patch. Table 1
of that edition also runs here.

## Pinball Dreams and Pinball Illusions

- **Dreams:** in principle yes. It is a real-mode program too, but it drives
  the Sound Blaster and the timer itself, so it needs another service layer.
  `DropIn-Classics/pddnative` (C, no licence file) is the other way.
- **Illusions:** no. It is a 32-bit protected-mode program; an 8086 cannot run
  it. `DropIn-Classics/pinative` (C, no licence file, in progress) is the one
  to look at.

The GOG files of these two were not examined.
