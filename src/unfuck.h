// SPDX-License-Identifier: GPL-3.0-or-later
// Fully Unfucked: finds the duplicated "Fully Catered" mission in the loaded save and fixes it with one key.
// This file is all the logic, with no Windows and no ViceHook in it, so tests/test_unfuck.cpp runs it anywhere.
// plugin.cpp connects it to ViceHook. What it does and why: docs/how-it-works.md.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace unfuck {

enum class Pass {
    Delivered,  // the result was given to the mission; what the story does with it is checked separately
    TryAgain,   // not in this frame; nothing changed
    Mission,    // a mission is running; nothing changed
    Refused,    // nothing changed
    Unsure,     // it started and went wrong: nobody knows how far it got
};

// What ViceHook's answer to `flow pass` means. Its ok/error flag is no use: a good pass has an "error" line about the
// mission list bit it can't send.
inline Pass readViceHook(const std::string& answer) {
    const auto has = [&](const char* s) { return answer.find(s) != std::string::npos; };
    if (has("the handler returned")) return Pass::Delivered;
    if (has("how far it got")) return Pass::Unsure;
    if (has("try again")) return Pass::TryAgain;
    return has("the runner is paused") ? Pass::Mission : Pass::Refused;
}

enum class Roam { Yes, No, Unknown };

// What the logic needs from the outside. All of it is called on the game's script thread.
struct Game {
    virtual ~Game() = default;
    virtual uint64_t now() = 0;                             // ms
    virtual void frame() = 0;                               // gives the game one frame
    virtual bool fixPressed() = 0;                          // PAGE UP went down since the last call
    virtual bool closePressed() = 0;                        // PAGE DOWN, the same
    // These two are expensive with ViceHook: each searches the script heaps, up to 0.3 s in a long session.
    virtual bool activeNodes(std::vector<uint32_t>& out) = 0;   // false: the story can't be read
    virtual Roam freeRoam() = 0;                            // Unknown is common: ViceHook can't tell in every frame
    virtual bool screenVisible() = 0;                       // not faded out, as it is while a save loads
    virtual Pass pass(uint32_t node) = 0;                   // ends the mission as "completed"; may take some frames
    virtual void holdSaves(uint32_t ms) = 0;
    virtual bool autosaveRunning() = 0;
    virtual void tickOffInList(uint32_t content) = 0;
    virtual void hint(const std::string& text, int seconds) = 0;    // takes the place of the one before
    virtual void closeHint() = 0;
    virtual void log(const std::string& text) = 0;
};

// Story-flow nodes and content hashes, build 1.0.2.1
constexpr uint32_t kAfterCloseSurveillance = 0xD9573744;  // the one that gets passed: confirmed in game
constexpr uint32_t kAfterDeliveryMethod = 0xBF3459D5;     // the story cancels this one by itself after the pass
constexpr uint32_t kThirdVariant = 0x8DBD397B;
constexpr uint32_t kPassedContent = 0xA28A5F4D;           // kAfterCloseSurveillance's entry in the mission list

enum class State {
    Unreadable,  // main menu, loading, another build
    Healthy,
    Duplicate,   // the known bug
    Unknown,     // a combination this fix was never tested on
};

class Unfuck {
public:
    explicit Unfuck(Game& game) : g(game) {}

    // One frame. The plugin's script calls it forever.
    void tick() {
        if (g.fixPressed()) pressed();
        watchScreen();
        if (g.now() >= nextLook) look();
        announce();
        step();
    }

private:
    struct Look {
        State state = State::Unreadable;
        bool first = false, second = false;
        size_t count = 0;
    };

    Look diagnose() {
        Look l;
        std::vector<uint32_t> ids;
        if (!g.activeNodes(ids) || ids.empty()) return l;
        bool third = false;
        for (uint32_t id : ids) {
            l.first |= id == kAfterCloseSurveillance;
            l.second |= id == kAfterDeliveryMethod;
            third |= id == kThirdVariant;
        }
        l.count = ids.size();
        const int variants = l.first + l.second + third;
        l.state = variants < 2 ? State::Healthy : (l.first && l.second && !third) ? State::Duplicate : State::Unknown;
        return l;
    }

    // A hook can fail to read the story for a moment, so an action asks for up to a second before it believes that.
    Look diagnoseSurely() {
        Look l = diagnose();
        for (const uint64_t end = g.now() + 1000; l.state == State::Unreadable && g.now() < end;) wait(50), l = diagnose();
        return l;
    }

    // Gives the game a frame. The game's own saves wait while holdUntil says so. PAGE DOWN works during a fix too.
    void step() {
        if (g.closePressed()) close();
        if (g.now() < holdUntil) g.holdSaves(1000);
        g.frame();
    }
    void wait(uint64_t ms) {
        for (const uint64_t end = g.now() + ms; g.now() < end;) step();
    }
    void say(const std::string& text, int seconds) {
        g.log("> " + text);
        if (hintOpen()) g.closeHint();
        g.hint(text, seconds);
        hintUntil = g.now() + static_cast<uint64_t>(seconds) * 1000;
    }
    bool hintOpen() { return g.now() < hintUntil; }
    void close() {
        if (!hintOpen()) return;
        g.closeHint();
        hintUntil = 0;
        dismissed = true;  // the player has seen it: no reminder for this save. PAGE UP still works
    }

    // A save that loads fades the screen out. That's cheap to see, so it decides when the story is worth reading again.
    void watchScreen() {
        if (g.now() < nextScreen) return;
        nextScreen = g.now() + 250;
        const bool visible = g.screenVisible();
        fadeCheckWorks |= visible;
        if (visible && !quietSince) quietSince = g.now(), nextLook = g.now();
        if (!visible) quietSince = 0;
    }

