// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#pragma once

#include "cpu.h"

namespace port {

struct Ball;
struct Corridor;
struct Dot;
struct Choice;
struct Shooting;
struct Game;
struct Routine;
struct VideoMode;
struct Module;
struct ModuleData;
struct BonusData;
struct Font;
struct TextStyle;
struct Point;

struct OfNameSelector {
    uint32_t name;
    uint32_t selector;
};


// Variables of the balls, from vars.
constexpr int ballCount = 0xD32;
constexpr int ballsLeft = 0xD34;  // of the loop over them
constexpr int pushX = 0xD42;  // what a nudge adds to a ball's speed against the table
constexpr int pushY = 0xD44;
constexpr int shiftX = 0xD4A;  // of the table by a nudge, in pixels
constexpr int shiftY = 0xD4C;
constexpr int othersLeft = 0xD40;  // of the loop over the balls after one
constexpr int ballList = 0x1046;
constexpr int gravityY = 0xE3A;  // added to the floor's own slope
constexpr int gravityX = 0xE40;
constexpr int cellRows = 0x21E6;  // the first cell of each row of 8 lines
constexpr int slopes = 0x28EE;
constexpr int frozen = 0xFC5;  // the debugging key stops the balls
constexpr int refresh = 0xCB8E;  // frames per second

constexpr int tableHeight = 600;
constexpr int ballWidth = 16;


constexpr int ballStuck = 0x01;  // negative: held somewhere
constexpr int ballOnFloor = 0x03;  // not 0: does not roll
constexpr int ballBumper = 0x04;  // the number of the bumper it touches,
constexpr int ballSling = 0x05;  // or of the slingshot,
constexpr int ballKick = 0x06;  // and what that adds along its side
constexpr int ballLayer = 0x08;  // 0 the table, FFh the ramps
constexpr int ballGone = 0x09;
constexpr int ballTouching = 0x0C;  // points in touch
constexpr int ballSpeedX = 0x0E;
constexpr int ballSpeedY = 0x10;
constexpr int ballX = 0x12;  // in pixels
constexpr int ballY = 0x14;
constexpr int ballFlipX = 0x1A;  // speed that a flipper gives
constexpr int ballFlipY = 0x1C;
constexpr int ballExactX = 0x1E;  // in 1/1024 pixels
constexpr int ballExactY = 0x22;
constexpr int ballSpin = 0x26;
constexpr int ballAngle = 0x28;  // of what it touches, 800h is a full turn
constexpr int ballTouchX = 0x2A;
constexpr int ballTouchY = 0x2C;
constexpr int ballPointX = 0x2E;
constexpr int ballPointY = 0x30;
constexpr int ballSurface = 0x32;
constexpr int ballMaterial = 0x34;  // four words of the surface
constexpr int ballSlopeX = 0x3C;
constexpr int ballSlopeY = 0x3E;
constexpr int ballSurfaces = 0x50;  // of its layer: surfaces,
constexpr int ballShape = 0x54;  // solid pixels,
constexpr int ballCells = 0x5C;  // slope of each cell
constexpr int ballZone = 0x6C;

constexpr int sines = 0x16981;  // of a full turn in 800h steps, times 8000h
constexpr int cosines = 0x16D81;
constexpr int topSpeed = 0xFFF;
constexpr int bumperList = 0x28D6;  // the lamps and scores of the bumpers,
constexpr int slingList = 0x28DA;  // and of the slingshots

// The four words of a surface.
constexpr int glance = 52;  // a flatter hit than this only slides
constexpr int spring = 54;  // what is left of the speed, of 100h
constexpr int deadStop = 56;  // a softer hit stops
constexpr int grip = 58;  // how slowly the spin follows, of 100h

// A bumper's or slingshot's record.
constexpr int hitNow = 0x00;
constexpr int hitTimer = 0x01;
constexpr int hitSound = 0x02;  // address of the effect
constexpr int hitScript = 0x06;
constexpr int hitPoints = 0x16;  // the end of them
constexpr int hitFrames = 6;  // until it can be hit again

// Variables of the keys, from vars.
constexpr int keyNudgeRight = 0xE7E;  // pushes the table to the left
constexpr int keyNudgeUp = 0xE7F;
constexpr int keyNudgeLeft = 0xEFE;
constexpr int keyLeft1 = 0xE70;
constexpr int keyLeft2 = 0xE63;
constexpr int keyRight1 = 0xE7C;
constexpr int keyRight2 = 0xEE3;
constexpr int nudgeX = 0xD46;  // how far the table is pushed, 100h is a pixel
constexpr int nudgeY = 0xD48;
constexpr int tiltPerPush = 0xE3E;
constexpr int nudgeNew = 0x2A76;  // bits of the nudges that were not held before
constexpr int nudgeHeld = 0x2A77;
constexpr int tiltCount = 0x2A78;
constexpr int leftOn = 0x2A7B;
constexpr int rightOn = 0x2A7C;
constexpr int leftUp = 0x2A7D;  // a flipper is at its end
constexpr int rightUp = 0x2A7E;
constexpr int flippersOn = 0x2A7F;
constexpr int soundsMade = 0x1053E;  // leftUp and rightUp when a sound was last made
constexpr int soundUp = 0x1004C;
constexpr int soundDown = 0x10066;


// From a. Each corridor holds a byte: the low four bits are how near its
// visitor is, the high ones which it is. Those of the ring's ends follow and
// go before it, for what is seen beside.
constexpr int ringArrow = 0x00;  // which arrow shows, in bytes of ringArrows
constexpr int ringBusy = 0x02;  // someone is there that is worth points
constexpr int ringBefore = 0x03;
constexpr int ringCells = 0x04;
constexpr int ringAfter = 0x0C;
constexpr int ringFrame = 0x14;
constexpr int ringPause = 0x15;  // frames in which nobody comes
constexpr int ringSpeed = 0x16;  // of the steps
constexpr int ringTurning = 0x17;  // of the turn, or 0
constexpr int ringMoves = 0x18;  // of the visitors
constexpr int ringPlace = 0x1A;  // on the way
constexpr int ringFacing = 0x1C;  // a corridor,
constexpr int ringAngle = 0x1D;  // and 128ths of the way to the next one
constexpr int ringStage = 0x1E;  // an index of ringStages
constexpr int ringKind = 0x1F;
constexpr int ringChance = 0x20;  // a random number
constexpr int ringQuits = 0x22;
constexpr int ringWait = 0x23;  // frames until the visitors move
constexpr int ringSides = 0x24;  // where the five corridors in view are
constexpr int ringOver = 0x2E;
constexpr int ringFilm = 0x30;  // pictures over all, with the routine for when they end
constexpr int ringLeft = 0x2F;  // frames of it
constexpr int ringStages = 0x44;  // time between moves, speed, kind
constexpr int ringPoints1 = 0x8C;  // the end of them
constexpr int ringPoints2 = 0x94;
constexpr int ringRise = 0x94;  // of the floor, for each place
constexpr int ringBend = 0x297;
constexpr int ringArrows = 0xAC98;  // from the module: picture and place
constexpr int ringLooks = 0xAA98;  // for each content of a corridor, its picture
constexpr int ringSizes = 0xAA54;  // for each distance: twice the margin, and the width
constexpr int ringText = 0x90AE;  // scripts
constexpr int ringLost = 0x90BA;
constexpr int ringFilmQuit = 0x9A88;
constexpr int ringFilmHit = 0x9AEC;
constexpr int ringFilmDone = 0x9BC8;  // the routine for one that goes on after it
constexpr int soundQuit = 0x1953D;
constexpr int soundHurt = 0x19557;
constexpr int soundPoints = 0x194A1;
constexpr int corridors = 8;
constexpr int nearness = 0x0F;
constexpr int filmQuit = 24;  // frames
constexpr int filmHit = 54;
constexpr int restFrames = 150;
constexpr int pictureYou = 0x11;
constexpr int pictureWay = 0x2C;
constexpr int pictureRows = 16;

// Variables of the display, from vars.
constexpr int displayIn = 0x2A26;  // where the next program goes in displayAll
constexpr int priority = 0x2A3A;  // two bytes, of what is on
constexpr int waiting = 0x2A3C;  // for an animation or the time below
constexpr int waitFrames = 0x2A3E;
constexpr int displayDelay = 0x2A40;
constexpr int loopsLeft = 0x2A4E;
constexpr int animations = 0x2A50;  // the first of a list,
constexpr int lastAnimation = 0x2A54;  // and the last
constexpr int background = 0x2A58;  // the program to run when there is no other,
constexpr int backAnimation = 0x2A5C;  // and its animation
constexpr int countAmount = 0x2A70;  // the end of a number of the table's
constexpr int displayBusy = 0x2A74;  // with something that is no program
constexpr int perSecond = 0x50;
constexpr int displayRing = 0xF71C;  // variable of the program: the memory of displayAll
constexpr int blinkPhase = 0x0BAD4;  // changes every frame

// A program for the display is a header and commands, each a word and its
// arguments. A frame runs one of them; the background's run all at once.
constexpr int programFlags = 0;  // 1 for a background
constexpr int programPriority = 2;  // two bytes
constexpr int programAt = 4;
constexpr int programCode = 6;

// The commands, with 0 for the end.
constexpr int putAnimation = 1;
constexpr int putNothing = 2;  // clears both layers
constexpr int putText = 3;  //
constexpr int putCount = 5;  // a number at an address
constexpr int putDecimal = 6;  //
constexpr int putFor = 7;  // waits for some seconds, or for the animations
constexpr int putScore = 8;  //
constexpr int putPlayersCount = 9;  // one of a list with a number for each player
constexpr int putDelay = 10;  // waits before the next command
constexpr int putRoutine = 11;  // runs a routine of the table
constexpr int putBackground = 12;  // starts the background's animation
constexpr int putNoTexts = 13;  //
constexpr int putAmount = 14;  // countAmount
constexpr int putNoPictures = 15;  //
constexpr int putEffect = 16;  // plays a sound or music
constexpr int putBonus = 18;  //
constexpr int putLoops = 19;  // sets how often to loop,
constexpr int putLoop = 20;  // and loops
constexpr int putOtherColours = 24;  //
constexpr int putColours = 25;  //
constexpr int putBlinking = 26;  // a text, in some of the frames


// An animation.
constexpr int animNext = 0x00;
constexpr int animX = 0x06;  // in bytes of the Amiga's screen, 8 of its dots each
constexpr int animRepeats = 0x0E;
constexpr int animWait = 0x10;  // frames to the next picture,
constexpr int animSpeed = 0x11;  // and between pictures
constexpr int animLeft = 0x12;  // pictures
constexpr int animAt = 0x16;  // where the next one is in the file, 0 at the start
constexpr int animWidth = 0x1A;
constexpr int animHeight = 0x1E;
constexpr int animCount = 0x22;  // of pictures
constexpr int animNumber = 0x24;  // in the file
constexpr int animFile = 0x278D2;  // selector

// Variables of the music, from vars. The record of a piece says where in the
// table's module it is, and its track on the CD.
constexpr int musicLevel = 0x59;  // of what plays, and of the lasting piece
constexpr int musicTrack = 0x2A80;
constexpr int musicStart = 0x2A84;  // above 0 for a jingle, below for what lasts
constexpr int musicPosition = 0x2A88;
constexpr int musicRow = 0x2A8A;

constexpr int textKept = 0x27D04;  // selectors
constexpr int pictureKept = 0x27D06;


// A table is 336 by 600 pixels. The video memory has it below the display, in
// four planes with every fourth pixel each. Two copies in memory have the same
// form, but one plane after the other: the picture without the balls and
// flippers, and what the balls cover.
constexpr int tableRow = 336 / 4;  // bytes of a row in a plane
constexpr int planeSize = tableRow * tableHeight;
constexpr int tableStart = 0x1500;  // in the video memory
constexpr int maskRow = 336 / 8;
constexpr int videoSelector = 0xA117;
constexpr int pictureSelector = 0xA119;
constexpr int coverSelector = 0xA11B;

// Variables of the scrolling, from vars.
constexpr int seenTop = 0xD58;  // the first row of the table that is seen,
constexpr int seenShown = 0x9A;  // and the last one that was shown
constexpr int seenMost = 0xD54;  // the largest seenTop
constexpr int seenAbove = 0xD52;  // rows that should be seen above the ball
constexpr int scrollSlow = 0xE3C;
constexpr int seenUp = 0x98;  // without a game: the table moves back up
constexpr int ballSeen = 0xD5A;  // x and y of the ball that is followed
constexpr int displayStart = 0xBAD2;  // a variable of the program: where the picture begins
constexpr int frameDone = 0xBAD1;  // set in the retrace

// Of a ball, to put back what was under it.
constexpr int ballMask = 0x58;  // where things of the table are above its layer
constexpr int ballPlanes = 0x6E;  // the plane of its first column, and planes to write
constexpr int ballAt = 0x70;  // in the video memory, or 0
constexpr int ballCovered = 0x72;  // its first pixel


// More of a flipper's record. Its angles count 3 degrees each.
constexpr int flipperNone = 3;  // in the first byte
constexpr int flipperPicture = 0x30;  // offsets of the pictures, by the turn
constexpr int flipperFile = 0x1F2;  // selector
constexpr int flipperShown = 0x1F4;  // the turn on the screen
constexpr int flippersOf = 0x28FE;  // from vars

// A ball that is lost gets a place below the table, where erasing it does no
// harm.
constexpr int belowTable = 0xDBD8 - (1 << 16);

// More of a flipper's record.
constexpr int flipperStop = 0x08;  // the angle at the other end
constexpr int flipperSize = 0x2C;  // of the shapes
constexpr int flipperBounds = 0xF0;
constexpr int flipperFull = 120;  // a full turn
constexpr int flipperData = 0x1502E;  // selector of the file
constexpr int fileRow = 8;  // bytes of a row in one of its four bit planes
constexpr int fileWidth = 8 * fileRow;
constexpr int pictureColumns = 16;  // for each plane
constexpr int spareRows = 2;
constexpr int shapeRow = 16;  // bytes
constexpr int shapeEdge = 32;  // rows above and below the flipper, and pixels beside it

constexpr int keyLast = 0xF1;  // from vars: the key that went down last
constexpr int keyEnter = 0x1C;
constexpr int gamePictures = 0xB195;  // selector
constexpr int repeatFrames = 25;  // before a held key counts again


constexpr int choiceLeft = 0x10;  // frames until the key counts again
constexpr int choiceRight = 0x11;
constexpr int choiceShown = 0x12;  // the picture
constexpr int choiceTime = 0x14;  // and how long it still stays
constexpr int choiceSets = 0x16;  // three lists of colours
constexpr int choiceTexts = 0x22;  // and names
constexpr int choices = 3;
constexpr int choiceTo = 0x1A760;  // from the module: where the colours go
constexpr int choiceMusic = 0x4CBE;  // a script


constexpr int shotHits = 0x00;
constexpr int shotLives = 0x02;
constexpr int shotAim = 0x04;
constexpr int shotLeft = 0x06;  // frames until the key counts again
constexpr int shotRight = 0x07;
constexpr int shotEnough = 0x08;
constexpr int shotPoints = 0x12;  // the end of them
constexpr int shotPlaces = 0x12;  // four, of the size:
constexpr int placeSize = 6;
constexpr int placeTime = 0;  // that it stays as it is
constexpr int placePhase = 2;
constexpr int placeShows = 4;
constexpr int shotRandom = 0x42;  // the next of 256 times
constexpr int placesX = 0x44;
constexpr int aimsAt = 0x4C;
constexpr int shotPhases = 0x54;  // time and what it shows
constexpr int shotTimes = 0x88;
constexpr int shotForAll = 0x2A0;  // points, the end
constexpr int shotForOne = 0x2A8;
constexpr int phases = 10;
constexpr int places = 4;
constexpr int enough = 25;
constexpr int mostHits = 30;
constexpr int badGuy = 2;
constexpr int shoots = 0x8000;  // a phase in which one shoots at the player
constexpr int soundShoots = 0x11CA9;
constexpr int soundHit = 0x11CC3;
constexpr int hitDigits = 0x6061;  // in the text of the script
constexpr int scriptAll = 0x5FAE;
constexpr int scriptMany = 0x5F96;
constexpr int scriptFew = 0x5FA2;

// A goal's record: something to hit while it is open.
constexpr int goalFlags = 0x00;
constexpr int goalOpen = 0x01;  // a bit for each player
constexpr int goalDone = 0x02;  // too
constexpr int goalLamp = 0x04;
constexpr int goalOther = 0x08;  // a lamp that it lights
constexpr int goalOpened = 0x0C;  // the effect and what the display shows when it opens,
constexpr int goalEffect = 0x10;  // and the same when it is reached
constexpr int goalNews = 0x14;
constexpr int goalText = 0x18;
constexpr int goalPoints = 0x2C;  // the end of them
constexpr int goalKind = 0x2C;
constexpr int goalTime = 0x2E;  // frames until it closes, or negative
constexpr int goalNext = 0x30;  // of the open ones
constexpr int goalArg = 0x34;  // what these are depends on the kind
constexpr int goalArg2 = 0x38;
constexpr int goalAmount = 0x40;  // the end of an amount
constexpr int staysOpen = 0x0A;  // flags: it can be reached again,
constexpr int staysLit = 0x02;
constexpr int goalListed = 0x04;  // it is in the list,
constexpr int notInModes = 0x10;  // its lamp is off during a mode
constexpr int forever = 0xFFFF;
constexpr int openHead = 0x2A32;
constexpr int openTail = 0x2A36;
constexpr int modeScript = 0xD5E;  // the script of the mode that runs, or 0
constexpr int secondTicks = 0x50;  // frames in a second

// The kinds of goals that do more than their scripts.
constexpr int giveBall = 1;
constexpr int holdBonus = 2;
constexpr int collectBonus = 3;
constexpr int multiplyBonus = 5;
constexpr int countUp = 6;
constexpr int giveAmount = 7;
constexpr int keepBonus = 8;
constexpr int doubleScore = 9;
constexpr int giveEach = 10;
constexpr int raiseAmount = 11;
constexpr int doubleBonus = 13;
constexpr int giveRaised = 14;
constexpr int addAmount = 15;
constexpr int countAndGive = 16;
constexpr int runScript = 17;
constexpr int raiseAndCount = 18;
constexpr int giveTimed = 19;
constexpr int restartTime = 20;
constexpr int count = 21;
constexpr int showCount = 22;
constexpr int moreTime = 23;
constexpr int countDown = 24;
constexpr int takeAmount = 25;
constexpr int pickOne = 26;
constexpr int addOther = 27;

// What a player has beside the score, after it.
constexpr int bonusEnd = 0x10;
constexpr int extraBalls = 0x10;
constexpr int bonusHeld = 0x11;
constexpr int bonusTimes = 0x12;
constexpr int bonusKept = 0x14;
constexpr int againLamp = 0x290A;
constexpr int randomNumber = 0xBAD4;  // a variable of the program

// A counter's record. Its steps follow it: how many it takes, a bit for each
// player who had it, a script and a lamp. After the last one there is
// a negative number.
constexpr int counterFlags = 0x00;
constexpr int counterStart = 0x02;
constexpr int counterMax = 0x04;
constexpr int counterAll = 0x06;  // for each player: how many there were,
constexpr int counterNow = 0x16;  // and how many since it started again
constexpr int raisedTime = 0x26;  // frames until the amount is the first one again
constexpr int counterFirst = 0x28;  // the amount at the start, 8 bytes,
constexpr int counterSum = 0x30;  // now,
constexpr int counterMore = 0x38;  // the end of it; and what is added to it
constexpr int counterStep = 0x40;  // the end of that; the most that it can be
constexpr int counterFull = 0x48;  // a script for when the counter is at its maximum,
constexpr int counterAgain = 0x4C;  // and for when all steps are done
constexpr int counterSteps = 0x50;
constexpr int stepDone = 0x02;
constexpr int stepScript = 0x04;
constexpr int stepLamp = 0x08;
constexpr int stepSize = 0x0C;
constexpr int stepLamps = 0x02;  // flags: the lamps show the next step
constexpr int stepOnce = 0x04;
constexpr int stepsWrap = 0xFFFE;  // after the last step: start again

// A slide's record: a value that moves to its end, each number 8 bytes.
constexpr int slideMoves = 0x00;
constexpr int slideDown = 0x01;
constexpr int slideValue = 0x02;
constexpr int slideStep = 0x22;  // the end of it
constexpr int slideEnd = 0x12;
constexpr int slideFrom = 0x22;
constexpr int slideList = 0x290E;

// Tables of how two balls hit each other.
constexpr int pairs = 0x24C19;  // by their distance: 4 words each
constexpr int pairRows = 0x13760;  // where the rows of pairs are
constexpr int pairKinds = 0x13784;  // where the original's code for each direction is
// For each distance across the direction, what a speed of -100h to FFh
// turns into: its parts sin*cos, cos*cos and sin*sin.
constexpr int mixed = 0x17F81;
constexpr int straight = 0x1B381;
constexpr int across = 0x1E781;
constexpr int turnedRow = 0x14493;  // where a distance is in them

// A lamp's record.
constexpr int lampOn = 0x00;  // a bit for each player
constexpr int lampLit = 0x01;  // what is seen, 0 or FFh
constexpr int lampBlinks = 0x02;  // bit 0: for a moment, bit 1: until it is put out
constexpr int lampLeft = 0x03;  // frames until it changes,
constexpr int lampRate = 0x04;  // and between changes
constexpr int lampOnToo = 0x05;  // as lampOn
constexpr int lampNext = 0x10;  // of a group that blinks together

// Variables of lamps that blink for a moment, from vars.
constexpr int blinkLamp = 0x17B2;  // this one now,
constexpr int blinkCount = 0x17B6;  // for so many frames
constexpr int blinkTop = 0x17B8;  // of the stack of the others: a count and a lamp each
constexpr int groupBlink = 0x181C;  // the same for groups of lamps
constexpr int groupCount = 0x1820;
constexpr int groupTop = 0x1822;
constexpr int blinkBottom = 0xE2FA;
constexpr int groupBottom = 0xE364;
constexpr int blinkSize = 6;
constexpr int slowBlink = 8;  // frames between changes

// More of a lamp's record.
constexpr int lampNotDrawn = 0x04;  // flags in lampBlinks,
constexpr int lampLarge = 0x08;  // it has a target's picture
constexpr int lampX = 0x14;  // of that
constexpr int lampY = 0x18;
constexpr int lampNumber = 0x1C;

// The lamps of a table are in groups, for each of which there is a record.
constexpr int groupLamps = 0x00;  // the first one
constexpr int groupFlags = 0x04;  // bit 0: it blinks, bit 1: nothing happens when all are lit
constexpr int groupReward = 0x06;  // for when they are
constexpr int lampGroups = 0x28DE;  // from vars: a list of the groups, and before it one of
//                     those whose lit lamps the flippers move on
constexpr int lampNo = 0x16AC;  // of the lamp before the one that is next,
constexpr int lampGroup = 0x16AE;  // and the place of its group in the list
constexpr int lampSeen = 0x16B2;  // what each lamp shows, 0 or FFh
constexpr int moveRight = 0x2A7B;  // a flipper's key was pressed
constexpr int moveLeft = 0x2A7C;
constexpr int lampsMoved = 0x2A7A;
constexpr int groupFrames = 16;

// Services of the extender: the interrupt, and the function in AH.
constexpr int pmaxMemory = 0x92;
constexpr int allocateBlock = 0x0A;
constexpr int allocateFlat = 0x09;  // gives a linear address
constexpr int freeFlat = 0x02;
constexpr int freeBlock = 0x05;
constexpr int pmaxSystem = 0x93;
constexpr int getVector = 0x03;
constexpr int setVector = 0x04;
constexpr int videoMemory = 0x05;  // its selector
constexpr int copySelector = 0x08;
constexpr int dropSelector = 0x0D;
constexpr int commandLine = 0x11;
constexpr int pmaxFiles = 0x94;
constexpr int loadFile = 0x01;
constexpr int driverName = 0x05;
constexpr int saveRecord = 0x06;

// Two lists of what to free after the table: selectors, and linear addresses.
constexpr int selectorsEnd = 0xA121;  // points behind the last
constexpr int selectorList = 0xA125;
constexpr int blocksEnd = 0xA1ED;
constexpr int blockList = 0xA1F1;
constexpr int listBytes = 200;

// Variables of the program. Those with a file or memory are selectors.
constexpr int variables = 0xCB3E;  // where vars is, for all tables
constexpr int tableNumber = 0xA311;  // from 1
constexpr int tableIndex = 0xCC22;  // from 0
constexpr int dataCopy = 0xA10B;  // the program's data segment
constexpr int tableModule = 0xA10D;
constexpr int moduleBase = 0xA11D;  // its place in the data segment
constexpr int moduleRelocs = 0xB725;
constexpr int videoGames = 0xB195;  // file of the video games' pictures
constexpr int fontFiles = 0x26EA3;  // five
constexpr int fontSizes = 0x26EB7;
constexpr int fontSheet = 0x26EAD;
constexpr int driverFile = 0x98A6;
constexpr int driverSelector = 39076;


// Tables with a file missing.
constexpr int noDropShapes = 2;
constexpr int noVideoGame = 3;
constexpr int oneModule = 4;

// The keyboard's interrupt is the table's meanwhile.
constexpr int keyboard = 1;  // interrupt 9
constexpr int keysBefore = 0xA017;  // its far address before
constexpr int tableKeys = 0xA076;
constexpr int nothingHeld = 0xA2C7;

// The options' record (docs/program.md).
constexpr int options = 0x9D;
constexpr int optionBalls = options;
constexpr int optionAngle = options + 1;
constexpr int optionScroll = options + 2;
constexpr int optionMost = options + 3;
constexpr int optionTilt = options + 4;
constexpr int optionScores = options + 7;
constexpr int scoresBytes = 50;
constexpr int optionChoices = 0xB2C0;  // tables of what they stand for

constexpr int balls13 = 0x10AE;  // the records of the 13 balls, from vars
constexpr int ballList2 = 0x107A;  // and a second list of them
constexpr int ballsMost = 13;
constexpr int ballNo = 0x0A;  // from 1

// Lamps and targets are drawn into the copy of the table's picture, and on the
// screen where no ball covers them.
constexpr int lampFile = 0x28C19;  // selectors of files with pictures: first their
constexpr int targetFile = 0x28C25;  // offsets, then for each its width, height and pixels
constexpr int shapeFile = 0x28C2B;  // of drop targets, for the balls
constexpr int pictureWidth = 0x28C39;  // of the last picture
constexpr int pictureHeight = 0x28C3D;
constexpr int lampWanted = 0x283BE;  // FFh or 0 for each lamp,
constexpr int lampDrawn = 0x284BD;  // and what is on the screen
constexpr int targetWanted = 0x285BC;  // 100 records of 8: what is on the screen,
constexpr int targetCount = 100;  // what it should be, and the place
constexpr int dropWanted = 0x288DC;  // 100 records of 8: what it should be, what is on

// A picture that lights up: its place and number.
constexpr int lightX = 0x00;
constexpr int lightY = 0x04;
constexpr int lightNo = 0x08;

// More of a drop target's record.
constexpr int dropShift = 0x26;  // of its shape: the offset in the layer,
constexpr int dropTable = 0x2A;  // 1 on the table, else on the ramps,
constexpr int dropX = 0x2E;
constexpr int dropY = 0x32;
constexpr int dropPicture = 0x36;
constexpr int dropShape = 0x3A;  // the number of its shape,
constexpr int dropBits = 0x3E;  // and its place in the first byte
constexpr int dropShapeWidth = 0x42;
constexpr int dropNumber = 0x44;




// The 68000's registers, which the original keeps in memory.
constexpr int regA0 = 0x00;
constexpr int regA1 = 0x04;
constexpr int regA2 = 0x08;
constexpr int regA3 = 0x0C;
constexpr int regBall = 0x10;  // A4, nearly always the ball
constexpr int regVars = 0x14;  // A5, the variables
constexpr int regD0 = 0x20;
constexpr int regD6 = 0x38;
constexpr int regD7 = 0x3C;

// A zone of a table: a rectangle and what the ball does there. The list ends
// with a negative number.
constexpr int zoneSize = 0x0E;
constexpr int zoneKind = 0x08;
constexpr int zoneRecord = 0x0A;
constexpr int ballZones = 0x64;  // the zones of the ball's layer,
constexpr int ballTriggers = 0x60;  // and what its surfaces from 20h on do
constexpr int ballID = 0x0A;
constexpr int ballLane = 0x68;  // the lane that the ball is in, or 0
constexpr int ballNew = 0x0B;

// The kinds of zones.
constexpr int zoneStart = 0;  // the way into the table
constexpr int zoneLane = 1;
constexpr int zoneUp = 2;  // onto the ramps
constexpr int zoneDown = 3;
constexpr int zoneHole = 4;

constexpr int newBall = 0xD2F;  // a ball has not been in play
constexpr int ballNumber = 0xD36;
constexpr int lastBall = 0xE38;
constexpr int launched = 0xD3C;
constexpr int relaunched = 0xD3D;
constexpr int ballScript = 0x2912;
constexpr int lastScript = 0x2916;
constexpr int holesFull = 0x2A6C;
constexpr int holeEffect = 0x100CE;

// A lane's record. It starts with the ball that is in it.
constexpr int laneEffect = 0x02;
constexpr int laneScript = 0x06;
constexpr int laneLamp = 0x0A;
constexpr int lanePoints = 0x1E;  // the end of the points when its lamp was off,
constexpr int laneMore = 0x26;  // and when it was on

// A hole's record.
constexpr int holeBall = 0x01;  // the ball in it
constexpr int holeKeeps = 0x02;  // it keeps the ball
constexpr int holeCount = 0x03;
constexpr int holeScript = 0x14;
constexpr int holePoints = 0x2C;  // the end of them
constexpr int holeLamp = 0x2C;

// The kinds of triggers, the first word of each.
constexpr int triggerTarget = 0;
constexpr int triggerDrop = 1;  // a target that goes down
constexpr int triggerRamp = 2;

// A target's record.
constexpr int targetTimer = 0x02;  // frames until it can be hit again
constexpr int targetLamp = 0x04;
constexpr int targetEffect = 0x08;
constexpr int targetGroup = 0x0C;
constexpr int targetScript = 0x10;
constexpr int groupPoints = 0x12;
constexpr int groupMore = 0x1A;
constexpr int groupScript = 0x1A;

// A drop target's record.
constexpr int dropLamp = 0x02;
constexpr int dropSound = 0x06;
constexpr int dropDown = 0x0B;
constexpr int dropNext = 0x1E;  // of its bank
constexpr int dropBank = 0x22;
constexpr int bankFlags = 0x04;  // bit 0: stays down
constexpr int bankPoints = 0x16;
constexpr int bankScript = 0x16;
constexpr int redrawTop = 0x2A60;  // of the stack of what is to be drawn: 1 and a target
constexpr int raiseTop = 0x2AD0;  // and of the banks that come up again

constexpr int countdowns = 0x28E6;  // a list of records with a timer
constexpr int triggers1 = 0x28B6;  // the triggers of the table,
constexpr int triggers2 = 0x28CE;  // and of the ramps

// Variables of the rules, from vars.
constexpr int playerBit = 0xD72;  // the number of the player's bit in a lamp or award,
constexpr int playerMask = 0xD74;  // and the bit
constexpr int playerRecord = 0xD76;  // address of the score, 8 bytes, and the bonus after it
constexpr int showList = 0x2A1E;  // 64 scripts to run, in a ring
constexpr int showNext = 0x2A1A;  // where the next one goes
constexpr int showNow = 0x2A1C;
constexpr int scoreMade = 0x2F35B;  // a variable of the program: there were points


// Ports of the video card.
constexpr int attributePort = 0x3C0;
constexpr int miscPort = 0x3C2;
constexpr int sequencerPort = 0x3C4;
constexpr int colourPort = 0x3C8;
constexpr int miscRead = 0x3CC;
constexpr int crtcPort = 0x3D4;
constexpr int statusPort = 0x3DA;



constexpr int mode320 = 3;
constexpr int optionMode = 0xA2;  // of the options' record,
constexpr int optionBIOS = 0xA3;  // and the BIOS's number for an SVGA mode
constexpr int frameTimer = 0x9B8E;
constexpr int displayLeft = 0xB922;

// tablePalette points to the 256 colours, in 8 bits each.
constexpr int tablePalette = 0xF434;

constexpr int fadeSteps = 32;

// tableRetrace is the original's wait for the retrace while a table is faded.
constexpr int tableRetrace = 0x3D372;

// Files with pictures of eight bit planes have the planes side by side.
constexpr int tablePicture = 0xF430;  // points to that of the table
constexpr int pictureBytes = 48;  // of a row in a plane

// A script's record: the position in it, then the commands. Each is a number
// and its arguments; 0 ends the script.
constexpr int scriptAt = 0x02;
constexpr int scriptCode = 0x04;

// Variables of the scripts, from vars.
constexpr int scriptNow = 0x2A22;  // the one that runs, or 0
constexpr int modeRuns = 0xD4F;
constexpr int modeWaits = 0xD50;
constexpr int modeEnds = 0xD51;
constexpr int modeTime = 0xD62;  // frames left of a wait, or negative
constexpr int modeGoal = 0xD66;  // that ends the wait
constexpr int modeLate = 0xD6A;  // where to go on after the time,
constexpr int modeOver = 0xD6C;  // or when the balls are lost
constexpr int loopCount = 0xD6E;
constexpr int ballsToCome = 0xD3A;  // extra balls that are not launched yet
constexpr int multiball = 0xD2E;
constexpr int saveTime = 0xD3E;
constexpr int clockSeconds = 0x2A6E;  // of the wait, for the display
constexpr int displayNow = 0x2A2E;
constexpr int displayAll = 0x2A2A;  // programs to run, a ring as showList
constexpr int displayAt = 0x2A28;
constexpr int gameNow = 0x2A70;  // a video game: its first and its next part
constexpr int gameRuns = 0x2A74;
constexpr int gameOver = 0x2A7F;
constexpr int gameHelp = 0x2CD10;  // the routines of the program that it uses
constexpr int holeEvents = 0x2A64;  // the top of the stack of holes that changed
constexpr int holeFlags = 0x00;  // bit 1: shut
constexpr int holeTarget = 0x34;
constexpr int waitState = 0xE44;

// The commands.
constexpr int cmdOpen = 1;  // a goal until it is reached
constexpr int cmdOpenFor = 2;  // some seconds
constexpr int cmdFinish = 3;  // a goal cannot be reached any more
constexpr int cmdRaiseTarget = 4;  // a drop target
constexpr int cmdReach = 5;  // a goal
constexpr int cmdResetAmount = 6;
constexpr int cmdSetAmount = 7;
constexpr int cmdOpenHole = 8;
constexpr int cmdMode = 9;
constexpr int cmdJump = 10;
constexpr int cmdSaveBall = 11;  // for some seconds
constexpr int cmdReopen = 12;
constexpr int cmdResetCounter = 13;
constexpr int cmdClose = 14;
constexpr int cmdStartSlide = 15;
constexpr int cmdStopSlide = 16;
constexpr int cmdNews = 17;
constexpr int cmdSetMore = 18;
constexpr int cmdMusic = 19;
constexpr int cmdVideoGame = 20;
constexpr int cmdSetCount = 21;
constexpr int cmdRestartCount = 22;
constexpr int cmdUnless = 23;  // a goal is open
constexpr int cmdShutHole = 24;
constexpr int cmdQuiet = 25;
constexpr int cmdFreeBall = 26;
constexpr int cmdBalls = 27;
constexpr int cmdWait = 28;
constexpr int cmdLoop = 29;
constexpr int cmdOnLost = 30;
constexpr int cmdLoopCount = 31;


constexpr int ballByID = 0x1076;  // the balls by their numbers, from 1
constexpr int plungerLane = 0x2906;  // starts with the number of the ball at the plunger
constexpr int launchKey = 0xE62;
constexpr int launchSpeed = 0x1770;
constexpr int launchEffect = 0x1009A;

constexpr int allBalls = 0x10AE;  // from vars: the records of the balls
constexpr int ballSize = 0x76;
constexpr int mostBalls = 13;
constexpr int allGoals = 0x28E2;  // from vars: lists that end with 0
constexpr int pickLists = 0x28EA;
constexpr int showRing = 0xF618;  // a variable of the program: the memory of showList


// Variables of the program.
constexpr int driverEntry = 0x98A0;  // a far pointer
constexpr int musicPaused = 0x9C6B;
constexpr int moduleVolume = 0x9CA0;  // now, and before the pause
constexpr int cdVolume = 0x9CA4;  // the same
constexpr int jingleEnded = 0x9CE5;  // the driver sets it
constexpr int nextModule = 0x9CE6;  // to start when the track ends: order and slot
constexpr int trackFrames = 0x9DBD;  // that the track still plays
constexpr int trackNow = 0x9DC1;
constexpr int trackPlays = 0x9DC5;
constexpr int jinglePlays = 0x9DC6;
constexpr int soundRank = 0x9F86;  // of the effect that plays
constexpr int moduleFull = 0x100;
constexpr int cdFull = 0xC0;
constexpr int endsAlone = 1;  // of a level: the track is timed,
constexpr int mutesCD = 4;  // the jingle silences the CD

// Functions of the driver.
constexpr int drvInit = 0x00;
constexpr int drvStart = 0x01;
constexpr int drvPause = 0x02;  // and goes on
constexpr int drvSilent = 0x03;
constexpr int drvLoad = 0x04;
constexpr int drvUnload = 0x05;
constexpr int drvPoll = 0x06;  // tells the program of a jingle's end
constexpr int drvSample = 0x07;
constexpr int drvPlay = 0x08;
constexpr int drvRaw = 0x09;
constexpr int drvJingle = 0x0A;
constexpr int drvEnd = 0x0B;
constexpr int drvVolume = 0x0C;
constexpr int drvTicks = 0x0D;  // since drvStart
constexpr int drvFrame = 0x0E;  // calls a routine once per frame,
constexpr int drvScreen = 0x0F;  // another in the retrace,
constexpr int drvEnded = 0x11;  // and one when a jingle has ended
constexpr int drvBusy = 0x12;

constexpr int effectVoice = 4;

// Of an effect's record.
constexpr int soundPriority = 0x02;
constexpr int soundVolume = 0x04;
constexpr int soundNote = 0x06;
constexpr int soundSize = 0x08;
constexpr int soundSlot = 0x12;  // of a module's sample
constexpr int soundSample = 0x14;
constexpr int soundData = 0x16;

// Requests to the CD, in the program's memory. DOS only sees a copy.
constexpr int cdStop = 0x35E94;
constexpr int cdPlay = 0x35EA1;
constexpr int cdPlayFrom = cdPlay + 0x0E;
constexpr int cdPlayCount = cdPlay + 0x12;
constexpr int cdControl = 0x35EDC;
constexpr int cdRequest = 25 * 4;
constexpr int cdDrive = 0x3631B;
constexpr int cdTracks = 0x35F1B;  // where they start: frame, second and minute
constexpr int framesSecond = 75;

constexpr int cdRead = 3;
constexpr int cdWrite = 12;

// Routines that the driver calls.
constexpr int onFrame = 0xB99C;
constexpr int onRetrace = 0xB9B9;
constexpr int onJingleEnd = 0x9CD4;

// The state of a table, which decides what a frame does. Most states run for
// one frame; some wait inside for more of them.
constexpr int stateSetup = 2;  // of a game
constexpr int stateNames = 3;  // the high scores
constexpr int statePlay = 4;
constexpr int stateBonus = 5;
constexpr int stateServe = 6;
constexpr int stateRelaunch = 7;  // a ball was lost too early
constexpr int stateAgain = 8;  // an extra ball
constexpr int stateTilt = 9;
constexpr int stateAttract = 1;

// Variables of the states, from vars.
constexpr int gameState = 0x8E;
constexpr int leaveTable = 0x8D;
constexpr int musicOn = 0x91;
constexpr int betweenBall = 0x92;
constexpr int newRecord = 0x93;
constexpr int players = 0xD70;
constexpr int ballsUsed = 0xD38;
constexpr int canJoin = 0xD30;  // more players can
constexpr int records = 0xD7A;  // of the players
constexpr int recordSize = 0x16;
constexpr int lastPlayer = 0xE2A;  // those whose scores are shown yet
constexpr int showScores = 0xE34;  // FFh: GAME OVER, 1: a player's score, 0: the rest
constexpr int attractNow = 0xE35;  // 1: the first text, 0: it runs, FFh: the high scores
constexpr int attractFor = 0xE36;
constexpr int safeTime = 0xE42;  // seconds
constexpr int freeze = 0xFC5;
constexpr int highScores = 0xCFC;  // 5 of a name, 3 letters, and a score
constexpr int scoreSize = 10;
constexpr int scoreCount = 5;
// keys
constexpr int keyEscape = 0xE47;
constexpr int keyDelete = 0xE54;
constexpr int keyYes = 0xE5B;
constexpr int keyPause = 0xE5F;
constexpr int keySound = 0xE78;
constexpr int keyStart = 0xE81;  // F1 to F8
constexpr int keyDebug = 0xEC5;
constexpr int keyJoin = 0xEE2;
constexpr int bonusScore = 0x2AD0;  // the end of the bonus times its factor,
constexpr int bonusSum = 0x2AC8;  // and of what the count made of it
constexpr int bonusCount = 0x2926;  // a routine of the table that shows it
constexpr int attractText = 0x292A;
constexpr int serveMusic = 0x292E;
constexpr int namesMusic = 0x2936;
constexpr int recordMusic = 0x293A;
constexpr int tiltMusic = 0x293E;
constexpr int resetTable = 0x2946;  // routines of the table for a new game,
constexpr int resetBall = 0x294A;  // and for each ball
constexpr int timeShown = 0x2A78;

// Variables of the program.
constexpr int keyTyped = 0xA016;  // the last key's code
constexpr int soundOff = 0x9C4E;
constexpr int overlay = 0x2BAD3;
constexpr int pauseFrames = 0x2B6C3;
constexpr int bonusFrames = 0x2C0C3;
constexpr int bonusLeast = 0x2C0C5;
constexpr int scoreShown = 0x2A6E4;
constexpr int scoreFrames = 0x2A6E6;
constexpr int roundLast = 0x2A928;
constexpr int roundsLeft = 0x2A92A;
constexpr int nameFirst = 0x2ADF0;
constexpr int nameLength = 0x2AFE0;
constexpr int nameFrames = 0x2B03E;
constexpr int nameTyped = 0x2B09D;
constexpr int nameKeys = 0x2B0A2;  // the letters of the keys, FFh for others

// Texts, each with its place on the display. Some have digits to fill in.
constexpr int textGameOver = 0x2A92C;
constexpr int textReallyQuit = 0x2A93E;
constexpr int textPlayer = 0x2A95A;
constexpr int textPlayerNo = 0x2A965;
constexpr int textRecord = 0x2A968;
constexpr int textRecordNo = 0x2A970;
constexpr int textRecordName = 0x2A972;
constexpr int textGotA = 0x2B040;
constexpr int textGotANo = 0x2B04F;
constexpr int textHighScore = 0x2B058;
constexpr int textEnter = 0x2B06A;
constexpr int textEnterNo = 0x2B079;
constexpr int textEnterName = 0x2B07C;
constexpr int textName = 0x2B094;
constexpr int textPaused = 0x2B6C5;
constexpr int textAnyButton = 0x2B6DA;
constexpr int textEscape = 0x2B6FC;
constexpr int textDontMove = 0x2BB2B;
constexpr int textTilt = 0x2B761;
constexpr int textExtraBall = 0x2BBB2;
constexpr int textOne = 0x2B38A;  // PLAYER and its number
constexpr int numberOne = 0x2B39A;
constexpr int textMany = 0x2B39C;  // PLAYERS
constexpr int numberMany = 0x2B3AD;
constexpr int textBall = 0x2B3AE;
constexpr int numberBall = 0x2B3BC;

// Routines that draw and play, not ported yet.
constexpr int ballEffect = 0x10080;





constexpr int setGame = 0xB5;  // where the routine for a new game is, on all tables



// From the digits of the combos.
constexpr int comboEach = 0x0C;  // the end of what one is worth, where all begins
constexpr int comboStyle = 0x14;  // the end of that, and the text
constexpr int comboText = comboStyle + 8;

// Stacks grow down from these variables of the program.
constexpr int redrawBottom = 0xF920;
constexpr int raiseBottom = 0xFA24;
constexpr int holesBottom = 0xFA48;

// More of a hole's record, and variables of the holes from vars.
constexpr int holeTimer = 0x04;  // frames until it lets the ball go, or below 0
constexpr int holeX = 0x06;  // where that comes out,
constexpr int holeY = 0x08;
constexpr int holeSpeedX = 0x0A;  // how fast,
constexpr int holeSpeedY = 0x0C;
constexpr int holeLayer = 0x0E;  // and on which layer: 0 the table, 1 the ramps
constexpr int holeSound = 0x10;  // while it waits
constexpr int holeLight = 0x30;  // that blinks then
constexpr int holeNow = 0x2A68;
constexpr int holeOpens = 0x100E8;  // an effect


// The display is 160 by 16 dots, a byte each, with as many rows below that are
// not seen. It has two layers, one for texts and one for pictures, which are
// put together on the way to the screen.
constexpr int displayWidth = 160;
constexpr int displayRows = 32;
constexpr int textLayer = 0x27D00;  // selectors
constexpr int pictureLayer = 0x27D02;
constexpr int noDot = 0xFC;  // of a picture



// How a text lies to its place, whose x counts half dots.
constexpr int alignLeft = 0;
constexpr int alignRight = 1;
constexpr int alignCentre = 2;


// Lists that the variables point to.
constexpr int flippers = 0x28FE;
constexpr int catches = 0x2902;  // places where a flipper stops
constexpr int tilted = 0x2A75;

// A flipper's record.
constexpr int flipperStates = 0x1F7;  // its size
constexpr int flipperKind = 0x01;  // which way it turns and its place
constexpr int flipperX = 0x02;  // the axis
constexpr int flipperY = 0x04;
constexpr int flipperAngle = 0x06;  // at rest, 78h is a full turn
constexpr int flipperRight = 0x0A;  // 0 for the right button
constexpr int flipperReturn = 0x0C;  // speed gained in a step when it falls back,
constexpr int flipperFall = 0x0E;  // the highest,
constexpr int flipperSpeed = 0x10;  // now,
constexpr int flipperTurn = 0x12;  // where it is, times 40h,
constexpr int flipperEnd = 0x14;  // how far it goes,
constexpr int flipperGain = 0x16;  // gained in a step when it is pressed,
constexpr int flipperFast = 0x18;  // and the highest then
constexpr int flipperNow = 0x1A;  // where it is
constexpr int flipperShape = 0x1C;  // the layer it is on
constexpr int flipperImage = 0x28;
constexpr int flipperImages = 0xB0;
constexpr int flipperBox = 0xF2;  // for each place, four words
constexpr int flipperNear = 0x1F6;

// Tables of the program.
constexpr int outline0 = 0x10594;  // the first row of the ball's outline, by its five pixels
constexpr int outline16 = 0x10674;  // and the last
constexpr int outlineMask = 0x12BDC;  // 17 rows
constexpr int outlineAt = 0x168C9;  // where its 44 points are
constexpr int flipperReach = 0x14E4E;  // what to add to a position for a flipper at an angle
constexpr int flipperDist = 0x21981;
constexpr int materials = 0xC33E;
constexpr int soundLayer = 0x100B4;
constexpr int flipperTurns = 0x11CBC;  // for each kind, which eighths of a turn it pushes
constexpr int nextKind = 0xDB;  // from one kind to the next
constexpr int outlineRows = 17;
constexpr int outlineSize = 0x2C;




// ball is a ball's record.
struct Ball {
    port::Game* g;
    uint32_t a;

