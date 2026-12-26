# Notes

## Decisions

| What | Choice | Why |
|---|---|---|
| Engine | the player's `TABLEn.PRG` on an 8086 emulator (Fake86 from pbf-table) | SCOUT.md |
| Upstream | verbatim copies in `components/pinball/fake86`; the build changes a copy (`cpu_changes.cmake`) and stops when a text is not found | no submodule: pbf-table also has parts of the game |
| DOS, int 65h, int 66h | in C (`pb_machine.c`) | the game's own launcher and sound driver are not needed |
| Video | Mode X in C, one 32-bit word for four pixels (`pb_vga.c`) | an address of the card is four pixels on the screen |
| Pacing | a timer at 60 or 70 Hz; a late picture is left out, never a frame of the table | the ball's speed is counted in frames |
| Idle, Fantasies | the program's loop ends after 8 to 15 rounds | it polls the driver some 250 times a frame: 17,500 instructions became 5,900. The game takes the number of rounds for chance, so it is not a fixed one |
| Idle, Dreams | a frame ends when a few instructions change no register and no flag | its loop waits for a byte that the callback sets |
| Dreams' budget | 60,000 instructions a frame (`pb_dreams_budget`) | above that the badge would lose pictures; the game then goes slower |
| Dreams' options | slope always the game's default | its other values are not known; the setting for Fantasies has another default |
| Leaving | Esc held for a second | the game takes Esc only in its demo, before a launch and in a pause |
| High scores | read from the program's memory twice a second | the game writes them only when it quits |
| Tasks | game on core 0; sound, input and display on core 1 | as in the sibling ports |
| Menu | our own | `INTRO.PRG` is a program of its own |

## Game files

