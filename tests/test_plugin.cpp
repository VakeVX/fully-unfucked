// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for FullyUnfucked.asi itself: loads it beside a stand-in ViceHook.dll (fake_hook.cpp) and plays the game. Its clock
// is the stand-in's, so an hour takes a moment. tests/windows.bat builds and runs it. Each test is a process of its own.
#include "fake_hook.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
static int failed;
#define CHECK(c) do { if (!(c)) { failed++; printf("  FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static FakeHook* g;
static FakeApi api;
static fs::path out, asi;  // the folder with the stand-ins; the .asi under test
static std::string self;
static bool passes(const char* exe, const char* test);

static ULONGLONG WINAPI fakeClock() { return g->now; }
static void WINAPI fakeSleep(DWORD) { SwitchToThread(); }

// Points one of the mod's imports from KERNEL32 at a function of ours
static bool patch(HMODULE m, const char* name, void* to) {
    auto* base = reinterpret_cast<uint8_t*>(m);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
        base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    for (; d->Name; d++) {
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk);
        for (; names->u1.AddressOfData; names++, slots++) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            if (strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name, name)) continue;
            DWORD old;
            VirtualProtect(slots, sizeof *slots, PAGE_READWRITE, &old);
            slots->u1.Function = reinterpret_cast<ULONGLONG>(to);
            return VirtualProtect(slots, sizeof *slots, old, &old) != 0;
        }
    }
    return false;
}

struct Mod {
    fs::path file;
    HMODULE module = nullptr;
    explicit Mod(const char* test, const char* name = "FullyUnfucked.asi") : file(out / "run" / test / name) {
        fs::create_directories(file.parent_path());
        fs::copy_file(asi, file, fs::copy_options::overwrite_existing);
    }
    fs::path report() const { return file.parent_path() / "FullyUnfucked-report.txt"; }
    std::string text() const {
        std::ifstream f(report(), std::ios::binary);
        return {std::istreambuf_iterator<char>(f), {}};
    }
    bool says(const std::string& s) const { return text().find(s) != std::string::npos; }
    void load(bool registers = true) {
        const int before = g ? g->scripts : 0;
        module = LoadLibraryW(file.c_str());
        CHECK(module != nullptr);
        if (g) CHECK(patch(module, "GetTickCount64", reinterpret_cast<void*>(fakeClock)));
        for (int i = 0; registers && g->scripts == before && i < 5000; i++) Sleep(1);
        if (registers) CHECK(g->scripts == before + 1);
    }
    void unload() { FreeLibrary(module), module = nullptr; }
};
static void hook(const char* kind) {
    HMODULE m = LoadLibraryW((out / kind / "ViceHook.dll").c_str());
    CHECK(m != nullptr);
    reinterpret_cast<void (*)(FakeApi*)>(reinterpret_cast<void*>(GetProcAddress(m, "fakeApi")))(&api);
    g = api.state();
}
static void seconds(double s) { for (const uint64_t end = g->now + static_cast<uint64_t>(s * 1000); g->now < end;) api.tick(); }
static void press(DWORD vk) { api.key(vk, FALSE, FALSE), api.tick(), api.key(vk, TRUE, FALSE), api.key(vk, TRUE, TRUE); }
static bool shows(const char* s) { return strstr(g->hint, s) != nullptr; }
static void prompt() { seconds(25); CHECK(shows("PAGE UP: fix it")); }
static size_t count(const std::string& s, const std::string& what) {
    size_t n = 0;
    for (size_t at = 0; (at = s.find(what, at)) != std::string::npos; at += what.size()) n++;
    return n;
}

