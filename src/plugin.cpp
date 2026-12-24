// SPDX-License-Identifier: GPL-3.0-or-later
// FullyUnfucked.asi: connects unfuck.h to ViceHook. It needs a ViceHook.dll in the game, and nothing else: ViceHook
// 0.10.0 or newer, or the one VISE 0.7.0 or newer brings. No menu, no Lua, no other file. It writes
// FullyUnfucked-report.txt beside itself and has no network code.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <atomic>
#include <initializer_list>

#include "unfuck.h"

#define VERSION "2.1.0"

namespace {

struct VhFlow { BOOL running, ticking, busy; int activeNodes; };
typedef void (*KeyHandler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);

// ViceHook's exports, looked up by name when it's there, so a missing one is a line in the report, not a failed load
struct Hook {
    void (*scriptRegister)(HMODULE, void (*)());
    void (*scriptUnregister)(HMODULE);
    void (*scriptWait)(DWORD);
    void (*keyboardHandlerRegister)(KeyHandler);
    void (*keyboardHandlerUnregister)(KeyHandler);
    void (*nativeInit)(uint64_t);
    void (*nativePush64)(uint64_t);
    uint64_t* (*nativeCall)();
    void (*showNotification)(const char*);
    int (*flowRun)(const char*, char*, int);
    BOOL (*getFlowState)(VhFlow*);
    int (*getFlowActiveNodes)(uint32_t*, int);
    uint32_t (*holdGameSaves)(DWORD);
    void (*dropHeldSaves)(uint32_t);
    int (*autosaveRunning)();
    int (*hudHint)(const char*, const char*, float);  // 0.14.0; may be null
    void (*hudHintClear)(int);                        // the same
    int (*hudMessageStatus)(int);                     // the same
    uint32_t (*getHookVersion)();
    int (*getHookBuild)(char*, int);                  // may be null
    BOOL (*nativeExists)(uint64_t);                   // may be null
} vh;

HMODULE g_self;
HANDLE g_only;  // held by the copy that works
std::atomic<bool> g_up{false}, g_down{false}, g_registered{false};
FILE* g_report;

constexpr long kReportMax = 256 * 1024;

// Opens the report to add to it: what happened before a crash is worth keeping. Past its limit only the newer half stays.
void openReport() {
    static bool again = false;
    wchar_t p[MAX_PATH];
    std::wstring path(p, GetModuleFileNameW(g_self, p, MAX_PATH));
    path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"FullyUnfucked-report.txt";
    long size = 0;
    std::string keep;
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        if (size > kReportMax) {
            keep.resize(kReportMax / 2);
            fseek(f, -kReportMax / 2, SEEK_END);
            keep.resize(fread(&keep[0], 1, keep.size(), f));
            keep.erase(0, keep.find('\n') + 1);  // from the start of a line
        }
        fclose(f);
    }
    if (!keep.empty())
        if (FILE* f = _wfopen(path.c_str(), L"wb")) fwrite(keep.data(), 1, keep.size(), f), fclose(f);
    g_report = _wfopen(path.c_str(), L"a");
    if (g_report && size && !again) fputs("\n", g_report);  // a new session
    again = true;
}

void report(const std::string& text) {
    if (!g_report) openReport();
    if (!g_report) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_report, "%04d-%02d-%02d %02d:%02d:%02d  %s\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond,
            text.c_str());
    fflush(g_report);
    if (ftell(g_report) > kReportMax) fclose(g_report), openReport();
}

uint64_t* native(uint64_t id, std::initializer_list<uint64_t> args) {
    vh.nativeInit(id);
    for (uint64_t a : args) vh.nativePush64(a);
    return vh.nativeCall();
}

// VISE has a ViceHook.dll of its own, where `flow pass` doesn't exist. VISE does the same pass (the same checks, the
// same handler in the story's program) through two natives it adds: sdk/include/vise_story.hpp in its repository.
constexpr uint64_t kVisePassNode = 0x5649534553544F09ull;    // (node, code) -> 1 when queued
constexpr uint64_t kViseFlowStatus = 0x5649534553544F03ull;  // () -> node, status
bool isVise() { return vh.nativeExists && vh.nativeExists(kVisePassNode); }

