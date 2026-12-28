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
| Pacing, Epic | 60 Hz; the timer interrupt at the rate that the program sets, three times a picture, and the retrace on port 3DAh | its interrupt steps the ball and then waits for the retrace |
| Idle, Epic | six reads of port 3DAh in a row by the main program end the picture | it waits there for the next one |
| Sound, Epic | an interrupt of ours in place of the MASI driver's routine; libxmp plays the `.PSM` files | the program gets the address of that routine in its command line |
| High scores, Epic | our own list | the game keeps them in `PINBALL.EXE`, which we do not run; a table leaves its scores in memory when it ends |
| Pictures, Epic | made on core 1 while the machine goes on | core 0 was full (5% idle). The game draws in a hidden picture and then shows it; in 40 s of play on each table the shown one changed in 0.2 to 14% of the frames, by lamps and text |
| Leaving | Esc held for a second | the game takes Esc only in its demo, before a launch and in a pause |
| High scores | read from the program's memory twice a second | the game writes them only when it quits |
| Tasks | game on core 0; sound, input and display on core 1 | as in the sibling ports |
| Menu | our own | `INTRO.PRG` is a program of its own |

## Pinball Illusions

| What | Choice | Why |
|---|---|---|
| Engine | the tables of `pinball-illusions-native` (Go, 66ea378, MIT), translated to C++ by `tools/go2cpp` | a 386 with a DOS extender is too slow here (SCOUT.md), and Go has no port for the P4 |
| Around it | `engine.cpp`, by hand: memory, the extender's services, video registers, frames | the Go one is for a PC with a window |
| Start | the table itself; no intro, no menu, no options screen of the game | this app has a menu |
| Music | the modules, not the CD's tracks | the same pieces, and no 40 MB of OGG |
| Files | the app unpacks `ILLUSION.EXE` or the CD image itself | one file to copy |
| Leaving | the callbacks of a frame return false and `longjmp` goes back to `ill_play()` | the game's loops are deep inside; the lists of the C++ side are in a chain and are freed after it |
| Letters of a name | also with the flippers, then Enter or space | a gamepad has no letters |
| Speed of the balls | counted in frames, as in the others | 60 Hz with 240 lines, 70 Hz with 350 |

`components/illusions/gen` is made by `tools/go2cpp/translate.sh <clone>`: do not edit
it. The translator prints each place where C++ may do calls in another order than Go;
all of them were looked at. `illhost` and `pbapp` (host/) run it on a PC; with
`-DSANITIZE=ON` each access to a list is checked.

Compared with the Go program on 2026-12-28 (`tools/go2cpp/compare.go` and
`illhost trace=<seed>`): keys by chance, and for each frame hashes of the video
memory, the colours and the sound. In 120,000 frames of each table, a third of
them with 350 lines and a new game every 1000 frames, all of them were the same.
The one part that differs on purpose is the choice of letters with the flippers.
Not compared with the original DOS program.

On the badge on 2026-12-28 (45bb7b7, a TEST=1 build, by script, without sound):

| | Pictures a second | Core 0, core 1 idle | Late |
|---|---|---|---|
| four tables, scrolling | 60 | | |
| four tables, whole | 60 | 80%, 20 to 36% | 0 |
| Law 'n Justice, Extreme Sports, 350 lines | 70 | | |

A table loads in less than 2 seconds. Free: 262 KB of internal RAM and 24 MB of PSRAM at least; 12 of
the 16 KB of the game's stack are never used. In the whole view the conversion takes
9 to 12 ms on core 1 and the longest frame was 16.5 of 16.7 ms: little is left there.

Played by hand on the badge later that day (ebf5790, with sound): one game of about 95 s at
60 pictures a second, no error in the log, and the player reports that it worked and that the
sound was perfect. Not tried there: name entry, a gamepad, and ILLUSION.EXE or the CD image in
place of the unpacked files.

In the same slot Epic's Excalibur, Crash and Burn, Magic, Enigma, Pangaea, Space Journey and
African Safari ran on the badge for the first time: about 60 in play, no crash.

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

Epic, in `/sd/pinball/EPIC`, from the Complete Collection of GOG:

