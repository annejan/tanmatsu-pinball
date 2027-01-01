# Changelog

## 0.3.1

- With a Stadia controller each trigger also did what the other one does:
  both flippers went up together. Each trigger works its own flipper now.
- A gamepad with twelve numbered buttons, such as a Logitech F310 with its switch
  at D, had its buttons in the wrong places. They are right now.
- The game starts at the volume that is set in the launcher, and no longer at
  the loudest. That can be a lot softer than before. The volume keys change it
  as before.

## 0.3.0

- Pinball Illusions: its four tables as native code, from pinball-illusions-native.
  The app reads `ILLUSION.EXE` or the GOG release's `game.gog` itself.
- A bump of the badge can nudge the table. It is a setting, off at first.
- The message without game data names all the games.

## 0.2.0

- Epic Pinball: the thirteen tables of the Complete Collection, in the same app,
  with music, effects, both views and a list of high scores.
- `tools/extract_game.py` also takes Epic Pinball's files out of GOG's installer for Linux.

## 0.1.0

The first release.

- The four tables of Pinball Fantasies and the eight of Pinball Dreams Deluxe,
  from the games' own DOS programs, with music, sound and high scores.
- A scrolling view, and the whole table with the badge upright (Tab).
- The badge's keyboard or a USB gamepad.
- Reads `game.gog` of the GOG release from the SD card, or the files in it.

You need the games' files. They are not part of this release.
