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
typedef void (*KeyHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
std::vector<KeyHandler> g_keys;
void* g_tickFiber;
Script* g_current;
uint64_t g_id, g_args[8], g_ret[16], g_goneAt;
int g_argc;
[[maybe_unused]] constexpr uint32_t kPassed = 0xD9573744, kOther = 0xBF3459D5;
[[maybe_unused]] constexpr uint64_t kVisePass = 0x5649534553544F09ull, kViseStatus = 0x5649534553544F03ull;
[[maybe_unused]] uint32_t g_viseNode;
[[maybe_unused]] int g_viseStatus;

void __stdcall fiberMain(void* p) {
    static_cast<Script*>(p)->main();
    for (;;) SwitchToFiber(g_tickFiber);
}
void tick() {
    if (!g_tickFiber) g_tickFiber = ConvertThreadToFiber(nullptr);
    g.now += 16, g.ticks++;
    if (g_goneAt && g.now >= g_goneAt) g.broken = false, g_goneAt = 0;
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
    if (g.autosaveWaits && g.now >= g.holdUntil) g.autosaveWaits = false, g.autosaves++;
}
void key(DWORD vk, BOOL wasDown, BOOL isUp) {
    for (KeyHandler h : g_keys) h(vk, 1, 0, TRUE, FALSE, wasDown, isUp);
}
void askAutosave() { g.now < g.holdUntil ? void(g.autosaveWaits = true) : void(g.autosaves++); }
}  // namespace

API void fakeApi(FakeApi* a) { *a = {[] { return &g; }, tick, key, askAutosave}; }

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
API void keyboardHandlerRegister(KeyHandler h) { g_keys.push_back(h), g.keyHandlers++; }
API void keyboardHandlerUnregister(KeyHandler h) {
    for (size_t i = 0; i < g_keys.size(); i++)
        if (g_keys[i] == h) g_keys.erase(g_keys.begin() + static_cast<ptrdiff_t>(i)), g.keyHandlers--;
}
API void showNotification(const char* text) { snprintf(g.note, sizeof g.note, "%s", text), g.notes++, g.noteAt = g.now; }
API void nativeInit(uint64_t id) { g_id = id, g_argc = 0; }
API void nativePush64(uint64_t cell) { if (g_argc < 8) g_args[g_argc++] = cell; }
API uint64_t* nativeCall() {
    memset(g_ret, 0, sizeof g_ret);
    if (g_id == 0x0430B50DC8065BD9ull) g_ret[0] = g.visible;
    if (g_id == 0xF7049FB4CE6EA969ull) g.listContent = g_args[0], g.listBit = g_args[1];
#ifdef HOOK_VISE
    if (g_id == kVisePass && g_argc == 2 && !g.mission && g.answer != PassTryAgain) {
        g_viseNode = static_cast<uint32_t>(g_args[0]), g.passes++;
        g_viseStatus = g.answer == PassGood ? 3 : g.answer == PassFaulted ? 6 : 4;
        if (g.answer == PassGood) g_goneAt = g.now + 500;
        g_ret[0] = 1;
    }
    if (g_id == kViseStatus) g_ret[0] = g_viseNode, g_ret[1] = static_cast<uint64_t>(g_viseStatus);
#endif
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
API int autosaveRunning() { return 0; }
API uint32_t holdGameSaves(DWORD ms) {
    if (!g.holdWorks) return g.holds++, 0xFFFFFFFFu;
    g.holds++, g.holdUntil = ms ? g.now + ms : 0;
    return g.autosaveWaits ? 4u : 0u;
}
API void dropHeldSaves(uint32_t bits) { if (bits & 4) g.autosaveWaits = false; g.drops++; }
API BOOL nativeExists([[maybe_unused]] uint64_t id) {
#ifdef HOOK_VISE
    if (id == kVisePass || id == kViseStatus) return TRUE;
#endif
    return FALSE;
}
API int flowRun([[maybe_unused]] const char* line, char* out, int cap) {
    const size_t n = static_cast<size_t>(cap);
#ifdef HOOK_VISE
    return snprintf(out, n, "error: story graph runner unavailable in VISE"), 0;
#else
    if (strcmp(line, "pass D9573744")) return snprintf(out, n, "flow pass NODE [CODE]"), 0;
    const char* head = "runner 00000001  state 00000002  active nodes 902\n";
    if (g.mission || g.answer == PassPaused)
        return snprintf(out, n, "%sthe runner is paused (a mission is probably in progress): refused, nothing done", head), 0;
    if (g.answer == PassTryAgain)
        return snprintf(out, n, "%sthe current script thread doesn't run the story program; try again", head), 0;
    if (g.answer == PassBusy)
        return snprintf(out, n, "%sthe flow controller is busy (a jump is running): refused", head), 0;
    g.passes++;
    if (g.answer == PassFaulted)
        return snprintf(out, n, "%s faulted C0000005: how far it got is unknown; check with flow guid / flow active (no extras "
                        "sent)", head), 0;
    g_goneAt = g.now + 500;
    return snprintf(out, n, "%scalling the result handler 0x14823C with code 0 (port 362E5B2F)\nthe handler returned. By its "
                    "code it switched the content off\nnot sent: Discovery bit and stats-bus messages (the content name hash "
                    "is unknown)", head), 0;
#endif
}

#ifndef HOOK_TOOOLD
struct VhFlow { BOOL running, ticking, busy; int activeNodes; };
API BOOL getFlowState(VhFlow* out) {
    *out = {TRUE, !g.mission, FALSE, 902};
    return g.readable;
}
API int getFlowActiveNodes(uint32_t* out, int cap) {
    if (!g.readable) return -1;
    int n = 0;
    for (uint32_t i = 1; i <= 900 && n < cap; i++) out[n++] = i;
    if (g.broken && n + 2 <= cap) out[n++] = kPassed, out[n++] = kOther;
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
API void hudHintClear(int id) { if (id == g.hints) g.hint[0] = 0, g.hintsClosed++; }
API int hudMessageStatus(int id) { return id == g.hints && g.hint[0] ? g.hintStatus : 6; }
#endif

BOOL WINAPI DllMain(HINSTANCE, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH)
        g.now = 1000000, g.visible = g.readable = g.holdWorks = true, g.hintStatus = 4;
    return TRUE;
}
