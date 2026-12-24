// SPDX-License-Identifier: GPL-3.0-or-later
// What test_plugin.cpp and the stand-in ViceHook.dll (fake_hook.cpp) share. Plain data: each has a C runtime of its own.
#pragma once
#include <windows.h>

#include <cstdint>

enum PassAnswer { PassGood, PassPaused, PassFaulted, PassBusy, PassTryAgain };

struct FakeHook {
    // The game, set by the test
    uint64_t now;
    bool visible, broken, readable, mission, holdWorks;
    int hintStatus;  // what the game says of a hint: 4 is "on the screen"
    PassAnswer answer;
    // What the mod did
    int scripts, keyHandlers, passes, holds, drops, ticks;
    int hints, hintsClosed, notes;
    char title[256], hint[256], note[512];  // the hint on the screen ("" when closed), the last notification
    float hintSeconds;
    uint64_t noteAt, listContent, listBit;
    // The game's autosave
    int autosaves;
    bool autosaveWaits;
    uint64_t holdUntil;
};

struct FakeApi {
    FakeHook* (*state)();
    void (*tick)();                                      // one frame of 16 ms
    void (*key)(DWORD vk, BOOL wasDown, BOOL isUp);      // goes to the mod's handler, as the hook sends it
    void (*askAutosave)();                               // a game script asks for one
};