```
EPIC/EP1.EXE      251787  74386323e39a039e2864db852a178a7f0829a33490ced83420179f331837365f
EPIC/EP2.EXE      255691  e1dda05a10b5486fb5fcb3de7ea239910f8463339d152674dc6ec0c88e8fb5df
EPIC/EP3.EXE      245259  e361922d1b0dcab6e974bc189cf12ef35600f27213ed605c7205e9047c9a64c2
EPIC/EP4.EXE      250027  cc7a8a888192ce4e2251266aefbce9c769b9a79493f86c6346506569c19443e3
EPIC/EP5.EXE      226971  9ca3bc107f71b6680244d83efbbd48cd49f4905d028a598be26183a96224aff5
EPIC/EP6.EXE      252683  8f4293af29d1bb4d4745a228d186c937a2a7f3af199434fccd1bc9080a2307b5
EPIC/EP7.EXE      240571  d369f9a34d31580b1db7083cd0d268ac47f8ef0d502a3d7675c78b962d14496a
EPIC/EP8.EXE      298763  6bf4afd450756c22d9577c496b2cb03593b2d59431e3acc473838fe104aaccf2
EPIC/EP9.EXE      242315  c429a0415f4e10d90fdfb2ec33feea9513cfe26050e9ddfb87c873a2fc4c208b
EPIC/EP10.EXE     246683  f59471b61375d720049fbd220d09809085653becb2f04cf322ddbb1f692c9a9c
EPIC/EP11.EXE     224763  2cf73ea34b276fea0ac867fe5ebc02e3d542f64e02efde368dd59f45ed0e374d
EPIC/EP12.EXE     235051  f57ef937218233e4953eaaf158bacbbea9c3441891eb3b414b019f794deec20b
EPIC/EP13.EXE     217307  523b476df68efde7c538c0a1454020d4ed841c129c575917ab9769e89f532dbd
EPIC/SFX1.PIN     116478  a198385798919521319497c282e242be63a7c82b29212e47e702d4150a75feaf
EPIC/SFX2.PIN     126325  d2d110e52f847b496cb00b9d90258487e626e2ba21d08de2f82dad9d30164583
EPIC/SFX3.PIN      57062  6ff6730be46a91218d5903685e3feef87c6addb21ff1388ed34e9d1d21fe0bb1
EPIC/SFX4.PIN      92798  50c3ab93cd4e3af47e1d012538db04fac9e103f3be0f7b521aeec2db6b775b65
EPIC/SFX5.PIN      21340  fa0900eb986fb39c39f0f22cb0caded08bfc9bbabb89219d6e2117822b98511e
EPIC/SFX6.PIN      92481  8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f
EPIC/SFX7.PIN     133901  cbfc528a248ea6d8d9b6e37cb7fca1277b95339ac329e46d094b555fd93084d9
EPIC/SFX8.PIN     132042  56f3b380cba4943cca133db8055a257570084af6c2fbd30de5d3d0680528cd46
EPIC/SFX9.PIN     106545  bc3e227f4b2bc6aeb0baf7ec4c007065a45bfc7324a3f66f69100f11ee490e20
EPIC/SFX10.PIN    111018  acbc5a5492866d16d81eeed0aff7670de67c9b23a8fb23f4a7935fe2f782eaa0
EPIC/SFX11.PIN     93673  04216882538f597da7a74df949f276e3f3e9ca86859c2f5bf6b5d2c93d067086
EPIC/SFX12.PIN     97778  e3a36bdb6827065bb9d447ab2bd36419354f46323619f50dcc0c47f02a9dc573
EPIC/SFX13.PIN     92481  8fd5b483bc021cb8f04166305c3bd24da035aaffc9e457f5004f90a56bb6314f
EPIC/SONG1.PSM     66896  e320c93cb015fbc7bbdd4928fdfb32bc1ebd6ff4fef14e9c0ba2613f5ccc2286
EPIC/SONG2.PSM     49374  a6de15a5fd288def6d0dfb09f71733098d3ab9122327cc28a308112c2923925b
EPIC/SONG3.PSM    178082  8534267781f3892431ab0f071e5877aea4040c92fccace83496f63554e881d2b
EPIC/SONG4.PSM    153871  895f534aa42c6a79eac0b9eb92a60e3f310a6c2c2e60cb0510f4b8d5330a8f62
EPIC/SONG5.PSM     20018  ffd19d3e1172a267ad96710322fe229007f045260222082a444ba6582c690505
EPIC/SONG6.PSM    145994  7d24144febb433eb2974cf9c48183faf344451462107f6f4de14af224b4f0db1
EPIC/SONG7.PSM    120516  d667540aab3240c7859dd0f8fff7ff0feb90c0cd3f0765e41e9638d949662431
EPIC/SONG8.PSM     48923  143d6a11ee5a7da62d8ecb3066190d07c3f082f750042ba5cc2713f43d274618
EPIC/SONG9.PSM     86068  94156973feb31b81284466472159ee6be66b01319917df2c129a484f14200c40
EPIC/SONG10.PSM   124903  fe534cc519ebca0d3f69f60401c2d3e16c9384eca9434193349c90020cd7df60
EPIC/SONG11.PSM   144593  b80aaa41ff6c9f0387e3019040ef650f091422305aecc2cada5a8abdea7cd09a
EPIC/SONG12.PSM   114671  fb3b520a1e85e9479ef3edeb11f994840d1fddb08f29f3c8b8490cd343937c0b
EPIC/SONG13.PSM    63870  93bfcfb3106844a57015c52605186cbaa2904b1915b9279e7d24cccec95eec70
```