Fantasies, in `/sd/pinball`: these eight, or `game.gog` of the GOG release (SHA-256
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

Dreams, in `/sd/pinball/DREAMS1` and `/sd/pinball/DREAMS2`, or its `game.gog` as
`/sd/pinball/dreams.gog` (SHA-256
`2a0602b50baf0d9e768ebb8e27279daa3d02ebe92a00c0e2d50c59418100f9be`).
`TIMER.BIN` on that CD is not needed.

```
DREAMS1/FLIPPERS.SPR   11672  cd181a5ac8f77b8e1a215a9b45d122063c8453c28b2e7b7ea94eafbc80085e3e
DREAMS1/LEVEL1.MOD    202088  ede1dbcd7130230d31f0d9ac348a5cd9698a882b5e51515e12472158c9f950ac
DREAMS1/LEVEL2.MOD    151524  1764f1fd2c07634b335f511fc7582e5369e4970a633740ab06309caba50fbc0a
DREAMS1/LEVEL3.MOD    153816  6096e60788c11faef7959c65546ec8e10149248cce711062d4e8e956a649e1ac
DREAMS1/LEVEL4.MOD    151800  cfbc351ee15ee371a0a02ac57ae14b303296315bffb158872d62594a808faadf
DREAMS1/PD.EXE         76882  84cc7432d5d45c381c4555abfc04827224a201d79a1b87c308c511810785f6e1
DREAMS1/TABLE2M.BBX   163840  54788a2058138736fd4d362a47fc5de57e6ff40b6fbc02c6d7cd16148cf441c6
DREAMS1/TABLE2M.IGN   163840  2bd3cc57870f9aab06c9be4e140aebf81fadcfb643117b45a6c431f6b321f255
DREAMS1/TABLE2M.NTM   163840  d1af671fe1089cc55ee8ecd52afe3d14d9734a0c830e7888721e2326face54d0
DREAMS1/TABLE2M.STW   163840  0fe9c172a3517e6ae1e42b2f40ed2e934befe349b6acb803b9b62c86c1eb31ef
DREAMS1/TBLDETHI.BBX    9912  661ea45f63538a0b1c65503a66bb30dccc5a6290a7c5fd59ff42314a3c1e9ff5
DREAMS1/TBLDETHI.NTM    6910  f6e76c385605a74f64c3ab7b556adabb9361f830fe8acfa3bef71aea5c764876
DREAMS1/TBLDETHI.STW    8428  75b2fbc19e3ecae466bc4d7656642a8598be1fd51ca92d51b917587c6d499913
DREAMS1/TBLDETLO.BBX   15875  15991bae0471607cb5d0fb91dc356b8995d97d25b4c5bd6608614594c86f5b5a
DREAMS1/TBLDETLO.IGN   13803  eac4fc8a5feca29a000ca8c86b0379289ffa100c80896b5b081e1d7f7c3c0160
DREAMS1/TBLDETLO.NTM   15214  b28cd3347ce8c3deb06de2b2be17ecc1337b55b74911a9b3d6c9ebc4d7e3e511
DREAMS1/TBLDETLO.STW   14649  ed4fddcbe6d1a1df5c9a5d020223debdaf662f93d5543a42faf541edc01baa2a
DREAMS2/FLIPPERS.SPR   12940  557c740219499ef698077546f1002ee39de852f4fc5996e95a67231b78ed5ef5
DREAMS2/LEVEL1.MOD    197008  bb70e2029eb00d1ac549ba44c8eafa31b34211ff32f52d07fb7ebb9acde21a6d
DREAMS2/LEVEL2.MOD    217848  3ee397c9f4e711fbdb70299e09ceee618fd75ec2bd7be46d62ff68b3c290a9a3
DREAMS2/LEVEL3.MOD    205094  0e37494e9f0a83e9a357839ded00dfb2ff02cd5fed217c0988dc5581f3cec655
DREAMS2/LEVEL4.MOD    194338  d40a386abe45e2505339d314d11e6e86662b5f051710ec9463becce5b0410d3b
DREAMS2/PD2.EXE        76162  7ed99d1efeffd9a429e161d581a492dd64314649c23068a8d8dfbec2490e3c1d
DREAMS2/TABLE2M.MNG   163840  23df65adccd4cb40db8552aaa9ae0b92654f94bed751f22beca72c8388cae7e6
DREAMS2/TABLE2M.SFR   163840  bc2009c6441a52286cb43b7192f10a1ae646a32fb0c4f0d5994671a04a2fa48b
DREAMS2/TABLE2M.STT   163840  5536a7fbfcfba96d33b56bba9c684f4a32f8b487ec8c3c728da5d2c86d9a78c3
DREAMS2/TABLE2M.UND   163840  4562ce51caa7d46631f60c6a438e08c2d4bfdd006c572226ba9e3ead1fb0513d
DREAMS2/TBLDETHI.MNG    6038  ce81b344c3959f2f185ccc1037c4e40e540facd24576cf1920908e7cc911a841
DREAMS2/TBLDETHI.SFR    5207  51c0f5e8505d401dd62f94f0380186ff14a6f1bdee960c34d7a1d15d563ea7cd
DREAMS2/TBLDETHI.STT    5163  e5beda0915a80e31503a1fed3162e5d442917ff3453a5cabe3b695ebdc861149
DREAMS2/TBLDETHI.UND    6120  7f076ed25dbc448c1699ab981d15e6e4ca231ed7ec7f23472569b12767dc222f
DREAMS2/TBLDETLO.MNG   14009  ead0b6fc6864206dbffa90758e6045fe32f12c954649f3e13b151b60df7d123d
DREAMS2/TBLDETLO.SFR   15375  359142fce2077d3f0fd829a1e1340857b74215fabb9cf81fce8c4014815eabf9
DREAMS2/TBLDETLO.STT   13971  86b26d3620a2ad2785b582d68efa4442d3e6b425edb277d98a342b75814c31c8
DREAMS2/TBLDETLO.UND   12190  d3eb4c5cf754d86dcf8a2d1a6f25c5886bd26b1e90a0254093617679b51ac30b
```

The app makes `save/settings.txt`, `save/table1.hi` to `table4.hi` (64
bytes, the game's own format) and `save/dreams1.hi` and `dreams2.hi` (144 bytes,
the form of `HISCORES.PD1` and `.PD2`). `script.txt` there is input for a test.

## Badge

Run on 26 December 2026 (SCOUT.md has the numbers). A run without a person:

1. Install, and copy the game files and `tools/badge_script.py > script.txt` to
   `/sd/pinball`. The run takes some 100 seconds and ends in the launcher.
2. Get `record.txt` (every build), `log.txt` and `profile.bin` (debug build) and
   `shot*.raw`. `port-kit/tools/shot2png.py` makes pictures of them.
3. Remove those and `script.txt`, and `save/settings.txt`: the script leaves
   the whole table as the view.

## Builds

| Build | Size | What |
|---|---|---|
| 1, debug | 723,520 | first link, not on a badge |
| 1, release | 557,008 | the same |
| 2, debug | 727,424 | with Pinball Dreams Deluxe; first run on the badge (1084acd) |
| 2, release | 560,912 | the same |
| 3, release | 562,032 | 5b42897: Dreams' display drawn in C; on the badge |

## Lessons for the skill

- Count the instructions of a slow emulated program by address before anything else. One
  loop of 25 instructions, which draws 20 letters, was two thirds of Pinball
  Dreams. Put into C behind an interrupt it took the frame from 13 to 7 ms and
  the pictures from 17 to 37 up to 60 to 70 a second. Source: `draw_letter()` in
  `pb_machine.c`, `record.txt` of 1084acd and 5b42897. Badge: yes. Belongs:
  choosing.md, "An emulator instead of a PC game".
- An 8086 program costs 470 to 550 ns an instruction on the badge (Fake86, code
  and data in PSRAM). Our estimate from host instruction counts gave 250 to 360 ns
  and was too low. Source: the heartbeat lines. Badge: yes. Belongs: choosing.md.

- A test for "the program waits" must compare the flags too. Stopped between a
  test and its jump, an emulated program comes back to the same place with the
  same registers, but the flag now ends the wait. Without the flags Pinball
  Dreams lost whole frames now and then, and nothing else showed it: no
  crash, no unknown call. Source: `waiting()` in `pb_machine.c`,
  `no_frame_lost()` in `host/selftest.c`. Badge: no. Belongs: diagnostics.md.
- Prove a shortcut of an emulator against the machine without it: hash the
  memory and the video memory in each frame. When they differ, run the plain
  machine against itself before calling it timing. Source: this session, 2,800
  frames on each table of Dreams, 2,400 on those of Fantasies. Badge: no. Belongs: diagnostics.md.
- A program can take the number of rounds of its idle loop for chance. A fixed
  even number of rounds gave the same lowest bit each frame. Vary it. Source:
  `run_loop()` in `pb_machine.c`. Badge: no. Belongs: choosing.md, "An emulator
  instead of a PC game".
- Read the shop's edition before judging a game by its first release: the 1992
  way of Pinball Dreams to drive sound is not in the Deluxe programs, which
  share the interface of Fantasies. Source: SCOUT.md. Badge: no. Belongs:
  choosing.md.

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
