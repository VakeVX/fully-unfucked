// SPDX-License-Identifier: GPL-3.0-or-later
// A stand-in for ViceHook.dll, for test_plugin.cpp: the exports FullyUnfucked.asi looks up, with the names, the signatures
// and the answers of the real ones. No code of theirs is in it. One build for each kind of hook:
//   HOOK_MODERN   ViceHook 0.30      HOOK_NOHINT  ViceHook 0.10.0, without the hint box
//   HOOK_VISE     the one of VISE    HOOK_TOOOLD  ViceHook 0.9.1, without the exports for the story
#include "fake_hook.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

#define API extern "C" __declspec(dllexport)

namespace {
FakeHook g{};
std::mutex g_lock;  // the mod registers from a thread of its own
struct Script { HMODULE module; void (*main)(); void* fiber; uint64_t wakeAt; bool dead; };
std::vector<Script*> g_scripts;
void* g_tickFiber;
Script* g_current;
uint64_t g_id, g_args[8], g_ret[16];
int g_argc;
bool g_leaving;

void __stdcall fiberMain(void* p) {
    static_cast<Script*>(p)->main();
    for (;;) SwitchToFiber(g_tickFiber);
}
void tick() {
    if (!g_tickFiber) g_tickFiber = ConvertThreadToFiber(nullptr);
    g.now += 16;
    if (g_leaving) g.spare = g.stuck, g_leaving = false;
    if (g.autosaveWaits && g.now >= g.holdUntil) g.autosaveWaits = false, g.autosaves++;
    std::vector<Script*> run;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        run = g_scripts;
    }
    for (Script* s : run) {
        if (s->dead || g.now < s->wakeAt) continue;
        if (!s->fiber) s->fiber = CreateFiber(0, fiberMain, s);
        g_current = s;
        SwitchToFiber(s->fiber);
        g_current = nullptr;
    }
}
bool* content() {  // by the 16 bytes of its id, as the game's own two calls take it
    if (g_args[0] == 0x11D90A8AE6DD51CCull && g_args[1] == 0x8420C201A14B75ABull) return &g.spareContent;
    if (g_args[0] == 0x4E92D1F278CA89A6ull && g_args[1] == 0xAA18D338CBE4A8AEull) return &g.realContent;
    return nullptr;
}
}  // namespace

void askAutosave() { g.now < g.holdUntil ? void(g.autosaveWaits = true) : void(g.autosaves++); }

API void fakeApi(FakeApi* a) { *a = {[] { return &g; }, tick, askAutosave}; }

API void scriptRegister(HMODULE module, void (*main)()) {
    std::lock_guard<std::mutex> lock(g_lock);
    g_scripts.push_back(new Script{module, main, nullptr, 0, false}), g.scripts++;
}
API void scriptUnregister(HMODULE module) {
    std::lock_guard<std::mutex> lock(g_lock);
    for (Script* s : g_scripts)
        if (s->module == module && !s->dead) s->dead = true, g.scripts--;
}
API void scriptWait(DWORD ms) { g_current->wakeAt = g.now + ms, SwitchToFiber(g_tickFiber); }
API void showNotification(const char* text) { snprintf(g.note, sizeof g.note, "%s", text), g.notes++; }
API void nativeInit(uint64_t id) { g_id = id, g_argc = 0; }
API void nativePush64(uint64_t cell) { if (g_argc < 8) g_args[g_argc++] = cell; }
API uint64_t* nativeCall() {
    memset(g_ret, 0, sizeof g_ret);
    if (g_id == 0x0430B50DC8065BD9ull) g_ret[0] = g.visible;
    if (g_id == 0x4EF42D5028285F5Full && g_argc == 2 && content()) g_ret[0] = *content();
    if (g_id == 0x7467DC6EF5A16C74ull && g_argc == 3 && content()) *content() = g_args[2] != 0;
    if (g_id == 0xF7049FB4CE6EA969ull) g.listLine = g_args[0], g.listBit = g_args[1];
    return g_ret;
}
API uint32_t getHookVersion() {
#if defined(HOOK_NOHINT)
    return 0x000A00;
#elif defined(HOOK_TOOOLD)
    return 0x000901;
#else
    return 0x001E00;
#endif
}
API int getHookBuild(char* out, int cap) { return snprintf(out, static_cast<size_t>(cap), "stand-in"); }
API uint32_t holdGameSaves(DWORD ms) {
    if (g.noHold) return 0xFFFFFFFFu;
    return g.holdUntil = ms ? g.now + ms : 0, g.autosaveWaits ? 4u : 0u;
}
API void dropHeldSaves(uint32_t bits) { if (bits & 4) g.autosaveWaits = false; g.drops++; }
API int flowRun([[maybe_unused]] const char* line, char* out, int cap) {
    const size_t n = static_cast<size_t>(cap);
#ifdef HOOK_VISE
    return snprintf(out, n, "error: story graph runner unavailable in VISE"), 0;
#else
    if (strcmp(line, "post D9573744 0")) return snprintf(out, n, "flow post NODE PORT [KIND]"), 0;
    if (!g.spare) return snprintf(out, n, "node 0xD9573744 is not active: the runner would ignore it"), 0;
    g.leaves++, g_leaving = true;
    return snprintf(out, n, "runner 0x1  state 0x2  active nodes 902\nposted {node 0xD9573744, kind 0, port 0x0}: applies on "
                    "the runner's next tick"), 1;
#endif
}
#ifndef HOOK_TOOOLD
API int getFlowActiveNodes(uint32_t* out, int cap) {
    int n = 0;
    for (uint32_t i = 1; i <= 900 && n < cap; i++) out[n++] = i;
    if (g.spare) out[n++] = 0xD9573744;
    if (g.real) out[n++] = 0xBF3459D5;
    return n;
}
#endif
#if !defined(HOOK_NOHINT) && !defined(HOOK_TOOOLD)
API int hudHint(const char* title, const char* body, float seconds) {
    if (!body || !*body || strlen(body) > 255 || !(seconds > 0) || seconds > 60) return 0;
    snprintf(g.title, sizeof g.title, "%s", title), snprintf(g.hint, sizeof g.hint, "%s", body);
    g.hintSeconds = seconds;
    return ++g.hints;
}
#endif

BOOL WINAPI DllMain(HINSTANCE, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) g.now = 1000000, g.visible = true;
    return TRUE;
}
