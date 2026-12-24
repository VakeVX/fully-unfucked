// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for src/unfuck.h, on a stand-in game. Run: g++ -std=c++17 -Wall -Wextra -o t tests/test_unfuck.cpp && ./t
// The .asi itself, in a stand-in ViceHook.dll: tests/windows.bat.
#include "../src/unfuck.h"

#include <functional>
#include <map>

using namespace unfuck;
static int failed;
constexpr uint32_t kTeamBuilding = 0x23DCA5C3;  // a node that has nothing to do with the bug
constexpr uint64_t kNever = ~0ull;
#define CHECK(c) do { if (!(c)) { failed++; printf("  FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const char* const kGood = "calling the result handler\nthe handler returned. queued port\n"
                                 "not sent: Discovery bit and stats-bus messages (the content name hash is unknown)";
static const char* const kPromptText =
    "Fully Catered is duplicated in this save. PAGE UP: fix it. Otherwise this goes away by itself.";
static const char* const kRefusedText =
    "The fix didn't start and nothing changed. PAGE UP: close. PAGE DOWN: check again.";
static const char* const kUnconfirmedText =
    "The fix ran but I couldn't confirm it. Do NOT save. Close the game, start it again and load your save.";
static const char* const kAutosavedText = "The game may have autosaved: don't load the autosave.";
static const char* const kGoneText = "This save doesn't have the duplicate now. If you didn't load another save, the fix "
                                     "worked: save to a NEW slot.";

struct Fake : Game {
    uint64_t t = 1000;
    bool readable = true, visible = true, saving = false, up = false, down = false;
    std::vector<uint32_t> nodes, after;
    Roam roam = Roam::Yes;
    int passes = 0, held = 0, dropped = 0, reads = 0, blind = 0;  // blind: so many reads fail, then it reads again
    uint64_t cost = 0;                                            // what one read of the story takes
    std::vector<uint32_t> ticked;
    std::vector<std::string> lines;
    std::string why;                                              // the reason a refused pass gives
    std::function<Pass()> answer = [this] { in(500, [this] { nodes = after; }); return Pass::Delivered; };
    // Messages: every text said, and what is on the screen now
    std::vector<std::string> said_;
    std::string screen;
    uint64_t hintAt = 0, delay = 0;   // the game shows a hint so long after it got it; kNever: it never says so
    bool box = true, holds = true;    // the hook has a hint box; the hook can hold the saves
    std::vector<uint64_t> notes;      // when the short notifications came
    int kept = 0;                     // the mark that outlives a reload of the plugins
    bool lastWasHold = false;
    std::multimap<uint64_t, std::function<void()>> later;

    void in(uint64_t ms, std::function<void()> f) { later.emplace(t + ms, std::move(f)); }
    uint64_t now() override { return t; }
    void frame() override {
        t += 16;
        while (!later.empty() && later.begin()->first <= t) {
            const auto f = later.begin()->second;
            later.erase(later.begin());
            f();
        }
    }
    bool upPressed() override { const bool k = up; up = false; return k; }
    bool downPressed() override { const bool k = down; down = false; return k; }
    bool screenVisible() override { return visible; }
    bool activeNodes(std::vector<uint32_t>& out) override {
        reads++, t += cost;
        if (blind > 0) return blind--, false;
        if (readable) out = nodes;
        return readable;
    }
    Roam freeRoam() override { reads++, t += cost; return roam; }
    Pass pass(uint32_t n, std::string& reason) override {
        CHECK(n == 0xD9573744);
        passes++, reason = why;
        return answer();
    }
    bool holdSaves(uint32_t ms) override { CHECK(ms >= 100); held++, lastWasHold = true; return holds; }
    void dropSaves() override { CHECK(lastWasHold); dropped++, lastWasHold = false; }  // right after a hold
    bool autosaveRunning() override { return saving; }
    void tickOffInList(uint32_t c) override { ticked.push_back(c); }
    static void checkText(const std::string& s) {
        CHECK(!s.empty() && s.size() <= 255);  // hudHint's limit
        for (char c : s) CHECK(c >= 0x20 && c < 0x7F);
    }
    bool hint(const std::string& s, int sec) override {
        checkText(s);
        CHECK(sec > 0 && sec <= 60);
        CHECK(screen.empty());  // the one before was closed
        said_.push_back(s), screen = s, hintAt = t;
        return box;
    }
    bool hintVisible() override { return delay != kNever && t >= hintAt + delay; }
    void closeHint() override { CHECK(box); screen.clear(); }
    void notify(const std::string& s) override { CHECK(!box); checkText(s); notes.push_back(t), screen.clear(); }
    int mark() override { return kept; }
    void setMark(int m) override { kept = m; }
    void log(const std::string& s) override { lines.push_back(s); }

