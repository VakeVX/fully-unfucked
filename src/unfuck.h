// SPDX-License-Identifier: GPL-3.0-or-later
// Fully Unfucked: finds the duplicated "Fully Catered" mission in the loaded save and offers to fix it.
// This file is all the logic, with no Windows and no ViceHook in it, so tests/test_unfuck.cpp runs it anywhere.
// plugin.cpp connects it to ViceHook. What it does and why: docs/how-it-works.md.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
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

// Why ViceHook refused, short enough for a message: its last line, without the tail that says nothing was done.
inline std::string reasonOf(const std::string& answer) {
    const size_t end = answer.find_last_not_of("\r\n \t");
    if (end == std::string::npos) return "";
    const size_t line = answer.find_last_of('\n', end);
    std::string s = answer.substr(line == std::string::npos ? 0 : line + 1, end - (line == std::string::npos ? 0 : line + 1) + 1);
    if (s.compare(0, 7, "error: ") == 0) s.erase(0, 7);
    for (const char* tail : {": refused", ", nothing done", "; try again"}) s = s.substr(0, s.find(tail));
    for (char& c : s)
        if (c < 0x20 || c > 0x7E) c = ' ';  // hudHint takes no control characters
    return s.size() > 100 ? s.substr(0, 100) + "..." : s;
}

enum class Roam { Yes, No, Unknown };

// What the logic needs from the outside. All of it is called on the game's script thread.
struct Game {
    virtual ~Game() = default;
    virtual uint64_t now() = 0;                             // ms
    virtual void frame() = 0;                               // gives the game one frame
    virtual bool upPressed() = 0;                           // PAGE UP went down since the last call
    virtual bool downPressed() = 0;                         // PAGE DOWN, the same
    // These two are expensive with ViceHook: each searches the script heaps, up to 0.3 s in a long session.
    virtual bool activeNodes(std::vector<uint32_t>& out) = 0;   // false: the story can't be read
    virtual Roam freeRoam() = 0;                            // Unknown is common: ViceHook can't tell in every frame
    virtual bool screenVisible() = 0;                       // not faded out, as it is while a save loads
    virtual Pass pass(uint32_t node, std::string& reason) = 0;  // ends the mission as "completed"; may take some frames
    virtual bool holdSaves(uint32_t ms) = 0;                // false: this hook can't
    virtual void dropSaves() = 0;                           // forgets the saves that wait for the hold to end
    virtual bool autosaveRunning() = 0;
    virtual void tickOffInList(uint32_t content) = 0;
    virtual bool hint(const std::string& text, int seconds) = 0;    // false: this hook has no hint box
    virtual bool hintVisible() = 0;                         // the game shows the hint now; it may let it wait
    virtual void closeHint() = 0;
    virtual void notify(const std::string& text) = 0;       // instead of a hint: goes by itself after 4.5 s
    virtual int mark() = 0;                                 // a number that outlives a reload of the plugins, but not
    virtual void setMark(int value) = 0;                    // the game. 0 at first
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
        if (!started) start();
        if (g.upPressed()) pageUp();
        else if (g.downPressed()) pageDown();
        if (unconfirmed) {
            if (!open && g.now() >= nextWarning) warn();
        } else {
            watchScreen();
            if (g.now() >= nextLook) look();
            announce();
        }
        step();
    }

