// SPDX-License-Identifier: GPL-3.0-or-later
// Fully Unfucked: when a save has "Fully Catered" twice, it takes away the copy that shouldn't be there. The other one
// stays, and can be played. This file is all the logic, with no Windows and no ViceHook in it, so tests/test_unfuck.cpp
// runs it anywhere. plugin.cpp connects it to ViceHook. What it does and why: docs/how-it-works.md.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

namespace unfuck {

// A mission in the story of build 1.0.2.1: its node, and the content (trucks, blips, checkpoint) that the node switches on
struct Mission { uint32_t node; uint64_t guid[2]; };
// On from Close Surveillance until Delivery Method is done. Then the game should take it away: it's the copy too many
constexpr Mission kSpare{0xD9573744, {0x11D90A8AE6DD51CC, 0x8420C201A14B75AB}};
constexpr uint32_t kSpareInList = 0xA28A5F4D;  // its line in the mission list
// The real one, on after Delivery Method. That one has two endings, and each has its own Fully Catered
constexpr Mission kReal[] = {{0xBF3459D5, {0x4E92D1F278CA89A6, 0xAA18D338CBE4A8AE}},
                             {0x8DBD397B, {0x43A3EF1B199A116D, 0xEB5E396C29C803A0}}};

// What the logic needs from the outside. All of it is called on the game's script thread.
struct Game {
    virtual ~Game() = default;
    virtual void wait(uint32_t ms) = 0;
    virtual bool screenVisible() = 0;                          // not faded out, as it is while a save loads
    virtual bool isOn(const Mission& m) = 0;                   // its content. Cheap
    virtual void switchOff(const Mission& m) = 0;              // its content
    virtual bool activeNodes(std::vector<uint32_t>& out) = 0;  // false: can't be read now. Slow: up to 0.3 s
    virtual std::string leave(uint32_t node) = 0;              // ends the node without completing it. ViceHook's answer
    virtual bool holdSaves(uint32_t ms) = 0;                   // the game's own. False: this hook can't
    virtual void dropSaves() = 0;                              // forgets the ones that wait for the hold to end
    virtual void tickOff(uint32_t line) = 0;                   // in the mission list
    virtual void say(const std::string& text) = 0;             // on the screen
    virtual void log(const std::string& text) = 0;
};

class Unfuck {
public:
    explicit Unfuck(Game& game) : g(game) {}

    // One second. The plugin's script calls it forever.
    void second() {
        g.wait(1000);
        const bool visible = g.screenVisible();
        if (!visible) calm = 0, justFixed = false;  // this may be another save by now
        if (gaveUp) return stayOut();
        if (pause > 0) return void(pause--);
        const bool twice = g.isOn(kSpare) && (g.isOn(kReal[0]) || g.isOn(kReal[1]));
        if (twice != was) was = twice, calm = 0, told.clear();
        if (!visible || ++calm != 10) return;  // a save that has just loaded needs a moment
        if (!twice) return note("Fully Catered isn't duplicated here");
        calm = 0, pause = 30;
        if (justFixed) failed();  // it came back in the same save
        else fix();
    }

private:
    // Anything that ends it early is tried again after the pause
    void fix() {
        std::vector<uint32_t> nodes;
        if (!read(nodes)) return note("the story can't be read now");
        // Without the real one, the spare is the only way on for the story
        if (!has(nodes, kReal[0]) && !has(nodes, kReal[1])) return note("two copies are on, but the real one isn't active");
        if (has(nodes, kSpare)) {
            std::string answer;
            const auto says = [&](const char* s) { return answer.find(s) != std::string::npos; };
            for (int i = 0; i < 200; i++) {  // ViceHook can do it only in some frames
                answer = g.leave(kSpare.node);
                if (!says("try again")) break;
                g.wait(50);
                if (!g.screenVisible()) return;
            }
            if (says("is not active") || says("try again")) return;
            if (says("runner is paused") || says("jump is being watched")) return note("a mission is running, so not now");
            if (says("in VISE")) return tell("Fully Catered is duplicated in this save. This version needs ViceHook. With VISE, "
                                             "use Fully Unfucked 2.1.0: it fixes the save, but you don't play the mission.");
            if (!says("posted {")) return g.log(answer), failed();
        }
        // In the same frame. The game wants to save as soon as the node is gone: that waits until all of it is checked
        hold(3000);
        g.switchOff(kSpare);
        for (int i = 0, good = 0; i < 15; i++) {
            g.wait(1000);
            if (!g.screenVisible()) return note("the screen went dark during the check");  // maybe another save
            hold(3000);
            good = !g.isOn(kSpare) && read(nodes) && !has(nodes, kSpare) ? good + 1 : 0;
            if (good < 5) continue;  // it has to stay away
            justFixed = true;
            g.tickOff(kSpareInList);
            return tell("FIXED. There is one Fully Catered now, and you can play it. Save to a NEW slot from the pause menu.");
        }
        failed();
    }
    // Nobody knows what the story is now. So until the game is closed nothing more is tried, and the game doesn't save by
    // itself. Someone who missed the message must not play for hours like that: it comes back every two minutes.
    void failed() { gaveUp = true, pause = 0, stayOut(); }
    void stayOut() {
        const bool held = hold(30000);
        g.dropSaves();  // or the hook would make them when the hold ends
        if (pause-- > 0) return;
        pause = 120;
        const std::string s = std::string("Fully Catered is duplicated in this save, and I couldn't fix it. Close the game "
                                          "without saving, start it again and load this save first.") +
                              (held ? " Until then the game doesn't autosave." : "");
        note("> " + s), g.say(s);
    }
    bool hold(uint32_t ms) { return g.holdSaves(ms) || (note("the game's autosave can't be held here"), false); }

    // ViceHook can fail to read the story for a moment
    bool read(std::vector<uint32_t>& nodes) {
        for (int i = 0; i < 20; i++, g.wait(50))
            if (g.activeNodes(nodes) && !nodes.empty()) return true;
        return false;
    }
    static bool has(const std::vector<uint32_t>& nodes, const Mission& m) {
        return std::find(nodes.begin(), nodes.end(), m.node) != nodes.end();
    }

    // Everything is said once, until the duplicate comes or goes
    bool isNew(const std::string& s) {
        if (std::find(told.begin(), told.end(), s) != told.end()) return false;
        return told.push_back(s), true;
    }
    void note(const std::string& s) { if (isNew(s)) g.log(s); }
    void tell(const std::string& s) { if (isNew(s)) g.log("> " + s), g.say(s); }

    Game& g;
    bool was = false, justFixed = false, gaveUp = false;
    int calm = 0, pause = 0;  // seconds
    std::vector<std::string> told;
};

}  // namespace unfuck