bool screenFadedIn() { return static_cast<uint8_t>(native(0x0430B50DC8065BD9ull, {})[0]) != 0; }  // IS_SCREEN_FADED_IN

// The warning not to save has to outlive a reload of the plugins, and end with the game. So it's a named event of this
// process that is never closed: Windows drops it with the process, and a game started from this one doesn't inherit it.
std::wstring markName(int value) {
    return L"Local\\FullyUnfucked-unconfirmed-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(value);
}

struct RealGame : unfuck::Game {
    uint64_t now() override { return GetTickCount64(); }
    void frame() override { vh.scriptWait(0); }
    bool upPressed() override { return g_up.exchange(false); }
    bool downPressed() override { return g_down.exchange(false); }
    bool activeNodes(std::vector<uint32_t>& out) override {
        out.resize(4096);
        const int n = vh.getFlowActiveNodes(out.data(), static_cast<int>(out.size()));
        if (n < 0 || n > static_cast<int>(out.size())) return out.clear(), false;
        return out.resize(static_cast<size_t>(n)), true;
    }
    unfuck::Roam freeRoam() override {
        VhFlow f{};
        if (!vh.getFlowState(&f)) return unfuck::Roam::Unknown;
        return f.ticking && !f.busy ? unfuck::Roam::Yes : unfuck::Roam::No;
    }
    unfuck::Pass pass(uint32_t node, std::string& reason) override {
        if (isVise()) return reason = "VISE didn't do it: see vise.log", visePass(node);
        static char out[64 * 1024];
        char line[32];
        snprintf(line, sizeof line, "pass %08X", node);
        out[0] = 0;
        vh.flowRun(line, out, sizeof out);
        const unfuck::Pass p = unfuck::readViceHook(out);
        if (p != unfuck::Pass::TryAgain) report(std::string("flow pass:\n") + out);
        reason = unfuck::reasonOf(out);
        return p;
    }
    // VISE queues the pass, does it on the story's own thread and then has a status. It gives up by itself after 5 s.
    unfuck::Pass visePass(uint32_t node) {
        enum { Idle, Queued, Running, Completed, Blocked, Unavailable, Faulted };
        if (static_cast<int32_t>(native(kVisePassNode, {node, 0})[0]) != 1)  // a mission, or VISE is busy for a moment
            return freeRoam() == unfuck::Roam::No ? unfuck::Pass::Mission : unfuck::Pass::TryAgain;
        for (const uint64_t end = now() + 8000; now() < end;) {
            if (holdWorks) holdSaves(1000);
            frame();
            const uint64_t* r = native(kViseFlowStatus, {});
            if (static_cast<uint32_t>(r[0]) != node) continue;  // VISE was busy for a moment
            switch (static_cast<int32_t>(r[1])) {
                case Completed: return report("VISE pass: completed"), unfuck::Pass::Delivered;
                case Blocked: return report("VISE pass: blocked, nothing done. vise.log says why"), unfuck::Pass::Refused;
                case Unavailable:
                    return report("VISE pass: unavailable, nothing done. vise.log says why"), unfuck::Pass::Refused;
                case Faulted: return report("VISE pass: it faulted. vise.log says where"), unfuck::Pass::Unsure;
                default: break;
            }
        }
        return report("VISE pass: no answer"), unfuck::Pass::Unsure;
    }
    bool screenVisible() override { return screenFadedIn(); }
    bool holdSaves(uint32_t ms) override { return holdWorks = vh.holdGameSaves(ms) != 0xFFFFFFFFu; }
    void dropSaves() override { vh.dropHeldSaves(7); }  // all three kinds
    bool autosaveRunning() override { return vh.autosaveRunning() == 1; }
    void tickOffInList(uint32_t content) override {  // the call ViceHook's own pass makes for missions it knows by name
        native(0xF7049FB4CE6EA969ull, {content, 7});
        report("mission list bit sent");
    }
    // The game's own hint box, so it shows even where ViceHook's overlay doesn't
    bool hint(const std::string& text, int seconds) override {
        hintId = vh.hudHint && vh.hudHintClear ? vh.hudHint("Fully Unfucked", text.c_str(), static_cast<float>(seconds)) : 0;
        return hintId != 0;
    }
    // 4 while a hint is up, 6 after it was taken down: ViceHook's own test in game
    bool hintVisible() override { return !vh.hudMessageStatus || vh.hudMessageStatus(hintId) == 4; }
    void closeHint() override {
        if (hintId) vh.hudHintClear(hintId);
        hintId = 0;
    }
    void notify(const std::string& text) override { vh.showNotification(("Fully Unfucked: " + text).c_str()); }
    int hintId = 0;
    bool holdWorks = false;
    int mark() override {
        for (int value : {2, 1})
            if (HANDLE h = OpenEventW(SYNCHRONIZE, FALSE, markName(value).c_str())) return CloseHandle(h), value;
        return 0;
    }
    void setMark(int value) override { CreateEventW(nullptr, TRUE, FALSE, markName(value).c_str()); }
    void log(const std::string& text) override { report(text); }
};

