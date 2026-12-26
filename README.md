# Pinball Fantasies for Tanmatsu

The four tables of Pinball Fantasies (Digital Illusions, 1994) on the
[Tanmatsu](https://tanmatsu.cloud) badge: Party Land, Speed Devils, Billion
Dollar Gameshow and Stones N Bones. The app runs the game's own DOS programs
on a small emulated PC.

**Status:** in development. It plays on a PC and links for the badge. It has
not yet run on a badge.

You need the files of the game. The app and this repository contain no game
data.

## Game data

Buy the [Pinball Gold Pack on GOG](https://www.gog.com/en/game/pinball_gold_pack).
It includes Pinball Fantasies Deluxe. Install that on a PC, or unpack the installer with `innoextract`. Then do one of
these:

- Copy `game.gog` to the folder `/pinball` on the SD card.
- Or run `tools/extract_game.py <folder with game.gog> <output folder>` and
  copy the eight files, `TABLE1.PRG` to `TABLE4.PRG` and `TABLE1.MOD` to
  `TABLE4.MOD`, to `/pinball`. The tool checks each file.

The files of the floppy version of 1994 are not tested.

High scores and settings go into `/pinball/save`.

## Keys

| Key | Does |
|---|---|
| F1 to F6 | start a game for 1 to 6 players (in the demo) |
| Left Shift, Ctrl or Alt | left flipper |
| Right Shift or right Alt | right flipper |
| Arrow down | hold to pull the plunger, release to launch |
| Space | nudge the table |
| P | pause |
| M | music on or off |
| Tab | change the view |
| Esc, held for a second | leave the table |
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

## Views

- **Scrolling:** the picture of 1994, 320x240 at twice its size.
- **Whole, top left** and **Whole, top right:** the whole table at once. Hold
  the badge upright, with that side of the panel up. Best with a gamepad.

Settings also has the options of the game: balls, table angle, scrolling, 240
or 350 lines, music and colours.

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
(Pedro Catalao). [LICENSE](LICENSE) has the details.
