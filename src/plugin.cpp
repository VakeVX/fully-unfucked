// SPDX-License-Identifier: GPL-3.0-or-later
// FullyUnfucked.asi: connects unfuck.h to ViceHook 0.10.0 or newer. It needs nothing else: no menu, no Lua, no other
// file. It writes FullyUnfucked-report.txt beside itself and has no network code.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <cstdio>
#include <initializer_list>

#include "unfuck.h"

#define VERSION "3.0.0"

namespace {

// ViceHook's exports, looked up by name when it's there, so a missing one is a line in the report, not a failed load
struct Hook {
    void (*scriptRegister)(HMODULE, void (*)());
    void (*scriptUnregister)(HMODULE);
    void (*scriptWait)(DWORD);
    void (*nativeInit)(uint64_t);
    void (*nativePush64)(uint64_t);
    uint64_t* (*nativeCall)();
    void (*showNotification)(const char*);
    int (*flowRun)(const char*, char*, int);
    int (*getFlowActiveNodes)(uint32_t*, int);
    uint32_t (*holdGameSaves)(DWORD);
    void (*dropHeldSaves)(uint32_t);
    uint32_t (*getHookVersion)();
    int (*getHookBuild)(char*, int);                  // may be null
    int (*hudHint)(const char*, const char*, float);  // 0.14.0; may be null
} vh;

HMODULE g_self;
HANDLE g_only;  // held by the copy that works
std::atomic<bool> g_registered{false};

void report(const std::string& text) {
    wchar_t p[MAX_PATH];
    std::wstring path(p, GetModuleFileNameW(g_self, p, MAX_PATH));
    FILE* f = _wfopen((path.substr(0, path.find_last_of(L"\\/") + 1) + L"FullyUnfucked-report.txt").c_str(), L"a");
    if (!f) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d  %s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, text.c_str());
    fclose(f);
}

uint64_t* native(uint64_t id, std::initializer_list<uint64_t> args) {
    vh.nativeInit(id);
    for (uint64_t a : args) vh.nativePush64(a);
    return vh.nativeCall();
}

struct RealGame : unfuck::Game {
    void wait(uint32_t ms) override { vh.scriptWait(ms); }
    bool screenVisible() override { return static_cast<uint8_t>(native(0x0430B50DC8065BD9ull, {})[0]) != 0; }  // IS_SCREEN_FADED_IN
    // The two calls the game's own mission nodes make when they start and when they end
    bool isOn(const unfuck::Mission& m) override {
        return static_cast<uint8_t>(native(0x4EF42D5028285F5Full, {m.guid[0], m.guid[1]})[0]) != 0;
    }
    void switchOff(const unfuck::Mission& m) override { native(0x7467DC6EF5A16C74ull, {m.guid[0], m.guid[1], 0}); }
    bool activeNodes(std::vector<uint32_t>& out) override {
        out.resize(4096);
        const int n = vh.getFlowActiveNodes(out.data(), static_cast<int>(out.size()));
        if (n < 0 || n > static_cast<int>(out.size())) return out.clear(), false;
        return out.resize(static_cast<size_t>(n)), true;
    }
    std::string leave(uint32_t node) override {
        static char out[8192];
        char line[32];
        snprintf(line, sizeof line, "post %08X 0", node);  // output 0 is none: no other node hears of it
        out[0] = 0;
        vh.flowRun(line, out, sizeof out);
        return out;
    }
    bool holdSaves(uint32_t ms) override { return vh.holdGameSaves(ms) != 0xFFFFFFFFu; }
    void dropSaves() override { vh.dropHeldSaves(7); }  // all three kinds
    void tickOff(uint32_t line) override { native(0xF7049FB4CE6EA969ull, {line, 7}); }
    // The game's own hint box. ViceHook before 0.14.0 has only a notification, which goes after 4.5 seconds
    void say(const std::string& text) override {
        if (vh.hudHint && vh.hudHint("Fully Unfucked", text.c_str(), 20)) return;
        for (int i = 0; i < 4; i++) vh.showNotification(("Fully Unfucked: " + text).c_str()), vh.scriptWait(5000);
    }
    void log(const std::string& text) override { report(text); }
};

void scriptMain() {
    const uint32_t v = vh.getHookVersion();
    char line[256], build[128] = "";
    if (vh.getHookBuild) vh.getHookBuild(build, sizeof build);
    snprintf(line, sizeof line, "Fully Unfucked " VERSION ", ViceHook %u.%u.%u [%s] on %s", v >> 16, (v >> 8) & 0xFF, v & 0xFF,
             build, GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") ? "Wine/Proton" : "Windows");
    report(line);
    RealGame game;
    unfuck::Unfuck mod(game);
    for (;;) mod.second();
}

// Layers load the mods folder in their own order, and some load an .asi twice (the layer and ViceHook). So this waits
// for ViceHook.dll, up to 3 minutes, and then only one copy goes on.
DWORD WINAPI attach(void*) {
    HMODULE m = nullptr;
    for (int i = 0; i < 360 && !(m = GetModuleHandleW(L"ViceHook.dll")); i++) Sleep(500);
    if (!m) return report("ViceHook.dll isn't loaded, and this mod needs it. See the README"), 0;
    wchar_t name[64];
    swprintf(name, 64, L"Local\\FullyUnfucked-%lu", GetCurrentProcessId());
    HANDLE only = CreateMutexW(nullptr, FALSE, name);
    if (!only) return 0;
    if (GetLastError() == ERROR_ALREADY_EXISTS) return CloseHandle(only), 0;
    g_only = only;
#define GET(f) vh.f = reinterpret_cast<decltype(vh.f)>(reinterpret_cast<void*>(GetProcAddress(m, #f)))
    GET(scriptRegister); GET(scriptUnregister); GET(scriptWait); GET(nativeInit); GET(nativePush64); GET(nativeCall);
    GET(showNotification); GET(flowRun); GET(getFlowActiveNodes); GET(holdGameSaves); GET(dropHeldSaves);
    GET(getHookVersion); GET(getHookBuild); GET(hudHint);
#undef GET
    if (!vh.scriptRegister || !vh.scriptUnregister || !vh.scriptWait || !vh.nativeInit || !vh.nativePush64 ||
        !vh.nativeCall || !vh.showNotification || !vh.flowRun || !vh.getFlowActiveNodes || !vh.holdGameSaves ||
        !vh.dropHeldSaves || !vh.getHookVersion)
        return report("this ViceHook.dll is too old. Update ViceHook to 0.10.0 or newer"), 0;
    g_registered = true;
    vh.scriptRegister(g_self, scriptMain);
    return 0;
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE self, DWORD why, LPVOID exiting) {
    if (why == DLL_PROCESS_ATTACH) {
        g_self = self;
        DisableThreadLibraryCalls(self);
        if (HANDLE t = CreateThread(nullptr, 0, attach, nullptr, 0, nullptr)) CloseHandle(t);
    } else if (why == DLL_PROCESS_DETACH && !exiting && g_only) {  // ViceHook reloads its plugins: let the next copy in
        if (g_registered) vh.scriptUnregister(self);
        CloseHandle(g_only);
    }
    return TRUE;
}
