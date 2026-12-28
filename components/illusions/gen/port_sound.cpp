// SPDX-FileCopyrightText: 2026 voobrazimoe
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Made by tools/go2cpp from internal/port of pinball-illusions-native 66ea378. Do not change it here.

#include "port.h"

namespace port {

// paused does what the driver must not disturb.
void Game::paused(std::function<void()> f) {
    Game* const g = this;
    g->driver(drvPause);
    f();
    g->driver(drvPause);
}

void Game::setModuleVolume(uint16_t v) {
    Game* const g = this;
    g->p16(moduleVolume, v);
    g->c->SetBX(v);
    g->driver(drvVolume);
}

// playModule starts one at a place in it, as the main music or as a jingle.
void Game::playModule(uint32_t function, uint16_t order, uint16_t slot) {
    Game* const g = this;
    g->c->SetBX(order);
    g->c->SetCX(slot);
    g->driver(function);
}

// voiceFree tells whether an effect of this rank may play (9F5Ch). The
// original takes over the rank even if it may not.
bool Game::voiceFree(uint16_t rank) {
    Game* const g = this;
    g->c->SetDL(effectVoice);
    g->driver(drvBusy);
    bool free = (g->c->EAX == 0) || (rank >= g->d16(soundRank));
    g->p16(soundRank, rank);
    return free;
}

// sound plays the effect that the record at a describes (9F2Ch).
void Game::sound(uint32_t a) {
    Game* const g = this;
    g->p32(regA0, a);
    if (!g->voiceFree(g->d16(a + soundPriority))) {
        return;
    }
    CPU* c = g->c;
    c->SetFS(c->DS);
    c->SetDL(effectVoice);
    c->ESI = g->d32(a + soundData);
    c->ECX = uint32_t(g->d16(a + soundSize));
    c->SetBL(g->d8(a + soundNote));
    c->SetBH(g->d8(a + soundVolume));
    g->driver(drvRaw);
}

// moduleSound plays a sample of a module (9F88h).
void Game::moduleSound(uint32_t a) {
    Game* const g = this;
    g->p32(regA0, a);
    if (!g->voiceFree(g->d16(a + soundPriority))) {
        return;
    }
    CPU* c = g->c;
    c->SetDL(effectVoice);
    c->SetCL(g->d8(a + soundSample));
    c->SetCH(g->d8(a + soundSlot));
    c->SetBL(g->d8(a + soundNote));
    c->SetBH(g->d8(a + soundVolume));
    g->driver(drvSample);
}

// cdFrame counts the CD's frames to a place (35E65h).
uint32_t cdFrame(uint32_t place) {
    return ((((place >> 16) * 60) + ((place >> 8) & 0xFF)) * framesSecond) + (place & 0xFF);
}

// startTrack plays one of the CD, and gives its length in the CD's frames
// (35DDCh).
uint32_t Game::startTrack(uint32_t track) {
    Game* const g = this;
    constexpr int noEnd = 0x32200;
    uint32_t from = g->d32(uint32_t(cdTracks + uint32_t(4 * track)));
    uint32_t to = g->d32(uint32_t(cdTracks + uint32_t(4 * track)) + 4);
    uint32_t count = cdFrame(noEnd);
    if (int32_t(to) >= 0) {
        count = cdFrame(to) - cdFrame(from);
    }
    g->p32(cdPlayFrom, from);
    g->p32(cdPlayCount, count);
    g->askCD(cdPlay);
    return count;
}

// playTrack plays one for a table and sets when it ends (9D83h).
void Game::playTrack(uint32_t track) {
    Game* const g = this;
    g->p32(trackNow, track);
    g->askCD(cdStop);
    uint32_t count = g->startTrack(track);
    if (uint8_t(g->d8(g->vars() + musicLevel) & endsAlone) != 0) {
        g->p32(trackFrames, uint32_t((uint64_t(count) * uint64_t(g->d16(refresh))) / framesSecond));
    }
}

void Game::cdMusic(uint8_t volume) {
    Game* const g = this;
    g->p8(cdVolume, volume);
    g->setCDVolume(volume);
}

// countTrack waits for the end of a track, which then starts again or is
// followed by the module (9CEAh).
void Game::countTrack() {
    Game* const g = this;
    uint32_t left = g->d32(trackFrames) - 1;
    g->p32(trackFrames, left);
    if (left != 0) {
    } else if (g->d8(musicPaused) == 0xFF) {
        g->p32(trackFrames, 1);
    } else if (g->d16(nextModule) == 0) {
        g->paused([&]() {
            g->askCD(cdStop);
            g->playTrack(g->d32(trackNow));
        });
    } else {
        g->p8(trackPlays, 0);
        g->paused([&]() {
            g->cdMusic(0);
            uint16_t order = g->d16(nextModule);
            g->p16(nextModule, 0);
            g->playModule(drvPlay, order, g->d16(nextModule + 2));
            g->setModuleVolume(moduleFull);
        });
    }
}

// musicFrame starts what music was asked for (298EFh, 9DC7h).
void Game::musicFrame() {
    Game* const g = this;
    constexpr int host = 0x9DC7;
    g->c->Hook(host);
    g->countTrack();
    uint32_t v = g->vars();
    if (g->d8(jingleEnded) == 0xFF) {
        g->p8(jingleEnded, 0);
        g->p8(jinglePlays, 0);
        if (g->d8(trackPlays) == 0xFF) {
            g->p8(v + musicLevel, g->d8((v + musicLevel) + 1));
            g->paused([&]() { g->cdMusic(cdFull); });
            g->setModuleVolume(0);
        }
    }
    uint16_t order = g->d16(v + musicPosition);
    uint16_t slot = g->d16(v + musicRow);
    {
        uint16_t track = g->d16(v + musicTrack);
        if ((track != 0) && (g->d8(jinglePlays) != 0xFF)) {
            g->p8(trackPlays, 0xFF);
            g->paused([&]() {
                g->p16(nextModule, order);
                g->p16(nextModule + 2, slot);
                g->p16(v + musicStart, 0);
                g->p16(v + musicTrack, 0);
                g->playTrack(uint32_t(track));
                g->cdMusic(cdFull);
                g->setModuleVolume(0);
            });
        }
    }
    {
        int16_t start = g->s16(v + musicStart);
        if (start < 0) {
            g->p8(trackPlays, 0);
            g->paused([&]() {
                g->cdMusic(0);
                g->p32(trackFrames, 0xFFFFFFFFu);
            });
            g->playModule(drvPlay, order, slot);
            g->setModuleVolume(moduleFull);
        } else if (start > 0) {
            g->p8(jinglePlays, 0xFF);
            if (uint8_t(g->d8(v + musicLevel) & mutesCD) != 0) {
                g->paused([&]() { g->cdMusic(0); });
            }
            g->setModuleVolume(moduleFull);
            g->playModule(drvJingle, order, slot);
        }
    }
    g->p16(v + musicStart, 0);
    g->driver(drvPoll);
}

// startDriver loads the driver and the table's modules (9AB9h).
void Game::startDriver() {
    Game* const g = this;
    constexpr int name = 0x98A8;
    constexpr int modules = 0x98D5;
    constexpr int second = 0x98E9;
    CPU* c = g->c;
    c->EDX = name;
    g->service(pmaxFiles, driverName);
    g->loadDriver(name, driverFile, driverEntry);
    g->callback(drvEnded, onJingleEnd);
    {
        const auto& s_1 = go::list<uint32_t>({uint32_t(modules), uint32_t(second)});
        for (int n_2i = 0, n_2 = go::len(s_1); n_2i < n_2; n_2i++) {
            int i = n_2i;
            (void)i;
            uint32_t name = s_1[i];
            if ((i == 1) && (g->d8(tableNumber) == oneModule)) {
                break;
            }
            c->SetES(c->DS);
            c->SetBL(uint8_t(i));
            c->EDX = name;
            g->driver(drvLoad);
        }
    }
    g->playModule(drvPlay, 1, 0);
}

void Game::callback(uint32_t function, uint32_t routine) {
    Game* const g = this;
    g->c->SetES(g->c->CS);
    g->c->EDX = routine;
    g->driver(function);
}

// startMusic starts the driver's timer and the table's first music (9B92h).
void Game::startMusic() {
    Game* const g = this;
    constexpr int firstMusic = 0xF470;
    constexpr int moduleTo = 0x9BE5;
    g->callback(drvFrame, onFrame);
    g->c->ECX = g->d32(frameTimer);
    g->callback(drvScreen, onRetrace);
    g->setModuleVolume(0);
    uint32_t first = g->d32(firstMusic);
    g->p8(g->vars() + musicLevel, g->d8(first + 10));
    g->p16(nextModule, 0);
    if (!g->c->Hook(moduleTo)) {
        g->playTrack(uint32_t(g->d16(first + 8)));
    }
    g->p16(soundRank, 0);
    g->p8(musicPaused, 0);
    g->c->ECX = 3;
    g->driver(drvStart);
}

// stopDriver ends all sound (9FB1h).
void Game::stopDriver() {
    Game* const g = this;
    g->paused([&]() { g->askCD(cdStop); });
    g->driver(drvSilent);
    for (uint8_t i = 0; i < uint8_t(2); i++) {
        if ((i == 1) && (g->d8(tableNumber) == oneModule)) {
            break;
        }
        g->c->SetBL(i);
        g->driver(drvUnload);
    }
    g->driver(drvEnd);
    g->c->SetBX(g->d16(driverSelector));
    g->service(pmaxSystem, dropSelector);
}

// stopMusic silences it for a pause, and goOnMusic brings it back (9C6Ch,
// 9CA6h).
void Game::stopMusic() {
    Game* const g = this;
    g->p8(musicPaused, 0xFF);
    g->p16(moduleVolume + 2, g->d16(moduleVolume));
    g->setModuleVolume(0);
    g->p8(cdVolume + 1, g->d8(cdVolume));
    g->paused([&]() { g->setCDVolume(0); });
}

void Game::goOnMusic() {
    Game* const g = this;
    g->p8(musicPaused, 0);
    g->paused([&]() { g->setCDVolume(g->d8(cdVolume + 1)); });
    if (g->d16(moduleVolume + 2) != 0) {
        g->setModuleVolume(moduleFull);
    }
}

// soundRoutines are those of this file, as the original's code calls them.
std::vector<Routine> Game::soundRoutines() {
    Game* const g = this;
    return std::vector<Routine>{Routine{uint32_t(0x09C6C), go::text("stopMusic"), [=]() { return g->stopMusic(); }, {}, {}}, Routine{uint32_t(0x09CA6), go::text("goOnMusic"), [=]() { return g->goOnMusic(); }, {}, {}}, Routine{uint32_t(0x09F2C), go::text("sound"), [=]() { g->sound(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x09F88), go::text("moduleSound"), [=]() { g->moduleSound(g->d32(regA0)); }, {}, {}}, Routine{uint32_t(0x298EF), go::text("musicFrame"), [=]() { return g->musicFrame(); }, {}, {}}};
}

}  // namespace port