    uint8_t d8(uint32_t f);
    int16_t s16(uint32_t f);
    uint32_t d32(uint32_t f);
    void p8(uint32_t f, uint8_t v);
    void p16(uint32_t f, int16_t v);
    void p32(uint32_t f, uint32_t v);
    bool moves();
    bool operator==(const Ball&) const = default;
};

// module is that of the table being played.
struct Module {
    port::Game* game_;
    uint32_t base;
    ModuleData* data;

    uint32_t at(uint32_t offset);
    void keepLamps(uint32_t counter, uint32_t lamp);
    void showCount(BonusData d);
    void showTimes(BonusData d);
    void countCombos(uint32_t at, uint16_t n);
    bool operator==(const Module&) const = default;
};

// corridor is the game of table 4: the player stands in a ring of eight
// corridors, in which others come closer, goes on at their own pace, and turns
// to face them.
struct Corridor {
    Module module_;
    uint32_t a;

    void begin();
    void random();
    bool step();
    void startFilm(uint32_t film, uint8_t frames, uint32_t sound);
    bool film();
    void turn();
    void pointArrow();
    void visitors();
    uint8_t visitor(uint32_t beside);
    void meet(uint8_t who);
    void look();
    void drawAll();
    void drawVisitor(uint8_t who, int side, int rise);
    bool operator==(const Corridor&) const = default;
};

// dot is a pixel of a ball's picture.
struct Dot {
    uint32_t x;
    uint32_t y;
    uint8_t colour;
    bool operator==(const Dot&) const = default;
};

// choice is the game of table 2: the player picks one of three pieces of
// music, whose colours the table then has.
struct Choice {
    Module module_;
    uint32_t a;