static const std::vector<std::pair<const char*, std::function<void(const char*)>>> tests = {
    {"fix", [](const char* t) {  // the whole way, with ViceHook
        hook("MODERN"); Mod m(t); g->broken = true; m.load(); prompt();
        CHECK(!strcmp(g->title, "Fully Unfucked")); CHECK(g->hintSeconds == 20); CHECK(g->holds == 0); CHECK(g->passes == 0);
        press(VK_PRIOR); CHECK(shows("Working on it")); api.askAutosave(); CHECK(g->autosaveWaits);
        seconds(5); CHECK(g->passes == 1); CHECK(shows("FIXED"));
        CHECK(g->listContent == 0xA28A5F4D && g->listBit == 7);
        CHECK(g->autosaves == 1);  // the one that was asked for meanwhile is made now, with the fixed story
        press(VK_PRIOR); CHECK(!g->hint[0]);
        CHECK(m.says("Fully Unfucked 2.1.0, ViceHook 0.30.0 [stand-in] on ")); CHECK(m.says("this save: DUPLICATE"));
        CHECK(m.says("the handler returned")); CHECK(m.says("> FIXED"));
    }},
    {"keys", [](const char* t) {  // held down and let go aren't presses; other keys are nobody's
        hook("MODERN"); Mod m(t); g->broken = true; m.load(); prompt();
        api.key(VK_PRIOR, TRUE, FALSE), seconds(1), api.key(VK_PRIOR, TRUE, TRUE), seconds(1), press(VK_HOME), seconds(1);
        CHECK(g->passes == 0); CHECK(shows("PAGE UP: fix it"));
        seconds(20); CHECK(!g->hint[0]); press(VK_PRIOR); CHECK(!g->hint[0]);
        press(VK_NEXT); CHECK(shows("PAGE UP: fix it")); CHECK(g->passes == 0);
        g->mission = true; seconds(6); press(VK_NEXT); CHECK(shows("A mission is running"));
        g->mission = false, g->broken = false; seconds(6); press(VK_NEXT); CHECK(shows("Nothing to fix"));
    }},
    {"refused", [](const char* t) {  // the hook's own words are the reason
        hook("MODERN"); Mod m(t); g->broken = true, g->answer = PassBusy; m.load(); prompt(); press(VK_PRIOR); seconds(15);
        CHECK(shows("The fix didn't start and nothing changed. PAGE UP: close. PAGE DOWN: check again. Reason: the flow "
                    "controller is busy (a jump is running)."));
        CHECK(m.says("the flow controller is busy")); CHECK(g->drops == 0);
        g->answer = PassPaused; press(VK_PRIOR); press(VK_NEXT); seconds(1); press(VK_PRIOR); seconds(1);
        CHECK(shows("Reason: a mission is running."));
    }},
    {"unconfirmed", [](const char* t) {  // no autosave until the game closes, also through a reload of the plugins
        hook("MODERN"); Mod m(t); g->broken = true, g->answer = PassFaulted; m.load(); prompt(); press(VK_PRIOR); seconds(12);
        CHECK(shows("Do NOT save. Close the game")); CHECK(!shows("autosaved"));
        const auto quiet = [] { for (int i = 0; i < 20; i++) api.askAutosave(), seconds(60); };
        quiet(); CHECK(g->autosaves == 0); CHECK(g->hints >= 20);
        m.unload(); CHECK(g->scripts == 0); m.load(); seconds(1); CHECK(shows("Do NOT save. Close the game"));
        quiet(); CHECK(g->autosaves == 0); CHECK(g->passes == 1); press(VK_NEXT); CHECK(shows("Do NOT save"));
        CHECK(passes(self.c_str(), "fix"));  // a game started from this one is another game: it starts clean
    }},
    {"holdfails", [](const char* t) {
        hook("MODERN"); Mod m(t); g->broken = true, g->holdWorks = false, g->answer = PassFaulted; m.load(); prompt();
        CHECK(g->holds == 0); press(VK_PRIOR); seconds(12); CHECK(g->passes == 1); CHECK(g->holds <= 2);
        CHECK(shows("Do NOT save")); CHECK(shows("The game may have autosaved: don't load the autosave."));
        CHECK(m.says("holdGameSaves failed"));
    }},
    {"waitinghint", [](const char* t) {  // a hint the game shows late still gets its 20 seconds
        hook("MODERN"); Mod m(t); g->broken = true, g->hintStatus = 3; m.load(); prompt();
        const uint64_t came = g->now; g->hintStatus = 4; seconds(19); CHECK(shows("PAGE UP: fix it"));
        for (int i = 0; g->hint[0] && i < 5000; i++) api.tick();
        CHECK(g->now - came < 21000); CHECK(g->hintsClosed == 1);
    }},
    {"vise", [](const char* t) {  // through VISE's own native, not flow pass
        hook("VISE"); Mod m(t); g->broken = true; m.load(); prompt(); press(VK_PRIOR); seconds(5);
        CHECK(g->passes == 1); CHECK(shows("FIXED")); CHECK(m.says("pass through VISE")); CHECK(m.says("VISE pass: completed"));
    }},
    {"viseblocked", [](const char* t) {
        hook("VISE"); Mod m(t); g->broken = true, g->answer = PassBusy; m.load(); prompt(); press(VK_PRIOR); seconds(15);
        CHECK(shows("The fix didn't start and nothing changed.")); CHECK(shows("vise.log"));
    }},
    {"viseholdfails", [](const char* t) {  // VISE logs every failed call: it isn't asked in every frame of the pass either
        hook("VISE"); Mod m(t); g->broken = true, g->holdWorks = false; m.load(); prompt(); press(VK_PRIOR); seconds(5);
        CHECK(shows("FIXED")); CHECK(g->holds <= 2);
    }},
    {"nohint", [](const char* t) {  // ViceHook 0.10.0: the short notification, repeated
        hook("NOHINT"); Mod m(t); g->broken = true; m.load(); for (int i = 0; !g->notes && i < 5000; i++) api.tick();
        CHECK(!strncmp(g->note, "Fully Unfucked: Fully Catered is duplicated", 43));
        seconds(30); CHECK(g->notes == 4); press(VK_NEXT); seconds(7); CHECK(g->notes == 6);
        press(VK_PRIOR); seconds(3); CHECK(g->passes == 1); CHECK(strstr(g->note, "FIXED"));
    }},
    {"tooold", [](const char* t) {  // it can't work there, and says so in the game too, once it can be seen
        hook("TOOOLD"); Mod m(t); g->visible = false; m.load(); seconds(30); CHECK(g->notes == 0);
        g->visible = true; seconds(10); CHECK(g->notes >= 1); CHECK(strstr(g->note, "too old"));
        CHECK(strstr(g->note, "0.10.0")); CHECK(strstr(g->note, "0.7.0"));
        seconds(600); CHECK(g->notes == 4); CHECK(m.says("too old")); CHECK(g->keyHandlers == 0);
        m.unload(); CHECK(g->scripts == 0); seconds(1);
    }},
    {"nohook", [](const char* t) {
        Mod m(t); m.load(false); CHECK(patch(m.module, "Sleep", reinterpret_cast<void*>(fakeSleep)));
        for (int i = 0; m.text().empty() && i < 5000; i++) Sleep(1);
        CHECK(m.says("ViceHook.dll isn't loaded"));
    }},
    {"report", [](const char* t) {  // it's added to, with the date, and has a limit
        hook("MODERN"); Mod m(t);
        { std::ofstream(m.report(), std::ios::binary) << "an older session\r\n"; }
        m.load(); seconds(10); press(VK_NEXT); m.unload();
        CHECK(m.says("an older session")); CHECK(m.says("Fully Unfucked 2.1.0"));
        SYSTEMTIME d; GetLocalTime(&d);
        char day[32]; snprintf(day, sizeof day, "%04d-%02d-%02d ", d.wYear, d.wMonth, d.wDay);
        CHECK(m.says(std::string("\n") + day));
        {
            std::ofstream f(m.report(), std::ios::binary);
            for (int i = 0; i < 20000; i++) f << "old line " << i << "\r\n";
        }
        m.load(); seconds(1); m.unload();
        CHECK(fs::file_size(m.report()) < 256 * 1024); CHECK(!m.says("old line 5\r")); CHECK(m.says("old line 19999\r"));
        CHECK(m.text().compare(0, 9, "old line ") == 0); CHECK(m.says("Fully Unfucked 2.1.0"));
        // A session that never ends has the same limit: each of these adds the hook's whole answer
        m.load(); g->broken = true, g->answer = PassBusy; seconds(25);
        for (int i = 0; i < 1500; i++) press(VK_PRIOR), seconds(12), press(VK_PRIOR), seconds(1), press(VK_NEXT), seconds(1);
        m.unload(); CHECK(fs::file_size(m.report()) <= 257 * 1024); CHECK(count(m.text(), "controller is busy") > 100);
    }},
    {"twice", [](const char* t) {  // a layer and ViceHook may both load it: one copy works
        hook("MODERN"); Mod a(t), b(t, "copy.asi"); a.load(); b.load(false); Sleep(300);
        CHECK(g->scripts == 1); CHECK(g->keyHandlers == 1);
        a.unload(); CHECK(g->scripts == 0); CHECK(g->keyHandlers == 0);
        g->broken = true; a.load(); prompt();  // reloaded by the hook: the new one takes over
    }},
};

