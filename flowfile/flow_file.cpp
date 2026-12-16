// SPDX-License-Identifier: GPL-3.0-or-later
// FlowFile: runs ViceHook's `flow` commands from a text file, with no console or overlay needed.
// Each second it reads mods\flowcmd.txt. Every non-empty line is a `flow` command, with or without the word "flow"
// ("guid D9573744", "flow pass D9573744"). The answers are appended to mods\flowout.txt, and flowcmd.txt is emptied, so
// a command runs once. Needs ViceHook 0.6.0 or newer (flowRun), looked up at start; nothing else is called.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

typedef void (*ScriptRegister)(HMODULE, void (*)());
typedef void (*ScriptWait)(DWORD);
typedef int (*FlowRun)(const char*, char*, int);

static HMODULE g_self;
static ScriptWait g_wait;
static FlowRun g_flowRun;
static wchar_t g_dir[MAX_PATH];

static std::wstring path(const wchar_t* name) { return std::wstring(g_dir) + name; }

static void appendOut(const std::string& s) {
    FILE* f = _wfopen(path(L"flowout.txt").c_str(), L"ab");
    if (!f) return;
    fwrite(s.data(), 1, s.size(), f);
    fclose(f);
}

static std::vector<std::string> takeCommands() {
    std::vector<std::string> lines;
    FILE* f = _wfopen(path(L"flowcmd.txt").c_str(), L"rb");
    if (!f) return lines;
    std::string all;
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) all.append(buf, n);
    fclose(f);
    if (all.size() >= 3 && (unsigned char)all[0] == 0xEF && (unsigned char)all[1] == 0xBB && (unsigned char)all[2] == 0xBF)
        all.erase(0, 3);  // UTF-8 BOM (Notepad)
    std::string cur;
    for (char c : all + "\n") {
        if (c == '\r') continue;
        if (c != '\n') { cur += c; continue; }
        size_t a = cur.find_first_not_of(" \t"), b = cur.find_last_not_of(" \t");
        std::string t = a == std::string::npos ? "" : cur.substr(a, b - a + 1);
        if (t.size() >= 4 && _strnicmp(t.c_str(), "flow", 4) == 0 && (t.size() == 4 || t[4] == ' '))
            t = t.size() == 4 ? "" : t.substr(5);
        if (!t.empty() || cur.find_first_not_of(" \t") != std::string::npos) lines.push_back(t);
        cur.clear();
    }
    if (!lines.empty()) {
        FILE* w = _wfopen(path(L"flowcmd.txt").c_str(), L"wb");  // empty it: each command runs once
        if (w) fclose(w);
    }
    return lines;
}

static void main_() {
    appendOut("FlowFile ready: write flow commands into flowcmd.txt\r\n");
    for (;;) {
        for (const std::string& line : takeCommands()) {
            static char out[64 * 1024];
            out[0] = 0;
            int ok = 0;
            for (int tries = 0; tries < 20; tries++) {  // "try again" when the frame's thread doesn't run the story
                ok = g_flowRun(line.c_str(), out, sizeof out);
                if (ok || !strstr(out, "try again")) break;
                g_wait(100);
            }
            SYSTEMTIME st;
            GetLocalTime(&st);
            char head[160];
            snprintf(head, sizeof head, "\r\n[%02d:%02d:%02d] > flow %s%s\r\n", st.wHour, st.wMinute, st.wSecond, line.c_str(),
                     ok ? "" : "   (error)");
            std::string o(out);
            std::string fixed;
            for (char c : o) { if (c == '\n') fixed += "\r\n"; else fixed += c; }
            appendOut(std::string(head) + fixed + "\r\n");
        }
        g_wait(1000);
    }
}

// Registers with ViceHook once it is loaded. Loaders may load the mods folder in name order, so this .asi can come before
// ViceHook.dll: then a helper thread waits for it (up to 3 minutes) instead of giving up.
static DWORD WINAPI attach(void*) {
    HMODULE vh = nullptr;
    for (int i = 0; i < 360 && !(vh = GetModuleHandleW(L"ViceHook.dll")); i++) Sleep(500);
    if (!vh) { appendOut("FlowFile: ViceHook.dll never loaded\r\n"); return 0; }
    // One working copy per process: the loader and ViceHook may both load this .asi.
    wchar_t mx[64];
    swprintf(mx, 64, L"Local\\FlowFile-%lu", GetCurrentProcessId());
    HANDLE m = CreateMutexW(nullptr, FALSE, mx);
    if (!m || GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    auto reg = reinterpret_cast<ScriptRegister>(GetProcAddress(vh, "scriptRegister"));
    g_wait = reinterpret_cast<ScriptWait>(GetProcAddress(vh, "scriptWait"));
    g_flowRun = reinterpret_cast<FlowRun>(GetProcAddress(vh, "flowRun"));
    if (!reg || !g_wait || !g_flowRun) {
        appendOut("FlowFile: this ViceHook has no flowRun (needs 0.6.0 or newer)\r\n");
        return 0;
    }
    appendOut("FlowFile: attached to ViceHook, waiting for the game world\r\n");
    reg(g_self, main_);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD why, LPVOID) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    g_self = self;
    DisableThreadLibraryCalls(self);
    GetModuleFileNameW(self, g_dir, MAX_PATH);  // ViceHook answers with the mods folder for its plugin copies
    if (wchar_t* s = wcsrchr(g_dir, L'\\')) s[1] = 0;
    char line[600];
    snprintf(line, sizeof line, "FlowFile loaded (pid %lu)\r\n", GetCurrentProcessId());
    appendOut(line);
    if (HANDLE t = CreateThread(nullptr, 0, attach, nullptr, 0, nullptr)) CloseHandle(t);
    return TRUE;
}