The app makes `save/settings.txt`, `save/table1.hi` to `table4.hi` (64
bytes, the game's own format) and `save/dreams1.hi` and `dreams2.hi` (144 bytes,
the form of `HISCORES.PD1` and `.PD2`), and `save/epic1.hi` to `epic13.hi` (64 bytes, the
form of Fantasies). `script.txt` there is input for a test.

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
| 4, debug | 865,280 | with Epic Pinball; stack fault at its first table |
| 4, release | 698,752 | the same |
| 5, debug | 865,280 | 5bae131: Epic's first run on the badge; scrolling 56 to 58 pictures a second, whole table 30 to 39 |
| 6, debug | 865,536 | 8e6578c: Epic's pictures made on core 1; four tables, both views: 58 to 60 pictures a second |

## Epic Pinball: checked on a PC

- All thirteen tables under the address and undefined-behaviour sanitizers, 20 s
  each: no report, no unknown call. One table with four players for 150 s.
- The app from a script with a gamepad only: menu, game, high score, menu.
- The twelve tables of Fantasies and Dreams against v0.1.0, 45 s each with the
  same keys: the same pictures, sound and end state.

Played by hand on the badge on 28 December 2026 (build 6): Jungle Pinball twice and
Cyborgirl, with 59 to 60 pictures a second in play, no crash, two high scores saved. Also
Stones N Bones and Party Land of Fantasies, at 60.

## A bump of the badge

- `pb_bump.c` finds a bump in the accelerometer's x and y, which lie along the panel; keys
  push along z. `bump_task` reads 100 samples a second, only when a table asks for bumps:
  each read waits 450 us in the sensor's driver on core 1.
- A bump presses the game's nudge key for 80 ms: Space, and Z in Epic, where Space also
  launches the ball. On a PC the pictures equal those of the key, in one table of each game.
- No nudge in a pause, nor in Illusions while no game runs or a name is typed. In Dreams a
  bump can take a letter of a name.
- Played on the badge on 2026-12-28 (859f903, thresholds 8 and 4 m/s2, two games, 100 s,
  60 pictures a second): 7 nudges with the hard setting, 5 with the light one. While nobody
  bumped, keys shook the badge with 2.1 m/s2 at most. Bumps had peaks up to 18. With 8,
  shakes of 6.3 to 7.9 gave no nudge, so the hard setting is 6 now; not played with yet.
  One nudge of the light setting, 4.2, came 144 ms after a key: a bump or the key.
- The log has a line for each bump, and every 5 s the largest shake just after a key and at
  other times.

## Lessons for the skill

- When the emulator fills one core, look at whether the game swaps pages. If it
  draws in a hidden picture, the conversion for the panel can run on the other core
  without a copy: 30 to 39 became 58 to 60 pictures a second. First count on a PC
  how often the shown page changes in the next frame. Source: 8e6578c, `show()` in
  `pb_app.c`, `record.txt` of 5bae131 and 8e6578c. Badge: yes. Belongs: display.md.
- libxmp takes an MD5 checksum of each module through a 16 KB buffer on the stack
  (`set_md5sum()` in `load.c`, 4.7.4). On a task with 16 KB that is a stack
  protection fault at the first load, and no PC run shows it. Build a copy with a
  smaller `BUFLEN`, and give libraries `-Werror=frame-larger-than=4096`. Source:
  `components/libxmp/sources.cmake`. Badge: yes. Belongs: audio.md, storage-memory.md.
- Run each new game under the sanitizers before a build goes to a person. The
  whole-table view read 64 words past the video memory in all thirteen tables of
  Epic Pinball, the pictures looked right, and the self test had no such
  case. Source: `pb_view_table()`, 68bcd5f. Badge: no. Belongs: diagnostics.md.
- Keep the last release as a host build and play it against the new one with the same
  keys. Equal hashes of pictures and sound clear all the old games in seconds.
  Source: this session. Badge: no. Belongs: diagnostics.md.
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
- An engine in Go can come over by machine: a translator of 1000-odd lines on top of
  `go/types` gave C++ that was the same as the Go program in every frame, in one
  night. Compare hashes of picture, colours and sound for each frame with keys by
  chance, and start new games all the time: with one game a run, the first check
  saw mostly the demo. Source: `tools/go2cpp`, `illhost trace=`. Badge: yes.
  Belongs: choosing.md, diagnostics.md.
- An app that starts at full volume cannot be tested by script at night. Give the
  test build volume 0 and a save folder of its own. Source: `TEST=1` in the
  Makefile. Badge: yes. Belongs: playtest.md, shared-badge.md.
