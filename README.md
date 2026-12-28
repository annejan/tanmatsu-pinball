# Pinball Fantasies, Dreams, Illusions and Epic Pinball for Tanmatsu

Twenty-nine pinball tables on the [Tanmatsu](https://tanmatsu.cloud) badge. The app
runs the games' own DOS programs on a small emulated PC. Pinball Illusions is
different: its tables are native code, which works with the data of the game.

- **Pinball Fantasies** (Digital Illusions, 1994): Party Land, Speed Devils,
  Billion Dollar Gameshow, Stones N Bones.
- **Pinball Dreams Deluxe:** Ignition, Steel Wheel, Beat Box and Nightmare of
  Pinball Dreams, and Neptune, Safari, Revenge of the Robot Warriors and Stall
  Turn of Pinball Dreams 2.
- **Epic Pinball** (Epic MegaGames, 1993): Super Android, Pot of Gold, Excalibur,
  Crash and Burn, Magic, Jungle Pinball, Deep Sea, Enigma, Cyborgirl, Pangaea,
  Space Journey, Toy Factory, African Safari.
- **Pinball Illusions** (Digital Illusions, 1995): Law 'n Justice, Babewatch,
  Extreme Sports, The Vikings. Not in a release yet.

One of the games is enough. The menu shows what is on the card.

**Status:** version 0.2.0. It runs on the badge: Fantasies and Epic Pinball at
about 60 pictures a second, Dreams at 60 to 70. Scripts and a person played it
there; seven of Epic Pinball's thirteen tables have run by script only. Pinball
Illusions, not in a release yet, runs at 60 pictures a second, and at 70 with 350
lines. Tell us what does not work.

You need the files of the games. The app and this repository contain no game
data.

## Game data

Buy the [Pinball Gold Pack on GOG](https://www.gog.com/en/game/pinball_gold_pack).
It includes Pinball Fantasies Deluxe and Pinball Dreams Deluxe. Install them on
a PC, or unpack the installers with `innoextract`. Each has a file `game.gog`.
Then do one of these:

- Copy `game.gog` of Fantasies to the folder `/pinball` on the SD card, and
  `game.gog` of Dreams to the same folder under the name `dreams.gog`.
- Or run `tools/extract_game.py <folder with game.gog> <output folder>` for each
  game, and copy what it writes to `/pinball`: eight files for Fantasies, the
  folders `DREAMS1` and `DREAMS2` for Dreams. This is much smaller, and the
  tool checks each file.

Epic Pinball is [another purchase](https://www.gog.com/en/game/epic_pinball_the_complete_collection).
Run `tools/extract_game.py <installer for Linux (.sh), or folder with the game>
<output folder>`, and copy the folder `EPIC` that it writes to `/pinball`. Or copy
`EP1.EXE` to `EP13.EXE`, `SONG1.PSM` to `SONG13.PSM` and `SFX1.PIN` to `SFX13.PIN`
there yourself. The menu shows the tables that have their files.

For Pinball Illusions, do one of these with its GOG release:

- Copy its `game.gog` to `/pinball` under the name `illusions.gog`.
- Or copy `ILLUSION.EXE` to the folder `/pinball/ILLUSION`.
- Or run `tools/extract_game.py <folder with game.gog or ILLUSION.EXE> <output
  folder>`, and copy the folder `ILLUSION` that it writes to `/pinball`. It has 7 MB
  in place of 50.

The app does not play the CD tracks of Illusions: the same pieces come from the
game's own music modules.

The floppy versions are not tested.

High scores and settings go into `/pinball/save`.

## Keys

| Key | Does |
|---|---|
| Left, right (in the menu) | the other game |
| F1 to F8 | start a game for that number of players (in the demo; Epic: F1 to F4 in the menu) |
| Left Shift, Ctrl or Alt | left flipper |
| Right Shift or right Alt | right flipper |
| Arrow down | hold to pull the plunger, release to launch |
| Space | nudge the table |
| P | pause |
| M | music on or off |
| Tab | change the view |
| Esc, held for a second | leave the table |
| Flippers, then Space | choose a letter for the high scores, in Dreams and Illusions |
| Volume keys | volume |
| Power button | leave the app |

| USB gamepad | Does |
|---|---|
| LB, LT or D-pad left | left flipper |
| RB, RT, B or D-pad right | right flipper |
| A or D-pad down | plunger |
| X or D-pad up | nudge |
| Start | start a game for one player |
| Back, held | leave the table |

In Epic Pinball the arrows left and right are flippers too, and Z, `,` and `/` also
nudge. Before a ball is launched, arrow up shows the upper part of the table. After a
game with a score for the list, type three letters or choose them with up and down.

A bump of the badge can nudge the table too: set "Bump the badge to nudge" in Settings
to a hard or a light bump. It is off at first. Push the badge along its surface, not
through it. Each game's own rules for a tilt apply.

In Illusions, Enter also starts a game and launches the ball, and the arrows left and
right push the table to that side.

## Views

- **Scrolling:** the picture of the DOS game. That of Fantasies is 320x240,
  shown at exactly twice its size.
- **Whole, top left** and **Whole, top right:** the whole table at once. Hold
  the badge upright, with that side of the panel up. Best with a gamepad.

Settings also has the options of the games: balls, the number of lines, music
and colours, the table angle (not Dreams) and the scrolling (Fantasies).

## Build

```
git submodule update --init
make build DEVICE=tanmatsu            # with a log on the SD card
make build DEVICE=tanmatsu RELEASE=1  # without
make install DEVICE=tanmatsu          # over badgelink
```

Tests on a PC, without game data:

```
cmake -S host -B build-host && make -C build-host -j2
ctest --test-dir build-host
```

## Licence

GPL-3.0-or-later as a whole. The processor is from Fake86 (Mike Chambers), by
way of [pbf-table](https://github.com/Spritetm/pbf-table) (Sprite_tm). The
music player is after
[Pinball Fantasies Encore](https://github.com/pedrocatalao/pinball-fantasies-encore)
(Pedro Catalao). The tables of Illusions are from
[pinball-illusions-native](https://github.com/voobrazimoe/pinball-illusions-native)
(voobrazimoe), translated from Go to C++. [libxmp](https://github.com/libxmp/libxmp) plays the music of
Epic Pinball. [LICENSE](LICENSE) has the details.