    uint32_t mine();
    uint32_t now();
    void reset();
    void colours(uint32_t n);
    void begin();
    bool step();
    bool operator==(const Choice&) const = default;
};

// shooting is the game of table 1: bad guys and others come up in four places,
// and the player shoots at one of them all the time.
struct Shooting {
    Module module_;
    uint32_t a;

    void begin();
    void empty(uint32_t place);
    bool step();
    void place(uint32_t i);
    bool operator==(const Shooting&) const = default;
};

// Game is the program's memory with the routines on it.
struct Game {
    CPU* c;
    Slice<uint8_t> mem;
    Array<Slice<Dot>, 4> ballDots;
    bool Paused;
    bool Asking;
    std::function<void()> AtRest;

    void balls(std::function<void(int, Ball)> f);
    void moveBalls();
    void step();
    void bringBack(Ball b);
    int16_t perFrame(int16_t speed);
    void toPlunger(Ball b);
    void toLayer(Ball b, bool ramps);
    int32_t sin(int16_t angle);
    int32_t cos(int16_t angle);
    void bounce(Ball b);
    std::tuple<int16_t, int16_t> reflect(Ball b, int16_t in, int16_t along);
    std::tuple<uint32_t, bool> hitRecord(uint32_t list, uint8_t n);
    void hitPay(uint32_t rec);
    void hitBumper(uint8_t n);
    void hitSling(uint8_t n);
    void keep(std::function<void()> f);
    void controls();
    void moveFlipper(uint32_t f);
    void flipperSounds();
    void restFlippers();
    void runDisplay();
    void endProgram();
    void idleDisplay();
    bool displayStep(uint32_t program);
    void displayColours(uint32_t from);
    void showNews(uint32_t program);
    void startAnimation(uint32_t a, uint32_t place);
    void rewind(uint32_t a);
    void animate();
    bool lastPicture(uint32_t a);
    bool nextPicture(uint32_t a);
    void music(uint32_t record);
    void showLayers();
    void keepDisplay();
    void restoreDisplay();
    void copyLayer(uint32_t from, uint32_t to);
    std::vector<Routine> displayRoutines();
    void screen(uint32_t plane);
    void put(uint32_t at, uint8_t colour);
    void scroll();
    void scrollShow();
    void scrollTo(uint16_t top);
    void waitFrame();
    Slice<Dot> ballPicture();
    void drawBalls();
    void drawBall(Ball b);
    void eraseBall(Ball b);
    void cover(Ball b, uint8_t value);
    void uncover(Ball b);
    void setCover(Ball b, uint8_t value);
    void drawFlippers();
    void flipper(uint32_t f, int16_t turn, bool erase);
    void clearBelow();
    std::vector<Routine> drawRoutines();
    std::tuple<uint16_t, uint16_t, uint16_t> outline(uint32_t angle);
    Slice<uint32_t> angles(uint32_t f);
    bool eachFlipper(std::function<bool(uint32_t)> do_);
    bool loadFlippers();
    bool boundFlipper(uint32_t f);
    bool makeFlipper(uint32_t f);
    Slice<Array<uint8_t, 64>> flipperDots(uint32_t angle);
    uint32_t makePicture(uint32_t f, uint32_t angle, uint32_t at, Slice<Array<uint8_t, 64>> dots);
    uint32_t makeShape(uint32_t f, uint32_t angle, uint32_t at, Slice<Array<uint8_t, 64>> dots);
    Slice<uint8_t> gamePicture(uint32_t n);
    void putPicture(Slice<uint8_t> dots, int x, int y, int w, int h, bool clear);
    bool held(uint32_t key, uint32_t wait, bool may);
    uint16_t frames(uint16_t seconds);
    void set(uint32_t a, uint8_t bits);
    void off(uint32_t a, uint8_t bits);
    bool lampless(uint32_t goal);
    void darkenGoal(uint32_t goal);
    void open(uint32_t goal, uint16_t frames);
    void announce(uint32_t goal);
    void openGoals();
    void reach(uint32_t goal);
    int16_t player();
    void raise(uint32_t c);
    std::tuple<uint32_t, uint32_t> count(uint32_t goal, uint32_t c);
    uint32_t countUp(uint32_t goal, uint32_t c);
    std::tuple<uint32_t, uint32_t> nextStep(uint32_t used, uint32_t c);
    void resetCounter(uint32_t c);
    void resetAmount(uint32_t c);
    void setCount(uint32_t c, uint16_t n);
    void showCount(uint32_t c);
    void giveEach(uint32_t c, uint16_t most);
    void pickOne(uint32_t list);
    void slides();
    void freePicks(uint32_t list);
    void hit(Ball b, Ball o);
    void blink(uint32_t lamp, uint16_t frames);
    void blinkLamps();
    bool light(uint32_t lamp);
    void blinkGroups();
    void signal(uint32_t lamp);
    void darken(uint32_t lamp);
    uint8_t playerMask();
    void switchLamp(uint32_t lamp, bool lit);
    void lamps();
    void blinkGroup(uint32_t group);
    void moveLamps();
    void service(uint8_t n, uint8_t function);
    std::tuple<uint32_t, bool> load(uint32_t name, uint32_t to);
    bool allocate(uint32_t to, uint32_t size);
    void free(uint16_t selector);
    uint32_t offset(uint16_t selector);
    void clearLists();
    void keepSelector(uint16_t s);
    void keepBlock(uint32_t address);
    void freeLists();
    void playTable(uint8_t table);
    bool loadTable(uint8_t table);
    void freeTable();
    void takeKeyboard();
    void releaseKeyboard();
    void setKeyboard(uint16_t selector, uint32_t address);
    bool loadDisplay();
    bool expandFont(uint32_t file, uint32_t size, uint32_t sheet);
    bool loadModule();
    std::tuple<uint32_t, bool> loadPart(uint32_t name, bool two);
    void takeOptions();
    Slice<uint8_t> scores();
    void takeScores();
    void saveScores();
    void limitBalls();
    void setBalls();
    void setFlippers();
    bool loadPictures();
    void tableLoop();
    void drawLamps();
    void lampPicture(uint32_t no);
    void drawPicture(uint32_t no, uint32_t x, uint32_t y);
    void setTarget(uint32_t a, uint8_t lit);
    void drawTargets();
    void setDrop(uint32_t t, uint8_t down);
    void drawDropTargets();
    void shapeDrop(uint32_t t, bool down);
    std::vector<Routine> Routines();
    uint32_t vars();
    void zones();
    bool zonesOf(Ball b);
    void leaveLane(Ball b);
    void enterLane(Ball b, uint32_t r);
    void passLane(uint32_t r);
    void lightFor(uint32_t lamp, uint32_t points, uint32_t more);
    void enterTable(Ball b, uint32_t r);
    void enterHole(Ball b, uint32_t r);
    void triggers();
    void hitTarget(uint32_t t, int16_t no);
    void dropTarget(uint32_t t);
    void throwBall(Ball b, uint32_t t);
    void countDown();
    void waitTimers();
    void addDecimal(uint32_t to, uint32_t from);
    bool subDecimal(uint32_t to, uint32_t from);
    uint32_t record();
    void addScore(uint32_t end);
    void addPoints(uint32_t end);
    void show(uint32_t script);
    void showAny(uint32_t script);
    void effect(uint32_t a);
    void register_(uint16_t port, uint8_t index, uint8_t value);
    void registers(uint16_t port, Slice<Array<uint8_t, 2>> of);
    void change(uint16_t port, uint8_t index, uint8_t keep, uint8_t value);
    void attribute(uint8_t index, uint8_t value);
    void setMode();
    void setModeX();
    void set350Lines();
    void unlock();
    void setSVGA(uint8_t columns);
    void splitScreen(uint16_t line);
    void setStart(uint16_t at);
    void measureRefresh();
    void setColours(uint16_t of);
    void fadeIn();
    void fadeOut();
    bool drawTable();
    void countFrame();
    void moveScreen();
    void scripts();
    void mode();
    void videoGame();
    bool command(uint32_t s);
    void startMode(uint32_t s);
    void holeEvent(uint32_t hole, uint8_t shut, uint32_t target);
    void freeBall(uint32_t hole);
    void addBalls(uint16_t want);
    void launch();
    void resetBalls();
    void each(uint32_t list, std::function<void(uint32_t)> f);
    void resetLamps(bool newGame);
    void resetGoals(bool newGame);
    void resetScripts();
    void resetCounters(bool newGame);
    void resetDisplay();
    void resetTargets(bool newGame);
    std::vector<Routine> setupRoutines();
    void paused(std::function<void()> f);
    void setModuleVolume(uint16_t v);
    void playModule(uint32_t function, uint16_t order, uint16_t slot);
    bool voiceFree(uint16_t rank);
    void sound(uint32_t a);
    void moduleSound(uint32_t a);
    uint32_t startTrack(uint32_t track);
    void playTrack(uint32_t track);
    void cdMusic(uint8_t volume);
    void countTrack();
    void musicFrame();
    void startDriver();
    void callback(uint32_t function, uint32_t routine);
    void startMusic();
    void stopDriver();
    void stopMusic();
    void goOnMusic();
    std::vector<Routine> soundRoutines();
    void setState(uint16_t s);
    bool pressed(uint32_t key);
    void tableFrame();
    void blinkAll();
    void rules();
    void setup();
    void serve();
    uint16_t startKey();
    void join();
    void play();
    void saveLamp();
    void tilt();
    bool lostAll();
    void lost();
    void endBall();
    void lostFrame();
    uint32_t next(uint32_t list, uint32_t at);
    bool displayBusy();
    void relaunch();
    void again();
    void pause();
    bool quit(std::function<void()> scroll);
    void bonus();
    void newBonus();
    void countBonus();
    void playerScore(uint16_t player, uint32_t score);
    void showBonus(uint32_t time);
    void attract();
    void lastScores();
    void showRecords();
    void names();
    void newScore(uint32_t e, int below, uint16_t high, uint32_t low);
    void typeName();
    void nameWait(uint16_t frames);
    void targets();
    void redrawTarget();
    void targetLights();
    void holes();
    uint32_t holeOut(uint32_t h);
    Ball holeBall(uint32_t h);
    void throwOut(Ball b, uint32_t h);
    void raiseBanks();
    void redraw(uint32_t t);
    uint32_t layer(uint32_t selector);
    void clearLayer(uint32_t selector, uint8_t dot);
    void clearTexts();
    void clearPictures();
    void clearDisplay();
    std::tuple<uint32_t, bool> width(Font* f, uint8_t ch);
    uint32_t space(Font* f);
    uint32_t draw(Font* f, uint8_t ch, uint32_t at, bool left);
    TextStyle style(uint32_t a);
    void write(TextStyle s, Slice<uint8_t> text);
    void print(uint32_t a);
    void writeNumber(TextStyle s, Slice<uint8_t> digits);
    void writeDecimal(TextStyle s, uint32_t end);
    void writeRecord(TextStyle s, uint32_t end);
    void writeBytes(TextStyle s, uint32_t end, Slice<uint32_t> from);
    void writeCount(TextStyle s, uint16_t n);
    void writeScore();
    TextStyle scoreStyle(TextStyle s);
    void number(uint32_t end, uint16_t n);
    std::vector<Routine> textRoutines();
    bool touch(Ball b);
    uint8_t surface(Ball b, int16_t x, int16_t y);
    void stopFlipper(Ball b, int16_t x, int16_t y, uint16_t angle);
    void land(Ball b, uint8_t surface, int16_t x, int16_t y);
    void push(Ball b, uint32_t f, int16_t x, int16_t y);
    std::tuple<Array<uint32_t, 17>, bool> pixels(Ball b);

#include "game_extra.h"
};

// Routine is one that replaces its translation.
struct Routine {
    uint32_t Addr;
    Slice<uint8_t> Name;
    std::function<void()> Run;
    std::function<bool(CPU*)> Flag;
    bool Waits;
};

// videoMode is what the original has a routine for (9743h, 97A4h, 9822h, 96E7h).
struct VideoMode {
    uint16_t split;
    uint16_t above;
    uint16_t most;
    uint32_t timer;
    uint32_t left;
    uint8_t columns;
    bool operator==(const VideoMode&) const = default;
};

// bonusData is where a table has what its count shows.
struct BonusData {
    uint32_t music;
    uint32_t flash;
    uint32_t bonus;
    uint32_t times;
    bool half;
    uint32_t digits;
    uint32_t combos;
    uint32_t total;
    uint32_t none;
    bool operator==(const BonusData&) const = default;
};

struct ModuleData {
    BonusData count;
    uint32_t setBall;
    uint32_t begin;
    uint32_t step;
    std::function<void(Module)> newGame;
    std::function<void(Module)> newBall;
    std::function<VideoGame(Module)> video;
};

// font is one of the letters' pictures, all on one sheet. The two largest
// come in two cuts of different height.
struct Font {
    uint32_t glyphs;
    uint32_t places;
    uint32_t widths;
    uint32_t sheet;
    uint32_t pitch;
    uint32_t height;
    bool operator==(const Font&) const = default;
};

// textStyle is what a text begins with.
struct TextStyle {
    uint16_t x;
    uint16_t y;
    uint16_t font;
    uint16_t align;
    bool operator==(const TextStyle&) const = default;
};

// point is a pixel of the ball's outline: its place in the row's mask, its
// angle and its number around the outline.
struct Point {
    int row;
    uint32_t mask;
    uint16_t angle;
    uint8_t no;
    bool operator==(const Point&) const = default;
};

uint32_t index(uint32_t a, int i, int size);
uint32_t cdFrame(uint32_t place);
int16_t abs(int16_t v);

extern Array<uint16_t, 27> commandSizes;
extern Array<uint32_t, 8> tableDigits;
extern Array<uint32_t, 6> decimalBytes;
extern Array<VideoMode, 4> videoModes;
extern Array<uint16_t, 32> commandSize;
extern go::Map<uint32_t, ModuleData*> modules;
extern Array<Font, 6> fonts;
extern Array<Point, 34> outline;

}  // namespace port