// A test of its own process: what one leaves behind can't change the next, and one that hangs is ended.
static bool passes(const char* exe, const char* test) {
    std::string line = "\"" + std::string(exe) + "\" \"" + asi.string() + "\" \"" + out.string() + "\" " + test;
    STARTUPINFOA si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(exe, &line[0], nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) return false;
    if (WaitForSingleObject(pi.hProcess, 30000) != WAIT_OBJECT_0) printf("  took over 30 s\n"), TerminateProcess(pi.hProcess, 1);
    WaitForSingleObject(pi.hProcess, 5000);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    return CloseHandle(pi.hThread), CloseHandle(pi.hProcess), code == 0;
}

int main(int argc, char** argv) {
    if (argc < 3) return printf("test_plugin ASI FOLDER [TEST]\n"), 2;
    asi = fs::absolute(argv[1]), out = fs::absolute(argv[2]), self = argv[0];
    if (argc > 3) {
        for (auto& t : tests)
            if (!strcmp(t.first, argv[3])) t.second(t.first);
        fflush(stdout);
        _exit(failed != 0);  // as the game does: nothing is unloaded in order
    }
    fs::remove_all(out / "run");  // reports of the last run
    int bad = 0;
    for (auto& t : tests) {
        fflush(stdout);
        const bool ok = passes(argv[0], t.first);
        printf("%s %s\n", ok ? "pass" : "FAIL", t.first), bad += !ok;
    }
    printf("%zu tests, %d failed\n", tests.size(), bad);
    return bad != 0;
}
