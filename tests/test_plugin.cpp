// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for FullyUnfucked.asi itself: loads it beside a stand-in ViceHook.dll (fake_hook.cpp) and plays the game. Its time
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
static bool shows(const char* s) { return strstr(g->hint, s) != nullptr; }
static void broken() { g->spare = g->real = g->spareContent = g->realContent = true; }
static bool fixed() { return !g->spare && !g->spareContent && g->real && g->realContent; }

static const std::vector<std::pair<const char*, std::function<void(const char*)>>> tests = {
    {"fix", [](const char* t) {  // the whole way: no key, and the real mission stays
        hook("MODERN"); Mod m(t); broken(); m.load(); seconds(8); CHECK(g->leaves == 0); seconds(4);
        CHECK(fixed()); CHECK(g->hints == 0); api.askAutosave(); CHECK(g->autosaveWaits);  // not before it's checked
        seconds(8); CHECK(g->autosaves == 1); CHECK(g->drops == 0); CHECK(g->leaves == 1); CHECK(g->hints == 1); CHECK(shows("FIXED")); CHECK(shows("you can play it"));
        CHECK(!strcmp(g->title, "Fully Unfucked")); CHECK(g->hintSeconds == 20);
        CHECK(g->listLine == 0xA28A5F4D && g->listBit == 7);
        CHECK(m.says("Fully Unfucked 3.0.0, ViceHook 0.30.0 [stand-in] on ")); CHECK(m.says("> FIXED"));
        seconds(600); CHECK(g->hints == 1); CHECK(g->leaves == 1);
        api.askAutosave(); CHECK(g->autosaves == 2);  // the game autosaves again, at once
    }},
    {"healthy", [](const char* t) {
        hook("MODERN"); Mod m(t); g->real = g->realContent = true; m.load(); seconds(600);
        CHECK(g->real && g->realContent); CHECK(g->hints == 0); CHECK(g->notes == 0); CHECK(g->leaves == 0);
        CHECK(m.says("isn't duplicated here"));
    }},
    {"fails", [](const char* t) {  // no autosave until the game is closed
        hook("MODERN"); Mod m(t); broken(); g->stuck = true; m.load(); seconds(60); CHECK(shows("I couldn't fix it"));
        CHECK(shows("Until then the game doesn't autosave"));
        for (int i = 0; i < 60; i++) api.askAutosave(), seconds(60);
        CHECK(g->autosaves == 0); CHECK(g->hints > 25); CHECK(g->leaves == 1); CHECK(g->real && g->realContent);
    }},
    {"failsnohold", [](const char* t) {  // holdGameSaves answers 0xFFFFFFFF: the message doesn't promise it
        hook("MODERN"); Mod m(t); broken(); g->stuck = g->noHold = true; m.load(); seconds(60);
        CHECK(shows("I couldn't fix it")); CHECK(!shows("autosave")); CHECK(m.says("the game's autosave can't be held here"));
        seconds(600); CHECK(g->hints > 4); CHECK(!shows("autosave")); CHECK(!m.says("doesn't autosave"));
    }},
    {"failsnohint", [](const char* t) {  // the four notifications take 20 seconds, and the hold lasts through them
        hook("NOHINT"); Mod m(t); broken(); g->stuck = true; m.load();
        for (int i = 0; i < 600; i++) { if (g->notes) api.askAutosave(); seconds(1); }
        CHECK(strstr(g->note, "I couldn't fix it")); CHECK(g->autosaves == 0);
    }},
    {"vise", [](const char* t) {
        hook("VISE"); Mod m(t); broken(); m.load(); seconds(600);
        CHECK(g->spare && g->spareContent); CHECK(g->hints == 1); CHECK(shows("With VISE, use Fully Unfucked 2.1.0"));
    }},
    {"nohint", [](const char* t) {  // ViceHook 0.10.0: the short notification, four times
        hook("NOHINT"); Mod m(t); broken(); m.load(); seconds(60);
        CHECK(fixed()); CHECK(g->notes == 4); CHECK(!strncmp(g->note, "Fully Unfucked: FIXED", 21));
    }},
    {"tooold", [](const char* t) {
        hook("TOOOLD"); Mod m(t); m.load(false);
        for (int i = 0; m.text().empty() && i < 5000; i++) Sleep(1);
        CHECK(m.says("too old")); CHECK(m.says("0.10.0")); CHECK(g->scripts == 0); m.unload();
    }},
    {"nohook", [](const char* t) {
        Mod m(t); m.load(false); CHECK(patch(m.module, "Sleep", reinterpret_cast<void*>(fakeSleep)));
        for (int i = 0; m.text().empty() && i < 5000; i++) Sleep(1);
        CHECK(m.says("ViceHook.dll isn't loaded"));
    }},
    {"report", [](const char* t) {  // it's added to, with the date
        hook("MODERN"); Mod m(t);
        { std::ofstream(m.report(), std::ios::binary) << "an older session\r\n"; }
        m.load(); seconds(1); m.unload();
        SYSTEMTIME d; GetLocalTime(&d);
        char day[32]; snprintf(day, sizeof day, "%04d-%02d-%02d ", d.wYear, d.wMonth, d.wDay);
        CHECK(m.text().compare(0, 18, "an older session\r\n") == 0); CHECK(m.says(std::string("\n") + day));
    }},
    {"twice", [](const char* t) {  // a layer and ViceHook may both load it: one copy works
        hook("MODERN"); Mod a(t), b(t, "copy.asi"); a.load(); b.load(false); Sleep(300); CHECK(g->scripts == 1);
        a.unload(); CHECK(g->scripts == 0);
        broken(); a.load(); seconds(20); CHECK(fixed());  // reloaded by the hook: the new one takes over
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
    asi = fs::absolute(argv[1]), out = fs::absolute(argv[2]);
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
