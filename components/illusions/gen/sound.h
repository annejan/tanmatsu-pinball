// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/sound of pinball-illusions-native 66ea378. Do not change it here.

#pragma once

#include "sound_extra.h"

namespace sound {

struct Source;
struct Voice;
struct Position;
struct Driver;
struct Cell;
struct Sample;
struct Module;
struct Heard;

using Handler = int;

struct OfPhaseSpeedDepthOn {
    uint8_t phase;
    int speed;
    int depth;
    bool on;
};



constexpr int Rate = 44100;
// tick is the length of a player tick, 1/50 s.
constexpr int tick = Rate / 50;
// clock is the PAL Amiga's, which gives a period its frequency.
constexpr int clock = 3546895;
constexpr int maxVolume = 64 << 8;


// What a voice does on the ticks between rows.
constexpr Handler idle = 0;
constexpr Handler arpeggio = 1;
constexpr Handler slide = 2;
constexpr Handler vibrato = 3;
constexpr Handler vibratoVolume = 4;
constexpr Handler volumeSlide = 5;
constexpr Handler retrigger = 6;
constexpr Handler cut = 7;
constexpr Handler delay = 8;










// notes is how many notes ProTracker's period table holds per finetune.
constexpr int notes = 36;




// source is the part of a voice that an effect replaces and gives back.
struct Source {
    Slice<int8_t> pcm;
    int start;
    int end;
    uint64_t pos;
    uint64_t step;
};

struct Voice {
    Source source_;
    bool effect;
    Handler do_;
    int volume;
    int fine;
    int note;
    int period;
    int offset;
    Array<uint64_t, 2> arp;
    int speed;
    int target;
    int change;
    OfPhaseSpeedDepthOn vibrato;
    uint8_t every;
    uint8_t count;
    int loop;
    int loops;

    void slide();
    void slideVolume();
    void wave();
    void between();
};

struct Position {
    int slot;
    int order;
    int row;
    uint8_t speed;
    bool operator==(const Position&) const = default;
};

// heard is what a voice played last. The voice jumps where it does not go on
// from there.
struct Heard {
    int8_t* pcm;
    uint64_t pos;
    int volume;
    bool effect;
    bool sounds;
    bool operator==(const Heard&) const = default;
};

// Driver is the sound driver. Its methods are the driver's functions.
struct Driver {
    Array<Module*, 2> modules;
    Array<Voice, 4> voices;
    Source saved;
    sound::Position at;
    sound::Position back;
    bool started;
    bool paused;
    bool halted;
    int volume;
    std::function<bool(bool)> Silent;
    bool jingle;
    bool ending;
    bool ended;
    uint8_t tick;
    int left;
    int brk;
    int jumpRow;
    uint8_t delayRows;
    Array<Heard, 4> heard;
    Array<Array<Smooth, 2>, 4> smooth;

    void Start();
    void Stop();
    void Pause();
    void SetVolume(int v);
    bool Busy(int n);
    bool Halted();
    bool Ended();
    Module* module(int slot);
    void Play(int slot, int order);
    void Jingle(int slot, int order);
    void play(Module* m, int slot, int order);
    void silence();
    Voice* take(int n);
    void Sample(int n, int slot, int sample, int note, int volume);
    void Raw(int n, Slice<uint8_t> pcm, int note, int volume);
    void cell(Voice* v, Module* m, Cell c);
    void jump(int order);
    void extended(Voice* v, int effect, int p);
    void nextTick();
    void nextRow();
    int musicVolume();
    std::tuple<int, bool> next(Voice* v);
    bool InJingle();
    int Volume();
    std::tuple<int, int> tone(int k, int volume, bool on);
    bool quiet();
};

// cell is one note of a pattern: note counts from 1 in the period table.
struct Cell {
    uint8_t note;
    uint8_t sample;
    uint8_t effect;
    uint8_t param;
    bool operator==(const Cell&) const = default;
};

struct Sample {
    Slice<int8_t> pcm;
    int volume;
    int fine;
    int start;
    int end;
};

struct Module {
    Array<uint8_t, 128> orders;
    int length;
    int restart;
    Slice<Cell> cells;
    Array<sound::Sample, 31> samples;
};

uint64_t step(int period);
int periodAt(int i);
int16_t clip(int v);

extern Array<int, 32> sine;
extern Array<uint16_t, 576> periods;

}  // namespace sound
