# Scout: Pinball Fantasies on the Tanmatsu

**Go.** The app emulates the player's own table programs. With the files of
GOG all four tables play on a PC, and so do the eight of Pinball Dreams Deluxe
(see below). It runs on the badge.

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
- Emulated instructions a frame at 60 Hz: 5,100 to 5,900 on average over
  those 10 minutes, 31,970 in the worst frame. At 350 lines and 70 Hz:
  5,800 to 7,000.
- Host instructions a frame (x86, callgrind): machine 591,000, scrolling view
  523,000, whole table 993,000, sound 85,000.
- Input: a flipper key moves the flipper in the next emulated frame, and it is
  fully up 5 frames after the key.
- Music: our player and Encore's gave the same song position in 12,000 of
  12,000 ticks on each module, with jumps and effects, and a correlation of
  0.9995 or more when both took the nearest sample. Ours interpolates. No
  clipping.
- High scores: read, beaten, name typed, saved, read again. Settings also.
- 30,000,000 random instructions on our processor and Encore's: 0 differ.

RV32 size (`-O2`, ESP-IDF 6.0.2): processor 37.9 KB, the rest of the engine
13.6 KB, app and badge layer 15.3 KB. App with both games: 727,424 bytes debug,
560,912 bytes release (9 AppFS pages).

## Measured on the badge

26 December 2026, release build 5b42897, a script of 100 s without a person:

| Table, view | Pictures a second | Machine a frame | View a frame |
|---|---|---|---|
| Party Land, scrolling | 60 of 60 | 3.1 to 4.2 ms | 3.0 ms |
| Stones N Bones, whole table | 60 of 60 | 3.5 to 3.9 ms | 8.0 ms |
| Ignition, scrolling | 66 to 70 of 70 | 1.9 to 6.8 ms | 2.3 ms |
| Safari, whole table | 61 to 68 of 70 | 1.9 to 7.4 ms | 7.0 ms |

- Before the loop that draws Dreams' display was put into C, Dreams took 13 ms
  a frame in play and showed 17 to 37 pictures a second.
- Free: 29.5 MB of PSRAM, 296 KB of internal memory. A table starts in some
  0.7 s, in which nothing moves.
- Sound, by a microphone beside it: 20 dB above the room, and silent between tables.
  Mixing takes 2.5 % of one core.
- The pictures that the app saved are right in both games and both views.

## Estimated before that run

- Badge time a frame: 5 to 9 ms of 16.7 ms on one core. From the host's
  instruction counts, with 0.7 instructions a cycle at 360 MHz and some time
  for PSRAM. The worst emulated frames can take over 10 ms.
- Memory: about 4.5 MB of PSRAM: 640 KB and 256 KB for the PC, 0.75 MB for a
  table's files, 1.5 MB for pictures, 1.5 MB for the panel.
- Key to light: 2 to 3 frames, 35 to 50 ms.

## Epic Pinball: in the same app

- **Files:** `EP1.EXE` to `EP13.EXE`, a program for each table, with `SONGn.PSM` and
  `SFXn.PIN`: 39 files, 5.1 MB. GOG's Complete Collection has all thirteen.
- **Fits:** 286 code in real mode, 320x240 unchained with a split screen, all of
  the table in video memory (two pictures, shown in turn). All sound goes
  through one routine; an interrupt of ours is in its place.
- **Pacing:** its timer steps the ball three times a picture and then waits for the
  retrace. `epic_frame()` does the same with the counter that the program sets.
- **Not used:** `PINBALL.EXE` (intro, menu, high scores) and the MASI drivers.

Measured on a PC, thirteen tables, 34 to 68 s of random flippers each, most to the
end of the game: no unknown call. 14,400 to 22,400 instructions a frame on average;
at most 4 frames a run over 60,000, when a table starts or ends.

## Not tested

The badge's keys, a gamepad, the time from key to light.
The floppy version of 1994. Seven of the thirteen tables of Epic Pinball on the badge.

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

## Pinball Dreams Deluxe: done, in the same app

An earlier text here said that Dreams drives the Sound Blaster and the timer
itself. That is wrong for the Deluxe edition: it uses the same sound driver
interface (int 66h) as Fantasies, and every call was answered already.

- **Files:** two programs with four tables each, `PD.EXE` and `PD2.EXE`, each
  with modules, table pictures and lamp data: 35 files, 3,124,756 bytes. The
  names of the modules are the same in both, so each has a folder.
- **Added:** the table's number on the command line, loading files by name, the
  options file and the high scores (made in memory), and a test for its waiting loop.

Measured on a PC, eight tables, 5 minutes each of random flippers at 70 Hz:

- No unknown call, no stop. 90 s of each with the sanitizers: clean.
- 6,800 to 25,200 instructions a frame on average; Safari costs most. A frame
  ends at 60,000: 0.3 to 1.3 % of the frames get there. In those the game does
  not move the ball in time, as on a slow PC of its day.
- Host instructions a frame (callgrind, Stall Turn, 15,200 emulated):
  machine 1,373,000, scrolling view 435,000.
- The waiting-loop test and a shortcut for one slow loop change nothing: video
  memory was equal to that of the plain machine in all of 2,800 frames on each table.
- High scores: beaten, name entered, saved, read again.

Estimated for the badge, in the same way as above: 5 to 6 ms of 14.3 ms a frame
on average, 9 ms on Safari, 11 ms at 30,000 instructions, some 20 ms in the
frames that reach 60,000. A late picture is left out. So Dreams has less room
than Fantasies.

## Pinball Illusions: estimate only

This was before the Go port `pinball-illusions-native` was found. The app has a
translation of that port now, and no 386: see NOTES.md. The estimate stays here for
the DOSBox port.

It is a 32-bit program under the pMAX extender, so this app cannot run it. The
DOSBox port's 386 recompiler (t386) is the engine to try.

- **What it needs:** pinative's notes (docs/HANDOFF.md) have runs of the original on
  a counted clock of 6,000,000 instructions a second. The attract mode kept
  up: at most 86,000 instructions a frame at 70 Hz. The start of a ball took
  two refreshes a frame, about 170,500 instructions with the waiting. So a
  busy frame takes 86,000 to 171,000, or 6 to 12 million a second.
- **What t386 gives:** 28 to 37 million a second in menus, but 5.3 to 7.5
  million in Wolfenstein 3D, which writes to a Mode X screen (measured on the badge,
  NOTES.md of tanmatsu-dosbox). Illusions' VGA mode is of that kind too (planes,
  360x350). Mixing 16 kHz stereo sound comes on top.
- **So:** full speed with today's t386 is not likely in play. 30 to 50 frames a
  second is a fair guess; menus can reach 70. Full speed needs the VGA writes to
  stay in the translated code, which that port's notes name as the next step.
- **Also open:** pMAX under t386, a CD drive with audio tracks (the game stops
  without one), a file of 49 MB, and 16 MB for the PC beside the recompiler.
- Not measured: our own count. The runner of those notes was not built here.
