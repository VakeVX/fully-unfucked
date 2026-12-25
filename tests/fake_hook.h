// SPDX-License-Identifier: GPL-3.0-or-later
// What test_plugin.cpp and the stand-in ViceHook.dll (fake_hook.cpp) share. Plain data: each has a C runtime of its own.
#pragma once
#include <windows.h>

#include <cstdint>

struct FakeHook {
    uint64_t now;
    bool visible, spare, real;           // the game, set by the test. The two missions: node and content together
    bool spareContent, realContent;
    bool stuck;                          // the spare's node doesn't go
    bool noHold;                         // this hook can't hold the game's saves
    uint64_t holdUntil;                  // the game's autosave
    bool autosaveWaits;
    int autosaves, drops;
    int scripts, leaves, hints, notes;   // what the mod did
    char title[256], hint[256], note[512];
    float hintSeconds;
    uint64_t listLine, listBit;
};

struct FakeApi {
    FakeHook* (*state)();
    void (*tick)();         // one frame of 16 ms
    void (*askAutosave)();  // a game script asks for one
};