    // Reads the loaded save's story. Twice the same answer settles it, and then it's left alone until the next fade, or
    // for five minutes: reading it often would make the game stutter.
    void look() {
        const uint64_t start = g.now();
        const State s = diagnose().state;
        const uint64_t cost = g.now() - start;
        const bool stable = s == seen;
        seen = s;
        const uint64_t soon = cost * 50 > 3000 ? cost * 50 : 3000;
        nextLook = g.now() + (stable && s != State::Unreadable && quietSince ? 300000 : soon);
        if (!stable || s == told) return;
        told = s, nextAsk = 0, dismissed = false, since = g.now();
        g.log(s == State::Duplicate ? "this save: DUPLICATE" : s == State::Unknown ? "this save: unknown duplicate"
              : s == State::Healthy ? "this save: no duplicate" : "no story save loaded");
    }

    // Says that the save has the bug: once the screen has been visible for 15 seconds and no mission runs, then every five
    // minutes until the message is closed by hand.
    void announce() {
        if ((told != State::Duplicate && told != State::Unknown) || dismissed || hintOpen() || g.now() < nextAsk) return;
        // Should the fade check never say "visible", a minute is enough: the message must not be lost
        if (quietSince ? g.now() - quietSince < 15000 : fadeCheckWorks || g.now() - since < 60000) return;
        nextAsk = g.now() + 30000;
        if (g.freeRoam() == Roam::No) return;
        if (diagnoseSurely().state != told) return void(nextLook = 0);  // another save by now: look again first
        nextAsk = g.now() + 300000;
        if (told == State::Duplicate)
            say("Fully Catered is duplicated in this save. In free roam, away from the trucks, press PAGE UP to fix it.",
                12);
        else say("Fully Catered is duplicated in an unknown way. Please open an issue with the report.", 12);
        dismissed = false;
    }

    void pressed() {
        const State s = diagnoseSurely().state;
        if (s != State::Duplicate && hintOpen()) return close();  // nothing to fix: the press can only mean "go away"
        switch (s) {
            case State::Duplicate:
                close();
                fix();
                g.fixPressed();  // a press made meanwhile is dropped
                nextLook = 0;
                break;
            case State::Unknown:
                say("Fully Catered is duplicated in a way this fix was never tested on, so I won't touch it. Please open "
                    "an issue.", 15);
                break;
            case State::Healthy: say("This save doesn't have the Fully Catered bug. Nothing to fix.", 8); break;
            case State::Unreadable: say("I can't read the story. Load a story save first (build 1.0.2.1).", 8); break;
        }
    }

    void fix() {
        say("Working on it. This can take up to a minute. Don't save, load or start a mission.", 60);
        // An autosave already on its way goes first. The hold comes after it: a held autosave would count as running.
        for (int i = 0; i < 120 && g.autosaveRunning(); i++) wait(250);
        holdUntil = g.now() + 60000;

        const Look was = diagnoseSurely();
        const bool visible = g.screenVisible();
        const char* why = was.state != State::Duplicate ? "the save changed meanwhile" : nullptr;
        Pass answer = Pass::TryAgain;
        for (const uint64_t end = g.now() + 10000; !why && answer == Pass::TryAgain && g.now() < end;) {
            answer = g.pass(kAfterCloseSurveillance);  // the hook checks for a mission itself, in the same frame
            if (answer == Pass::Mission) why = "a mission is running";
            if (answer != Pass::TryAgain) break;
            wait(50);
            if (visible && !g.screenVisible()) why = "another save is being loaded";
        }
        if (why) {
            holdUntil = 0;
            return say(std::string("Nothing changed: ") + why + ". Go to free roam, away from the trucks, and press "
                       "PAGE UP again.", 15);
        }

        if (answer == Pass::TryAgain) g.log("no frame could do the pass for 10 seconds");

        // The answer doesn't make it a fix. What counts is what the story does next: both variants must be gone.
        bool fixed = false, lost = false;
        Look l;
        for (const uint64_t end = g.now() + 10000; g.now() < end && !fixed && !lost;) {
            wait(500);
            l = diagnoseSurely();
            const long long jump = static_cast<long long>(l.count) - static_cast<long long>(was.count);
            lost = l.state == State::Unreadable || std::llabs(jump) > 100;  // another save was loaded
            fixed = !lost && !l.first && !l.second;
        }
        if (!fixed) {
            if (answer == Pass::Delivered || answer == Pass::Unsure) {
                holdUntil = g.now() + 600000;  // time to load the old save again before any autosave
                return say("The fix ran but I couldn't confirm it. Do NOT save. Load your save again, then open an issue "
                           "with the report.", 30);
            }
            holdUntil = 0;
            return say("The fix was refused, so nothing changed. Wait a few seconds in free roam and press PAGE UP "
                       "again. The report says why.", 15);
        }
        // Cosmetic: ticks the mission off in the list, as the game does at a mission's end. The fix is already done.
        g.tickOffInList(kPassedContent);
        holdUntil = 0;
        say("FIXED. Now save to a NEW slot from the pause menu.", 15);
    }

    Game& g;
    uint64_t nextLook = 0, nextScreen = 0, nextAsk = 0, holdUntil = 0, since = 0, quietSince = 0, hintUntil = 0;
    bool dismissed = false, fadeCheckWorks = false;
    State seen = State::Unreadable, told = State::Unreadable;
};

}  // namespace unfuck