private:
    struct Look {
        State state = State::Unreadable;
        bool first = false, second = false, third = false;
        size_t count = 0;
        bool gone() const { return state != State::Unreadable && !first && !second && !third; }
        bool same(const Look& o) const {
            return state == o.state && first == o.first && second == o.second && third == o.third;
        }
    };
    enum class Kind { Prompt, Other };

    void start() {
        started = true, born = since = g.now();
        if (const int m = g.mark()) unconfirmed = holding = true, holdFailed = m == 2;
    }

    // ---- The story ----

    Look diagnose() {
        Look l;
        std::vector<uint32_t> ids;
        if (!g.activeNodes(ids) || ids.empty()) return l;
        for (uint32_t id : ids) {
            l.first |= id == kAfterCloseSurveillance;
            l.second |= id == kAfterDeliveryMethod;
            l.third |= id == kThirdVariant;
        }
        l.count = ids.size();
        const int variants = int(l.first) + int(l.second) + int(l.third);
        l.state = variants < 2 ? State::Healthy : (l.first && l.second && !l.third) ? State::Duplicate : State::Unknown;
        return l;
    }

    // A hook can fail to read the story for a moment, so an action asks for up to a second before it believes that.
    Look diagnoseSurely() {
        Look l = diagnose();
        for (const uint64_t end = g.now() + 1000; l.state == State::Unreadable && g.now() < end;) wait(50), l = diagnose();
        return l;
    }

    // The same for a mission. A hook that can't tell for a second counts as free roam: the pass itself checks again.
    bool inMission() {
        Roam r = g.freeRoam();
        for (const uint64_t end = g.now() + 1000; r == Roam::Unknown && g.now() < end;) wait(50), r = g.freeRoam();
        return r == Roam::No;
    }

    // A save that loads fades the screen out. So does a death: a fade only says that the story is worth reading again.
    void watchScreen() {
        if (g.now() < nextScreen) return;
        nextScreen = g.now() + 250;
        const bool visible = g.screenVisible();
        fadeCheckWorks |= visible;
        if (visible && !quietSince) quietSince = g.now(), nextLook = g.now(), seenTimes = 0;
        if (!visible) quietSince = 0;
    }
    bool faded() { return fadeCheckWorks && !g.screenVisible(); }

    // Reads the loaded save's story. The same answer twice settles it, and then it's left alone until the next fade, or
    // for five minutes: reading it often would make the game stutter. "Can't be read" takes four times, about ten
    // seconds: a hook fails for a moment now and then, and that's no other save.
    void look() {
        const uint64_t begin = g.now();
        const State s = diagnose().state;
        const uint64_t cost = g.now() - begin;
        seenTimes = s == seen ? seenTimes + 1 : 1;
        seen = s;
        const bool settled = seenTimes >= (s == State::Unreadable ? 4 : 2);
        const uint64_t soon = cost * 50 > 3000 ? cost * 50 : 3000;
        nextLook = g.now() + (settled && s != State::Unreadable && quietSince ? 300000 : soon);
        if (!settled || s == told) return;
        settle(s);
        g.log(s == State::Duplicate ? "this save: DUPLICATE" : s == State::Unknown ? "this save: unknown duplicate"
              : s == State::Healthy ? "this save: no duplicate" : "no story save loaded");
    }

    // The story is in another state now. One worth a message gets it once: only the next change brings it back.
    void settle(State s) {
        told = s, since = g.now(), nextAsk = 0;
        pending = s == State::Duplicate || s == State::Unknown;
        if (s == State::Healthy) firstResult = true;
    }

    // Says it by itself, once the screen has been visible for 15 seconds and no mission runs.
    void announce() {
        if (!pending || open || g.now() < nextAsk) return;
        // Should the fade check never say "visible", a minute is enough: the message must not be lost
        if (quietSince ? g.now() - quietSince < 15000 : fadeCheckWorks || g.now() - since < 60000) return;
        nextAsk = g.now() + 30000;
        if (g.freeRoam() == Roam::No) return;
        if (diagnoseSurely().state != told) return void(nextLook = 0);  // another save by now: look again first
        sayFound();
    }
    void sayFound() {
        pending = false, firstResult = true;
        if (told == State::Duplicate)
            say("Fully Catered is duplicated in this save. PAGE UP: fix it. Otherwise this goes away by itself.", 20,
                Kind::Prompt);
        else say("Fully Catered is duplicated in a way this fix was never tested on, so I won't touch it. Please open an "
                 "issue with the report. PAGE UP: close.", 15);
    }

    // ---- The keys: docs/how-it-works.md has their table ----

    // Only for what is on the screen. The first half second doesn't count: that press was meant for something else.
    void pageUp() {
        if (!open || g.now() - saidAt < 500) return;
        if (kind == Kind::Prompt) fix();
        else close();
    }

    // Reads the story now and tells the result. Never fixes.
    void pageDown() {
        if (g.now() < nextDown || (!firstResult && !unconfirmed && g.now() - born < 60000)) return;
        if (unconfirmed) warn();
        else answer();
        nextDown = g.now() + 5000;
    }
    void answer() {
        const State s = diagnoseSurely().state;
        if (s == State::Unreadable) return say("I can't read the story. Load a story save first (build 1.0.2.1). PAGE UP: "
                                               "close.", 8);
        if (s != told) settle(s);
        const bool mission = inMission();
        if (s == State::Healthy)
            return say(std::string(mission ? "A mission is running. " : "") + "This save doesn't have the Fully Catered "
                       "bug. Nothing to fix. PAGE UP: close.", 8);
        if (s == State::Duplicate && mission)
            return say("A mission is running. Fully Catered is duplicated in this save: finish the mission or quit it, then "
                       "press PAGE DOWN again. PAGE UP: close.", 12);
        sayFound();
    }

    // ---- Messages ----

    void say(const std::string& s, int seconds, Kind k = Kind::Other) {
        if (s != text) g.log("> " + s);  // a warning that comes back is one line
        close();
        open = true, kind = k, text = s, life = static_cast<uint64_t>(seconds) * 1000, saidAt = g.now();
        boxed = g.hint(s, seconds);
        until = boxed ? 0 : saidAt + life;  // a hint may have to wait: its time starts when it's seen
        if (!boxed) g.notify(s), nextNote = saidAt + 5000;
    }
    void close() {
        if (open && boxed) g.closeHint();
        open = false;
    }
    void watchMessage() {
        if (!open) return;
        const uint64_t t = g.now();
        if (!until && (g.hintVisible() || t >= saidAt + 10000)) until = t + life;
        if (until && t >= until) return close();
        if (!boxed && t >= nextNote && t + 4500 <= until) g.notify(text), nextNote = t + 5000;
    }

    // ---- The fix ----

    // Gives the game a frame. What has to go on in every one of them happens here, during a fix too.
    void step() {
        if (holding) hold();
        watchMessage();
        if (fixing && !open) say(kWorking, 60);
        g.frame();
    }
    void wait(uint64_t ms) {
        for (const uint64_t end = g.now() + ms; g.now() < end;) step();
    }

    // The game's own saves wait. A save from the pause menu can't be held.
    void hold() {
        if (g.now() < nextHold) return;
        if (g.holdSaves(1000)) {
            if (unconfirmed) g.dropSaves();  // or the hook would make them when the hold ends
            return;
        }
        if (!holdFailed) g.log("holdGameSaves failed: the game's autosave can't be held here");
        holdFailed = true, nextHold = g.now() + 60000;
    }

    void fix() {
        fixing = true;
        say(kWorking, 60);
        run();
        fixing = false, holding = unconfirmed;
        g.upPressed(), g.downPressed();  // pressed meanwhile: dropped
        nextLook = 0;
    }

    void run() {
        // An autosave that is being written goes first: it must not catch the story halfway
        for (int i = 0; i < 120 && g.autosaveRunning(); i++) wait(250);
        holding = true, holdFailed = false, nextHold = 0;
        hold();

        const Look was = diagnoseSurely();
        if (was.state != State::Duplicate) return refused("the story changed meanwhile");
        Pass answer = Pass::TryAgain;
        std::string reason;
        for (const uint64_t end = g.now() + 10000; answer == Pass::TryAgain && g.now() < end;) {
            if (faded()) return refused("the screen faded out");
            answer = g.pass(kAfterCloseSurveillance, reason);  // the hook checks for a mission itself, in the same frame
            if (answer == Pass::TryAgain) wait(50);
        }
        if (answer == Pass::Mission) return refused("a mission is running");
        if (answer == Pass::TryAgain) reason = "the game gave no moment for it in 10 seconds";

        // The answer doesn't make it a fix. What counts is what the story does next: every variant must be gone.
        const bool ran = answer == Pass::Delivered || answer == Pass::Unsure;
        bool unclear = false;  // a fade, or a story that jumps: this may be another save by now, or only a death
        Look l;
        for (const uint64_t end = g.now() + 10000; g.now() < end && !unclear && !l.gone();) {
            wait(500);
            l = diagnoseSurely();
            const long long jump = static_cast<long long>(l.count) - static_cast<long long>(was.count);
            unclear = faded() || l.state == State::Unreadable || std::llabs(jump) > 100;
        }
        if (unclear) l = lookAfterFade();
        if (l.gone()) {
            seen = State::Healthy, settle(State::Healthy);  // from here a broken save is a change again
            if (unclear || !ran)
                return say("This save doesn't have the duplicate now. If you didn't load another save, the fix worked: save "
                           "to a NEW slot.", 30);
            // Cosmetic: ticks the mission off in the list, as the game does at a mission's end. The fix is already done.
            g.tickOffInList(kPassedContent);
            return say("FIXED. Now save to a NEW slot from the pause menu. PAGE UP: close.", 15);
        }
        // "Refused" with one copy less is not a refusal
        if (!ran && (unclear || (l.first == was.first && l.second == was.second))) return refused(reason);
        unconfirmed = true;
        g.setMark(holdFailed ? 2 : 1);
        warn();
    }

    // Waits for the screen, for two minutes at most, and reads the story until it says the same twice.
    Look lookAfterFade() {
        Look last;
        for (const uint64_t end = g.now() + 120000; g.now() < end;) {
            wait(faded() ? 250 : 3000);
            if (faded()) { last = Look(); continue; }
            const Look l = diagnoseSurely();
            if (l.state != State::Unreadable && l.same(last)) return l;
            last = l;
        }
        return last;
    }

    void refused(const std::string& reason) {
        say("The fix didn't start and nothing changed. PAGE UP: close. PAGE DOWN: check again." +
            (reason.empty() ? "" : " Reason: " + reason + "."), 20);
    }

    // Nobody knows what the story is now, and nothing here can tell when it's safe again: a death fades the screen like a
    // load does. So this lasts until the game is closed. Never seen in game.
    void warn() {
        nextWarning = g.now() + 60000;
        say(std::string("The fix ran but I couldn't confirm it. Do NOT save. Close the game, start it again and load your "
                        "save.") + (holdFailed ? " The game may have autosaved: don't load the autosave." : ""), 30);
    }

    static constexpr const char* kWorking =
        "Working on it. This can take up to a minute. Don't save, load or start a mission.";

    Game& g;
    bool started = false, firstResult = false;
    uint64_t born = 0, nextDown = 0;
    // the story
    State seen = State::Unreadable, told = State::Unreadable;
    int seenTimes = 0;
    bool pending = false, fadeCheckWorks = false;
    uint64_t nextLook = 0, nextScreen = 0, nextAsk = 0, since = 0, quietSince = 0;
    // the message on the screen
    bool open = false, boxed = false;
    Kind kind = Kind::Other;
    std::string text;
    uint64_t saidAt = 0, life = 0, until = 0, nextNote = 0;
    // the fix
    bool fixing = false, holding = false, holdFailed = false, unconfirmed = false;
    uint64_t nextHold = 0, nextWarning = 0;
};

}  // namespace unfuck
