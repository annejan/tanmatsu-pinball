# Notes

## Decisions

| What | Choice | Why |
|---|---|---|
| Engine | the player's `TABLEn.PRG` on an 8086 emulator (Fake86 from pbf-table) | SCOUT.md |
| Upstream | verbatim copies in `components/pinball/fake86`; the build changes a copy (`cpu_changes.cmake`) and stops when a text is not found | no submodule: pbf-table also has parts of the game |
| DOS, int 65h, int 66h | in C (`pb_machine.c`) | the game's own launcher and sound driver are not needed |
| Video | Mode X in C, one 32-bit word for four pixels (`pb_vga.c`) | an address of the card is four pixels on the screen |
| Pacing | a timer at 60 or 70 Hz; a late picture is left out, never a frame of the table | the ball's speed is counted in frames |
| Idle | the program's loop ends after 8 rounds | it polls the driver some 250 times a frame: 17,500 instructions became 5,900 |
| Leaving | Esc held for a second | the game takes Esc only in its demo, before a launch and in a pause |
| High scores | read from the program's memory twice a second | the game writes them only when it quits |
| Tasks | game on core 0; sound, input and display on core 1 | as in the sibling ports |
| Menu | our own | `INTRO.PRG` is a program of its own |

## Game files

In `/sd/pinball`: these eight, or `game.gog` of the GOG release (SHA-256
`7c31793b5fa2dce2a3145731152b4532770be51d1a91693818cfca6a61ae63c5`).

```
TABLE1.PRG  537030  bf6057d58f22ac31526007ee8669fce210023ccc43f64c8659596b5cbf7daa85
TABLE2.PRG  518198  47efd95bdaae6a410cdda3e032ffff447cb62428f06e3b6f94ec5034d1411e5c
TABLE3.PRG  504950  413e6c70d6a22629f903eaec6c1af10366b68beaedd93a4b6df489044359e0fd
TABLE4.PRG  522422  805953261e89b3e22360e7e9867c41f6a73dec4902700e723f919fc142670f60
TABLE1.MOD  210760  a0877e4372abe64b70d9e361bf257ea5a84c948771f0eace3433d5f6399060b5
TABLE2.MOD  211912  728629c54311386781271308e181ac0435f0582e90870accff0a42270d467529
TABLE3.MOD  219668  fb7bfd1c96a462cb03999d2e6f843a20d3de69ba05fcbd384a9f1c131b9a563a
TABLE4.MOD  216418  31ad7e671ae77c07c3d075e2f1fecd3d918fd921fa23acd9a1b0b6fc07fbbcea
```

The app makes `save/settings.txt` and `save/table1.hi` to `table4.hi` (64
bytes, the game's own format). `script.txt` there is input for a test.

## Badge

Not installed yet. The first run, without a person at the keys:

1. `make install DEVICE=tanmatsu` (`com.annejan.pinball`, 723,520 bytes).
2. Copy the game files, and `tools/badge_script.py > script.txt`, to
   `/sd/pinball`. The run takes some 100 seconds and ends in the launcher.
3. Get `log.txt`, `record.txt` and `shot*.raw`. Look at "machine", "view",
   "late" and "not drawn" in the heartbeat lines.
4. Remove `script.txt`. Then a person plays: flippers, plunger, sound, both
   views.

## Builds

| Build | Size | What |
|---|---|---|
| 1, debug | 723,520 | first link, not on a badge |
| 1, release | 557,008 | the same |

## Lessons for the skill

- List a repository's files before cloning it when game data is forbidden:
  pinball-fantasies-native carries the DOS demo, pbf-table pictures of the
  game. Source: this session (both clones deleted). Badge: no. Belongs:
  choosing.md.
- An engine can refuse the GOG release: Encore checks the hashes of the 1994
  floppy files. Compare the hash list with the shop's files before choosing.
  Source: Encore cf54291. Badge: no. Belongs: choosing.md.
- GOG's Pinball Fantasies Deluxe is a CD image `game.gog` with raw sectors of
  2352 bytes (data at 24). The folders in it give their real length, not whole
  sectors: round up. Source: `components/pinball/port/pb_files.c`. Badge: no.
  Belongs: storage-memory.md.
- A DOS program that waits by polling can take most of the emulated
  instructions. Count by address first, then end the slice at the polling call:
  17,500 to 5,900 a frame. Source: `pb_loop_rounds` in `pb_machine.c`. Badge:
  no. Belongs: choosing.md, "An emulator instead of a PC game".
- Fake86 as in pbf-table differs from a 386 in SBB, DAA, DAS, IDIV, IMUL flags
  and shifts. A differential test against a second processor finds it in a
  second. In 40 minutes of play the final state was the same with and without
  the fixes, so do not blame it for a fault without a test. Source:
  `host/cpudiff.cpp`, `engine/cpu_fixes.h`. Badge: no. Belongs: diagnostics.md.
- The VGA's 240-line mode doubles its lines with bit 7 of CRTC register 9: 480
  counted lines are 240. Source: `pb_vga_layout()`. Badge: no. Belongs:
  display.md.
- A quit event that comes again at each poll hangs a loop "while there are
  events". Stop at the first one. Source: `play()` in `pb_app.c`. Badge: no.
  Belongs: input.md.
- Compare a rewritten module player with its model by song position and by
  correlation with interpolation off. That found played-out samples that a
  note without a sample number must start again. Source: `pb_music.c`. Badge:
  no. Belongs: audio.md.