void scriptMain() {
    const uint32_t v = vh.getHookVersion();
    char line[320], build[128] = "";
    if (vh.getHookBuild) vh.getHookBuild(build, sizeof build);
    snprintf(line, sizeof line, "Fully Unfucked " VERSION ", ViceHook %u.%u.%u [%s]%s on %s. PAGE UP: answer the message, PAGE DOWN: check the save",
             v >> 16, (v >> 8) & 0xFF, v & 0xFF, build, isVise() ? ", pass through VISE" : "",
             GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") ? "Wine/Proton" : "Windows");
    report(line);
    RealGame game;
    unfuck::Unfuck mod(game);
    for (;;) mod.tick();
}

// A hook that is too old for the mod can still say so in the game. Older ones lose a message sent before the first frame,
// so this waits until the screen has been visible for 5 seconds.
constexpr const char* kTooOld = "this ViceHook.dll is too old. Update ViceHook to 0.10.0 or newer, or VISE to 0.7.0 or newer";
void tooOldMain() {
    for (int seen = 0; seen < 20; seen = screenFadedIn() ? seen + 1 : 0) vh.scriptWait(250);
    for (int i = 0; i < 4; i++) vh.showNotification((std::string("Fully Unfucked: ") + kTooOld).c_str()), vh.scriptWait(5000);
    for (;;) vh.scriptWait(60000);
}

void onKey(DWORD vk, WORD, BYTE, BOOL, BOOL, BOOL wasDown, BOOL isUp) {
    if (wasDown || isUp) return;
    if (vk == VK_PRIOR) g_up = true;
    if (vk == VK_NEXT) g_down = true;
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
    GET(scriptRegister); GET(scriptUnregister); GET(scriptWait); GET(keyboardHandlerRegister);
    GET(keyboardHandlerUnregister); GET(nativeInit); GET(nativePush64); GET(nativeCall); GET(showNotification);
    GET(flowRun); GET(getFlowState); GET(getFlowActiveNodes); GET(holdGameSaves); GET(dropHeldSaves);
    GET(autosaveRunning); GET(hudHint); GET(hudHintClear); GET(hudMessageStatus);
    GET(getHookVersion); GET(getHookBuild); GET(nativeExists);
#undef GET
    if (!vh.scriptRegister || !vh.scriptUnregister || !vh.scriptWait || !vh.keyboardHandlerRegister ||
        !vh.keyboardHandlerUnregister || !vh.nativeInit || !vh.nativePush64 || !vh.nativeCall || !vh.showNotification ||
        !vh.flowRun || !vh.getFlowState || !vh.getFlowActiveNodes || !vh.holdGameSaves || !vh.dropHeldSaves ||
        !vh.autosaveRunning || !vh.getHookVersion) {
        report(kTooOld);
        if (vh.scriptRegister && vh.scriptUnregister && vh.scriptWait && vh.nativeInit && vh.nativePush64 && vh.nativeCall &&
            vh.showNotification)
            g_registered = true, vh.scriptRegister(g_self, tooOldMain);
        return 0;
    }
    vh.keyboardHandlerRegister(onKey);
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
        if (g_registered) {
            if (vh.keyboardHandlerUnregister) vh.keyboardHandlerUnregister(onKey);
            vh.scriptUnregister(self);
        }
        CloseHandle(g_only);
        if (g_report) fclose(g_report);
    }
    return TRUE;
}