    int said(const std::string& text) const {
        int n = 0;
        for (auto& h : said_) n += h.find(text) != std::string::npos;
        return n;
    }
    bool shows(const std::string& text) const { return screen.find(text) != std::string::npos; }
    int logged(const std::string& text) const {
        int n = 0;
        for (auto& l : lines) n += l.find(text) != std::string::npos;
        return n;
    }
};
static std::vector<uint32_t> story(std::vector<uint32_t> v) {
    for (uint32_t i = 1; i <= 900; i++) v.push_back(i);
    return v;
}
struct Run {
    Fake g;
    Unfuck mod{g};
    explicit Run(std::vector<uint32_t> n) { g.nodes = story(n), g.after = story({kTeamBuilding}); }
    void seconds(double s) { for (const uint64_t end = g.t + static_cast<uint64_t>(s * 1000); g.t < end;) mod.tick(); }
    void up() { g.up = true; mod.tick(); }
    void down() { g.down = true; mod.tick(); }
    void prompt() { seconds(25); CHECK(g.shows(kPromptText)); }  // the prompt has come by itself
    void fix() { prompt(); up(); }
    // A fade that ends after so long. What the story is then is up to the caller
    void fade(double s) { g.visible = false; seconds(s); g.visible = true; }
};
constexpr uint32_t A = kAfterCloseSurveillance, B = kAfterDeliveryMethod, C = kThirdVariant;
using Nodes = std::vector<uint32_t>;

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        // ---- The keys, one test for each line of their table --------------------------------------------------------
        {"PAGE UP on the prompt starts the fix", [] {
            Run r({A, B}); r.prompt(); CHECK(r.g.passes == 0);
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED"));
        }},
        {"PAGE UP on any other message closes it", [] {
            Run r({A, B}); r.fix(); r.seconds(1); CHECK(r.g.shows("FIXED"));
            r.up(); CHECK(r.g.screen.empty()); CHECK(r.g.passes == 1);
            Run h({}); h.seconds(20); h.down(); CHECK(h.g.shows("Nothing to fix"));
            h.seconds(1); h.up(); CHECK(h.g.screen.empty()); CHECK(h.g.said_.size() == 1);
        }},
        {"PAGE UP without a message does nothing: no message, no look at the story", [] {
            for (const Nodes& n : {Nodes{}, Nodes{A, B}}) {
                Run r(n); r.seconds(60); CHECK(r.g.screen.empty());
                const size_t said = r.g.said_.size(); const int reads = r.g.reads;
                for (int i = 0; i < 10; i++) r.up(), r.seconds(1);
                CHECK(r.g.said_.size() == said); CHECK(r.g.reads == reads); CHECK(r.g.passes == 0);
            }
        }},
        {"PAGE UP is ignored in the first half second of a message", [] {
            Run r({A, B}); while (r.g.screen.empty()) r.mod.tick();
            r.up(); CHECK(r.g.passes == 0); r.seconds(0.3); r.up(); CHECK(r.g.passes == 0); CHECK(r.g.shows(kPromptText));
            r.seconds(0.3); r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED"));
            r.up(); CHECK(r.g.shows("FIXED")); r.seconds(0.6); r.up(); CHECK(r.g.screen.empty());
        }},
        {"PAGE DOWN shows the prompt again and never fixes, in any roam or fade", [] {
            for (Roam roam : {Roam::Yes, Roam::Unknown})
                for (bool visible : {true, false}) {
                    Run r({A, B}); r.seconds(60); CHECK(r.g.screen.empty());
                    r.g.roam = roam; r.g.visible = visible;
                    r.down(); CHECK(r.g.shows(kPromptText)); CHECK(r.g.passes == 0);
                    r.seconds(6); r.down(); CHECK(r.g.shows(kPromptText)); CHECK(r.g.passes == 0);
                }
            Run r({A, B}); r.seconds(60); r.down(); r.seconds(1); r.up(); CHECK(r.g.shows("FIXED"));
        }},
        {"PAGE DOWN tells the result when there is nothing to prompt for", [] {
            Run h({kTeamBuilding}); h.seconds(20); h.down(); CHECK(h.g.shows("Nothing to fix"));
            for (const Nodes& n : {Nodes{A, C}, Nodes{B, C}, Nodes{A, B, C}}) {
                Run u(n); u.seconds(60); u.down(); CHECK(u.g.shows("never tested")); CHECK(u.g.shows("open an issue"));
                u.seconds(1); u.up(); CHECK(u.g.passes == 0);
            }
            Run m({}); m.g.readable = false; m.seconds(61); m.down(); CHECK(m.g.shows("can't read the story"));
        }},
        {"PAGE DOWN during a mission says so, and PAGE UP then only closes", [] {
            Run r({A, B}); r.g.roam = Roam::No; r.seconds(61); CHECK(r.g.said_.empty());
            r.down(); CHECK(r.g.shows("A mission is running")); CHECK(!r.g.shows(kPromptText));
            r.seconds(1); r.up(); CHECK(r.g.screen.empty()); CHECK(r.g.passes == 0);
            r.g.roam = Roam::Yes; r.seconds(40); CHECK(r.g.said(kPromptText) == 1);  // the prompt is still to come
            Run h({}); h.seconds(20); h.g.roam = Roam::No; h.down(); CHECK(h.g.shows("A mission is running"));
        }},
        {"PAGE DOWN is ignored when the game starts, until the first result or for 60 seconds", [] {
            Run h({}); h.seconds(1); h.down(); CHECK(h.g.said_.empty());
            h.seconds(5); h.down(); CHECK(h.g.shows("Nothing to fix"));
            Run b({A, B}); b.seconds(5); b.down(); CHECK(b.g.said_.empty()); b.prompt();
            b.down(); CHECK(b.g.said(kPromptText) == 2);
            Run m({}); m.g.readable = false; m.seconds(50); m.down(); CHECK(m.g.said_.empty());
            m.seconds(11); m.down(); CHECK(m.g.said_.size() == 1);
        }},
        {"PAGE DOWN works right after a fade", [] {
            Run r({}); r.seconds(20); r.fade(5); r.mod.tick(); r.down(); CHECK(r.g.shows("Nothing to fix"));
        }},
        {"PAGE DOWN is ignored for 5 seconds after each use, and a press then is not kept for later", [] {
            Run r({}); r.seconds(20); r.down(); CHECK(r.g.said_.size() == 1);
            r.seconds(4); r.down(); r.seconds(3); CHECK(r.g.said_.size() == 1);
            r.down(); CHECK(r.g.said_.size() == 2);
        }},
        {"both keys are ignored during the fix, and not kept for after it", [] {
            Run r({A, B}); r.prompt();
            r.g.answer = [&] {
                CHECK(r.g.shows("Working on it"));
                for (uint64_t ms = 50; ms < 2000; ms += 100) r.g.in(ms, [&] { r.g.up = r.g.down = true; });
                r.g.in(1800, [&] { CHECK(r.g.shows("Working on it")); r.g.nodes = r.g.after; });
                return Pass::Delivered;
            };
            r.up(); r.seconds(3); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED")); CHECK(r.g.said_.size() == 3);
        }},

        // ---- The prompt ---------------------------------------------------------------------------------------------
        {"the prompt comes by itself after 15 quiet seconds, stays for 20 and doesn't come back", [] {
            Run r({A, B}); r.seconds(15); CHECK(r.g.said_.empty());
            while (r.g.screen.empty()) r.mod.tick();
            CHECK(r.g.screen == kPromptText);
            r.seconds(19.5); CHECK(r.g.screen == kPromptText); r.seconds(1); CHECK(r.g.screen.empty());
            r.seconds(3600); CHECK(r.g.said_.size() == 1); CHECK(r.g.passes == 0); CHECK(r.g.held == 0);
        }},
        {"the prompt waits for the screen and for free roam", [] {
            Run r({A, B}); r.g.visible = false; r.seconds(40); CHECK(r.g.said_.empty());
            r.g.visible = true; r.seconds(12); CHECK(r.g.said_.empty()); r.seconds(9); CHECK(r.g.said_.size() == 1);
            Run m({A, B}); m.g.roam = Roam::No; m.seconds(200); CHECK(m.g.said_.empty());
            m.g.roam = Roam::Yes; m.seconds(40); CHECK(m.g.said(kPromptText) == 1);
            Run w({A, B}); w.g.visible = false; w.seconds(90); CHECK(w.g.said_.size() == 1);  // a fade check that's wrong
        }},
        {"fades without a change of the story don't bring the prompt back", [] {
            Run r({A, B}); r.prompt();
            for (int i = 0; i < 5; i++) r.fade(6), r.seconds(60);
            CHECK(r.g.said_.size() == 1);
        }},
        {"a story that can't be read for moments is not a change; one that can't for long is", [] {
            Run r({A, B}); r.prompt(); r.seconds(20);
            r.g.visible = false; r.seconds(2); r.g.readable = false; r.g.visible = true; r.seconds(5);
            r.g.readable = true; r.seconds(120); CHECK(r.g.said_.size() == 1);
            r.fade(2); r.g.readable = false; r.seconds(30); r.g.readable = true; r.seconds(60);
            CHECK(r.g.said(kPromptText) == 2);
        }},
        {"after FIXED, loading the broken save again brings the prompt back, however soon", [] {
            for (double wait : {0.1, 60.0}) {
                Run r({A, B}); r.fix(); CHECK(r.g.shows("FIXED")); r.seconds(wait);
                r.g.visible = false; r.seconds(wait / 12); r.g.nodes = story({A, B}); r.seconds(5); r.g.visible = true;
                r.seconds(40); CHECK(r.g.said(kPromptText) == 2);
            }
        }},
        {"a broken save loaded after a healthy or an unknown one is noticed after its fade", [] {
            for (const Nodes& n : {Nodes{}, Nodes{A, C}}) {
                Run r(n); r.seconds(100); CHECK(r.g.said(kPromptText) == 0);
                r.g.visible = false; r.seconds(5); r.g.nodes = story({A, B}); r.g.visible = true;
                r.seconds(25); CHECK(r.g.said(kPromptText) == 1);
            }
        }},
        {"a first read after a fade that still tells the old story doesn't delay the prompt", [] {
            Run r({}); r.seconds(100);
            r.g.visible = false; r.seconds(5); r.g.visible = true;
            r.g.in(400, [&] { r.g.nodes = story({A, B}); });
            r.seconds(40); CHECK(r.g.said(kPromptText) == 1);
        }},
        {"a healthy save loaded after a broken one is never called broken, also while it loads", [] {
            for (uint64_t cost : {0, 100, 300}) {
                Run r({A, B}); r.g.cost = cost; r.g.roam = Roam::No; r.seconds(70); CHECK(r.g.said_.empty());
                r.g.roam = Roam::Yes; r.g.visible = false; r.seconds(40); CHECK(r.g.said_.empty());
                r.g.nodes = story({}); r.g.visible = true; r.seconds(400); CHECK(r.g.said_.empty());
            }
        }},
        {"healthy saves and the main menu stay silent", [] {
            for (const Nodes& n : {Nodes{}, Nodes{A}, Nodes{B}, Nodes{C}, Nodes{kTeamBuilding}}) {
                Run r(n); r.seconds(90); CHECK(r.g.said_.empty());
            }
            Run r({A, B}); r.g.readable = false; r.seconds(90); CHECK(r.g.said_.empty());
            Run s({A, B}); s.seconds(2); s.g.readable = false; s.seconds(20); CHECK(s.g.said_.empty());
        }},
        {"an unknown combination is told once and never passed", [] {
            Run r({A, C}); r.seconds(600); CHECK(r.g.said("never tested") == 1); CHECK(r.g.said_.size() == 1);
            CHECK(r.g.passes == 0);
        }},
        {"the story is read a few times, then left alone, also when a read takes 0.3 s", [] {
            for (uint64_t cost : {0, 300})
                for (bool broken : {false, true}) {
                    Run r(broken ? Nodes{A, B} : Nodes{}); r.g.cost = cost;
                    r.seconds(60); CHECK(r.g.reads <= 5);
                    r.g.reads = 0; r.seconds(3600); CHECK(r.g.reads <= 13);
                }
            Run menu({}); menu.g.readable = false; menu.g.cost = 300; menu.seconds(600); CHECK(menu.g.reads <= 45);
        }},

        // ---- How messages are shown ---------------------------------------------------------------------------------
        {"the 20 seconds start when the game shows the message, after 10 seconds at the latest", [] {
            Run r({A, B}); r.g.delay = 6000; r.prompt(); CHECK(r.g.t - r.g.hintAt < 11000);
            while (r.g.t < r.g.hintAt + 25500) r.mod.tick();
            CHECK(r.g.shows(kPromptText)); r.seconds(1); CHECK(r.g.screen.empty());
            Run n({A, B}); n.g.delay = kNever; n.prompt();
            while (n.g.t < n.g.hintAt + 29500) n.mod.tick();
            CHECK(n.g.shows(kPromptText)); n.seconds(1); CHECK(n.g.screen.empty());
        }},
        {"PAGE UP works also when the game never says that the message is visible", [] {
            Run r({A, B}); r.g.delay = kNever; r.prompt(); r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED"));
            r.seconds(1); r.up(); CHECK(r.g.screen.empty());
        }},
        {"without a hint box the short notification is repeated for as long as the message is valid", [] {
            Run r({A, B}); r.g.box = false; while (r.g.notes.empty()) r.mod.tick();
            const uint64_t first = r.g.notes[0]; r.seconds(60);
            CHECK(r.g.notes.size() == 4); CHECK(r.g.notes.back() - first >= 14000 && r.g.notes.back() - first <= 15600);
            Run p({A, B}); p.g.box = false; while (p.g.notes.size() < 2) p.mod.tick();
            p.up(); CHECK(p.g.passes == 1); CHECK(p.g.said("FIXED") == 1);  // 6 s after the first one it's still the prompt
            const size_t n = p.g.notes.size(); p.seconds(1); p.up(); p.seconds(60); CHECK(p.g.notes.size() == n);
            Run m({A, B}); m.g.box = false; m.g.roam = Roam::No; m.seconds(61); m.down(); m.seconds(60);
            CHECK(m.g.notes.size() == 2);  // 12 seconds: a third one would stay on the screen after it
        }},

        // ---- The fix ------------------------------------------------------------------------------------------------
        {"a confirmed fix: one pass, list ticked off, saves held meanwhile and freed", [] {
            Run r({A, B}); r.fix();
            CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED")); CHECK(r.g.shows("NEW slot"));
            CHECK(r.g.ticked == Nodes{kPassedContent}); CHECK(r.g.held > 0); CHECK(r.g.dropped == 0);
            r.g.held = 0; r.seconds(5); CHECK(r.g.held == 0);
        }},
        {"a pass that can't be done right now is retried", [] {
            Run r({A, B}); r.prompt();
            r.g.answer = [&] {
                if (r.g.passes < 4) return Pass::TryAgain;
                r.g.in(500, [&] { r.g.nodes = r.g.after; }); return Pass::Delivered;
            };
            r.up(); CHECK(r.g.passes == 4); CHECK(r.g.shows("FIXED"));
        }},
        {"a story that can't be read for a moment doesn't spoil anything", [] {
            Run r({A, B}); r.prompt(); r.g.blind = 5;
            r.g.answer = [&] { r.g.blind = 10; r.g.in(500, [&] { r.g.nodes = r.g.after; }); return Pass::Delivered; };
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED"));
        }},
        {"a running autosave goes first; one that never ends doesn't block for good", [] {
            Run r({A, B}); r.prompt(); r.g.saving = true; const uint64_t t0 = r.g.t;
            r.g.answer = [&] { CHECK(r.g.t - t0 > 29000); r.g.in(500, [&] { r.g.nodes = r.g.after; }); return Pass::Delivered; };
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED"));
        }},
        {"FIXED needs all three variants gone", [] {
            Run r({A, B}); r.prompt(); r.g.after = story({C}); r.up(); CHECK(r.g.said("FIXED") == 0);
            CHECK(r.g.shows(kUnconfirmedText)); CHECK(r.g.ticked.empty());
        }},

        // ---- A fix that didn't start --------------------------------------------------------------------------------
        {"a refusal says nothing changed and why, frees the saves, and PAGE DOWN brings the prompt back", [] {
            Run r({A, B}); r.prompt(); r.g.why = "the flow controller is busy"; r.g.answer = [] { return Pass::Refused; };
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows(kRefusedText)); CHECK(r.g.shows("the flow controller is busy"));
            CHECK(r.g.ticked.empty()); CHECK(r.g.dropped == 0); r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
            r.up(); CHECK(r.g.screen.empty()); r.seconds(600); CHECK(r.g.said(kPromptText) == 1);
            r.down(); CHECK(r.g.shows(kPromptText));
        }},
        {"a mission in progress is the reason", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::Mission; }; r.up();
            CHECK(r.g.passes == 1); CHECK(r.g.shows(kRefusedText)); CHECK(r.g.shows("a mission is running"));
            CHECK(r.g.ticked.empty()); r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"a pass that never finds its frame gives up", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::TryAgain; };
            r.up(); CHECK(r.g.passes > 100); CHECK(r.g.shows(kRefusedText)); CHECK(r.g.shows("10 seconds"));
            r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"a fade while the pass waits for its frame stops it", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [&] { r.g.visible = false; return Pass::TryAgain; };
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows(kRefusedText)); CHECK(r.g.shows("faded out"));
        }},
        {"another story behind the prompt is never passed", [] {
            Run r({A, B}); r.prompt(); r.g.nodes = story({}); r.up();
            CHECK(r.g.passes == 0); CHECK(r.g.shows(kRefusedText)); CHECK(r.g.shows("the story changed"));
        }},
        {"a refusal is not believed when a copy went away all the same", [] {
            Run r({A, B}); r.prompt(); r.g.after = story({B});
            r.g.answer = [&] { r.g.in(500, [&] { r.g.nodes = r.g.after; }); return Pass::Refused; };
            r.up(); CHECK(r.g.said(kRefusedText) == 0); CHECK(r.g.shows(kUnconfirmedText));
            Run g({A, B}); g.prompt();
            g.g.answer = [&] { g.g.in(500, [&] { g.g.nodes = g.g.after; }); return Pass::Refused; };
            g.up(); CHECK(g.g.shows(kGoneText)); CHECK(g.g.ticked.empty());
        }},

        // ---- A fade during the check --------------------------------------------------------------------------------
        {"a fade during the check, and no copy after it: both answers are given, the list isn't touched", [] {
            for (Pass p : {Pass::Delivered, Pass::Unsure, Pass::Refused}) {
                Run r({A, B}); r.prompt();
                r.g.answer = [&, p] {
                    r.g.in(300, [&] { r.g.visible = false; });
                    r.g.in(9000, [&] { r.g.nodes = r.g.after; });
                    r.g.in(20000, [&] { r.g.visible = true; }); return p;
                };
                r.up(); CHECK(r.g.screen == kGoneText); CHECK(r.g.ticked.empty()); CHECK(r.g.said("FIXED") == 0);
                r.g.held = 0; r.seconds(60); CHECK(r.g.held == 0); CHECK(r.g.said("Do NOT save") == 0);
                r.g.visible = false; r.seconds(5); r.g.nodes = story({A, B}); r.g.visible = true;
                r.seconds(40); CHECK(r.g.said(kPromptText) == 2);  // it counts as healthy from here
            }
        }},
        {"a death during the check (a fade, the same story) after a fix that ran: do NOT save", [] {
            for (Pass p : {Pass::Delivered, Pass::Unsure}) {
                Run r({A, B}); r.prompt();
                r.g.answer = [&, p] {
                    r.g.in(2000, [&] { r.g.visible = false; }); r.g.in(8000, [&] { r.g.visible = true; }); return p;
                };
                r.up(); CHECK(r.g.screen == kUnconfirmedText); CHECK(r.g.ticked.empty());
                CHECK(r.g.t > 25000 + 8000);
            }
        }},
        {"a death during the check after a refused fix is a normal refusal", [] {
            Run r({A, B}); r.prompt();
            r.g.answer = [&] {
                r.g.in(2000, [&] { r.g.visible = false; }); r.g.in(8000, [&] { r.g.visible = true; }); return Pass::Refused;
            };
            r.up(); CHECK(r.g.shows(kRefusedText)); r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"a fade that never ends doesn't hold the check for good", [] {
            Run r({A, B}); r.prompt(); const uint64_t t0 = r.g.t;
            r.g.answer = [&] { r.g.visible = false; return Pass::Delivered; };
            r.up(); CHECK(r.g.shows(kUnconfirmedText)); CHECK(r.g.t - t0 > 60000 && r.g.t - t0 < 180000);
        }},
        {"another save that comes without a fade is not taken for a fix", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [&] { r.g.nodes = {1, 2, 3}; return Pass::Delivered; };
            r.up(); CHECK(r.g.screen == kGoneText); CHECK(r.g.ticked.empty());
            Run m({A, B}); m.prompt(); m.g.answer = [&] { m.g.readable = false; return Pass::Delivered; };
            m.up(); CHECK(m.g.shows(kUnconfirmedText)); CHECK(m.g.ticked.empty());
        }},

        // ---- Do NOT save --------------------------------------------------------------------------------------------
        {"an unconfirmed fix: the warning comes back every minute, and PAGE UP only closes it", [] {
            for (Pass p : {Pass::Delivered, Pass::Unsure}) {
                Run r({A, B}); r.prompt(); r.g.answer = [p] { return p; };
                r.up(); CHECK(r.g.screen == kUnconfirmedText); CHECK(r.g.said("FIXED") == 0);
                r.seconds(1); r.up(); CHECK(r.g.screen.empty()); r.seconds(57); CHECK(r.g.screen.empty());
                r.seconds(3); CHECK(r.g.screen == kUnconfirmedText);
                r.seconds(600); CHECK(r.g.said(kUnconfirmedText) >= 11 && r.g.said(kUnconfirmedText) <= 13);
                CHECK(r.g.logged("Do NOT save") == 1);  // the report isn't filled with it
            }
        }},
        {"do NOT save: every round holds the saves and drops the waiting ones, until the game closes", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::Unsure; }; r.up();
            r.seconds(4 * 3600); r.g.held = r.g.dropped = 0;
            for (int i = 0; i < 100; i++) r.mod.tick();
            CHECK(r.g.held == 100); CHECK(r.g.dropped == 100);
        }},
        {"do NOT save: a death, another save or the main menu don't end it", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::Unsure; }; r.up();
            auto stillOn = [&] {
                r.seconds(120); r.g.held = r.g.dropped = 0; const int said = r.g.said(kUnconfirmedText);
                r.seconds(120); CHECK(r.g.held > 1000); CHECK(r.g.dropped == r.g.held);
                CHECK(r.g.said(kUnconfirmedText) >= said + 1); CHECK(r.g.said(kPromptText) == 1);
            };
            r.fade(6); stillOn();                                                       // a death
            r.g.visible = false; r.seconds(5); r.g.nodes = story({}); r.g.visible = true; stillOn();  // a healthy save
            r.g.readable = false; stillOn(); r.g.readable = true;                       // the main menu
            r.g.visible = false; r.seconds(5); r.g.nodes = story({A, B}); r.g.visible = true; stillOn();
        }},
        {"do NOT save: PAGE DOWN repeats the warning, and the fix can't start again", [] {
            for (const Nodes& n : {Nodes{A, B}, Nodes{B}, Nodes{}}) {
                Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::Unsure; }; r.up();
                r.g.nodes = story(n); r.seconds(35); CHECK(r.g.screen.empty());
                r.down(); CHECK(r.g.screen == kUnconfirmedText); r.seconds(1); r.up(); CHECK(r.g.screen.empty());
                r.seconds(300); CHECK(r.g.passes == 1); CHECK(r.g.said("Nothing to fix") == 0);
            }
        }},
        {"do NOT save outlives a reload of the plugins", [] {
            Run r({A, B}); r.prompt(); r.g.answer = [] { return Pass::Unsure; }; r.up(); CHECK(r.g.kept != 0);
            Run again({A, B}); again.g.kept = r.g.kept; again.seconds(2); CHECK(again.g.screen == kUnconfirmedText);
            CHECK(again.g.dropped > 0); again.seconds(300); CHECK(again.g.said(kPromptText) == 0);
            Run ok({A, B}); ok.fix(); CHECK(ok.g.kept == 0);
        }},

        // ---- Saves that can't be held -------------------------------------------------------------------------------
        {"saves that can't be held: in the report, and the fix goes on without another question", [] {
            Run r({A, B}); r.g.holds = false; r.prompt(); CHECK(r.g.held == 0);  // not tried before PAGE UP
            r.up(); CHECK(r.g.passes == 1); CHECK(r.g.shows("FIXED")); CHECK(r.g.logged("holdGameSaves") == 1);
            CHECK(r.g.said("autosaved") == 0); CHECK(r.g.held <= 3);  // VISE logs every failed call: not every frame
        }},
        {"saves that can't be held: only an unconfirmed fix warns of the autosave", [] {
            Run r({A, B}); r.g.holds = false; r.prompt(); r.g.answer = [] { return Pass::Unsure; };
            r.up(); CHECK(r.g.shows(kUnconfirmedText)); CHECK(r.g.shows(kAutosavedText));
            r.seconds(61); CHECK(r.g.said(kAutosavedText) == 2);
            Run again({A, B}); again.g.kept = r.g.kept; again.seconds(1); CHECK(again.g.shows(kAutosavedText));
            Run n({A, B}); n.g.holds = false; n.prompt(); n.g.answer = [] { return Pass::Refused; };
            n.up(); CHECK(n.g.shows(kRefusedText)); CHECK(n.g.said("autosaved") == 0);
        }},

        // ---- What ViceHook answers ----------------------------------------------------------------------------------
        {"ViceHook's answers are read right", [] {
            CHECK(readViceHook(kGood) == Pass::Delivered);
            CHECK(readViceHook("the call faulted: how far it got is unknown; check with flow guid") == Pass::Unsure);
            CHECK(readViceHook("the current script thread doesn't run the story program; try again") == Pass::TryAgain);
            CHECK(readViceHook("the runner is paused (a mission is probably in progress): refused, nothing done") == Pass::Mission);
            CHECK(readViceHook("more than one runner found: refused, nothing done") == Pass::Refused);
            CHECK(readViceHook("error: story graph runner unavailable in VISE") == Pass::Refused);
            CHECK(readViceHook("") == Pass::Refused);
        }},
        {"the reason of a refusal is short and plain", [] {
            CHECK(reasonOf("node X\nthe flow controller is busy (a jump is running): refused") ==
                  "the flow controller is busy (a jump is running)");
            CHECK(reasonOf("the behaviour is not waiting for a result (node, result): refused, nothing done\n") ==
                  "the behaviour is not waiting for a result (node, result)");
            CHECK(reasonOf("error: story graph runner unavailable in VISE") == "story graph runner unavailable in VISE");
            CHECK(reasonOf("").empty()); CHECK(reasonOf("\n \n").empty());
            const std::string s = reasonOf("tab\there " + std::string(400, 'x')); Fake::checkText(s); CHECK(s.size() <= 110);
            Run r({A, B}); r.prompt(); r.g.why = s; r.g.answer = [] { return Pass::Refused; }; r.up();
            CHECK(r.g.shows(kRefusedText));  // checkText looked at its length
        }},
    };
    for (auto& t : tests) {
        const int was = failed;
        t.second();
        printf("%s %s\n", failed == was ? "pass" : "FAIL", t.first);
    }
    printf("%zu tests, %d checks failed\n", tests.size(), failed);
    return failed != 0;
}
