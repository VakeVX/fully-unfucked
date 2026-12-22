// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for src/unfuck.h, on a stand-in game. Run: g++ -std=c++17 -Wall -Wextra -o t tests/test_unfuck.cpp && ./t
#include "../src/unfuck.h"

#include <functional>
#include <map>

using namespace unfuck;
static int failed;
constexpr uint32_t kTeamBuilding = 0x23DCA5C3;  // a node that has nothing to do with the bug
#define CHECK(c) do { if (!(c)) { failed++; printf("  FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const char* const kGood = "calling the result handler\nthe handler returned. queued port\n"
                                 "not sent: Discovery bit and stats-bus messages (the content name hash is unknown)";

struct Fake : Game {
    uint64_t t = 1000, goneAt = 0, lastEnd = 0;
    bool readable = true, visible = true, saving = false, key = false, closeKey = false, open = false;
    std::vector<uint32_t> nodes, after;
    Roam roam = Roam::Yes;
    int passes = 0, held = 0, reads = 0;
    uint64_t cost = 0;  // what one read of the story takes
    std::vector<uint32_t> ticked;
    std::vector<std::string> hints, lines;
    int blind = 0;  // so many reads fail, then it reads again
    std::function<Pass()> answer = [this] { goneAt = t + 500; return Pass::Delivered; };

    uint64_t now() override { return t; }
    void frame() override {
        t += 16;
        if (goneAt && t >= goneAt) nodes = after, goneAt = 0;
    }
    bool fixPressed() override { const bool k = key; key = false; return k; }
    bool closePressed() override { const bool k = closeKey; closeKey = false; return k; }
    bool screenVisible() override { return visible; }
    void closeHint() override { CHECK(open); open = false; }
    bool activeNodes(std::vector<uint32_t>& out) override {
        reads++, t += cost;
        if (blind > 0) return blind--, false;
        if (readable) out = nodes;
        return readable;
    }
    Roam freeRoam() override { reads++, t += cost; return roam; }
    Pass pass(uint32_t n) override { CHECK(n == 0xD9573744); passes++; return answer(); }
    void holdSaves(uint32_t) override { held++; }
    bool autosaveRunning() override { return saving; }
    void tickOffInList(uint32_t c) override { ticked.push_back(c); }
    void hint(const std::string& s, int sec) override {
        CHECK(!s.empty() && s.size() <= 230 && s.find('\n') == std::string::npos && sec > 0 && sec <= 60);  // hudHint takes 255, with the key to close
        CHECK(!open || lastEnd <= t);  // the one before was closed
        open = true, lastEnd = t + static_cast<uint64_t>(sec) * 1000;
        hints.push_back(s);
    }
    void log(const std::string& s) override { lines.push_back(s); }

    int said(const char* text) const {
        int n = 0;
        for (auto& h : hints) n += h.find(text) != std::string::npos;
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
    void press() { g.key = true; mod.tick(); }
    void pressClose() { g.closeKey = true; mod.tick(); }
};
constexpr uint32_t A = kAfterCloseSurveillance, B = kAfterDeliveryMethod, C = kThirdVariant;

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"a broken save is announced after 15 quiet seconds, then every five minutes; nothing is done unasked", [] {
            Run r({A, B});
            r.seconds(15); CHECK(r.g.hints.empty());
            r.seconds(10); CHECK(r.g.said("is duplicated in this save") == 1);
            r.seconds(280); CHECK(r.g.hints.size() == 1);
            r.seconds(40); CHECK(r.g.hints.size() == 2);
            CHECK(r.g.passes == 0); CHECK(r.g.held == 0);
        }},
        {"the announcement waits for the screen and for free roam", [] {
            Run r({A, B}); r.g.visible = false; r.seconds(40); CHECK(r.g.hints.empty());
            r.g.visible = true; r.seconds(12); CHECK(r.g.hints.empty());
            r.seconds(9); CHECK(r.g.hints.size() == 1);
            Run m({A, B}); m.g.roam = Roam::No; m.seconds(200); CHECK(m.g.hints.empty());
            Run w({A, B}); w.g.visible = false; w.seconds(90); CHECK(w.g.hints.size() == 1);  // a fade check that's wrong
        }},
        {"PAGE DOWN closes it, no reminder comes, and PAGE UP still fixes", [] {
            Run r({A, B}); r.seconds(25); CHECK(r.g.open);
            r.pressClose(); CHECK(!r.g.open);
            r.seconds(700); CHECK(r.g.hints.size() == 1);
            r.pressClose(); CHECK(r.g.hints.size() == 1);
            r.press(); CHECK(r.g.said("FIXED") == 1);
        }},
        {"after a fix, PAGE UP or PAGE DOWN closes the message, and only then PAGE UP answers", [] {
            for (bool down : {true, false}) {
                Run r({A, B}); r.seconds(25); r.press(); CHECK(r.g.said("FIXED") == 1); CHECK(r.g.open);
                if (down) r.pressClose(); else r.press();
                CHECK(!r.g.open); CHECK(r.g.hints.size() == 3); CHECK(r.g.passes == 1);
                r.press(); CHECK(r.g.said("Nothing to fix") == 1);
            }
        }},
        {"ViceHook can't tell free roam in every frame: that's not a mission", [] {
            Run r({A, B}); r.g.roam = Roam::Unknown;
            r.seconds(25); CHECK(r.g.said("is duplicated in this save") == 1);
            r.press(); CHECK(r.g.said("FIXED") == 1); CHECK(r.g.said("a mission is running") == 0);
        }},
        {"the story is read a few times, then left alone, also when a read takes 0.3 s", [] {
            for (uint64_t cost : {0, 300})
                for (bool broken : {false, true}) {
                    Run r(broken ? std::vector<uint32_t>{A, B} : std::vector<uint32_t>{}); r.g.cost = cost;
                    r.seconds(60); CHECK(r.g.reads <= 5);
                    r.g.reads = 0; r.seconds(3600); CHECK(r.g.reads <= (broken ? 40 : 13));
                }
            Run menu({}); menu.g.readable = false; menu.g.cost = 300; menu.seconds(600); CHECK(menu.g.reads <= 45);
        }},
        {"a broken save loaded later in the session is noticed after its fade", [] {
            Run r({}); r.seconds(100); CHECK(r.g.hints.empty());
            r.g.visible = false; r.seconds(5); r.g.nodes = story({A, B}); r.g.visible = true;
            r.seconds(25); CHECK(r.g.said("is duplicated in this save") == 1);
        }},
        {"a healthy save loaded after a broken one is never called broken, also while it loads", [] {
            for (uint64_t cost : {0, 100, 300}) {
                Run r({A, B}); r.g.cost = cost; r.g.roam = Roam::No; r.seconds(70); CHECK(r.g.hints.empty());
                r.g.roam = Roam::Yes; r.g.visible = false; r.seconds(40); CHECK(r.g.hints.empty());
                r.g.nodes = story({}); r.g.visible = true; r.seconds(400); CHECK(r.g.hints.empty());
            }
        }},
        {"it says it's working before the pass, and PAGE DOWN then doesn't close the result", [] {
            Run r({A, B});
            r.g.answer = [&] {
                CHECK(r.g.said("Working on it") == 1); CHECK(r.g.open);
                r.g.closeKey = true; r.g.goneAt = r.g.t + 500; return Pass::Delivered;
            };
            r.press(); r.seconds(1); CHECK(r.g.said("FIXED") == 1); CHECK(r.g.open);
        }},
        {"a fix that couldn't start keeps the reminder", [] {
            Run r({A, B}); r.seconds(40); r.g.answer = [] { return Pass::Mission; };
            r.press(); CHECK(r.g.said("a mission is running") == 1);
            r.seconds(400); CHECK(r.g.said("is duplicated in this save") == 2);
        }},
        {"another save loaded while the pass waits for its frame stops it", [] {
            Run r({A, B}); r.g.answer = [&] { r.g.visible = false; return Pass::TryAgain; };
            r.press(); CHECK(r.g.passes == 1); CHECK(r.g.said("another save is being loaded") == 1);
        }},
        {"a pass that never finds its frame gives up and says nothing changed", [] {
            Run r({A, B}); r.g.answer = [] { return Pass::TryAgain; };
            r.press(); CHECK(r.g.passes > 100); CHECK(r.g.said("nothing changed") == 1);
            r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"healthy saves and the main menu stay silent", [] {
            for (auto& n : std::vector<std::vector<uint32_t>>{{}, {A}, {B}, {C}, {kTeamBuilding}}) {
                Run r(n); r.seconds(30); CHECK(r.g.hints.empty());
            }
            Run r({A, B}); r.g.readable = false; r.seconds(30); CHECK(r.g.hints.empty());
        }},
        {"a duplicate seen for one look only (a save being loaded) is not announced", [] {
            Run r({A, B}); r.seconds(2); r.g.readable = false; r.seconds(20); CHECK(r.g.hints.empty());
        }},
        {"one key fixes it: one pass, list ticked off, saves held meanwhile and freed", [] {
            Run r({A, B}); r.seconds(7); r.press();
            CHECK(r.g.passes == 1); CHECK(r.g.said("FIXED") == 1);
            CHECK(r.g.ticked == std::vector<uint32_t>{kPassedContent}); CHECK(r.g.held > 0);
            r.g.held = 0; r.seconds(5); CHECK(r.g.held == 0);
        }},
        {"a second press while it works is dropped", [] {
            Run r({A, B});
            r.g.answer = [&] { r.g.key = true; r.g.goneAt = r.g.t + 500; return Pass::Delivered; };
            r.press(); r.seconds(5); CHECK(r.g.passes == 1); CHECK(r.g.hints.size() == 2);
        }},
        {"a pass that can't be done right now is retried", [] {
            Run r({A, B});
            r.g.answer = [&] {
                if (r.g.passes < 4) return Pass::TryAgain;
                r.g.goneAt = r.g.t + 500; return Pass::Delivered;
            };
            r.press(); CHECK(r.g.passes == 4); CHECK(r.g.said("FIXED") == 1);
        }},
        {"a refusal says nothing changed, and frees the saves", [] {
            Run r({A, B}); r.g.answer = [] { return Pass::Refused; };
            r.press(); CHECK(r.g.passes == 1); CHECK(r.g.said("nothing changed") == 1); CHECK(r.g.ticked.empty());
            r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"a pass that ran but isn't confirmed says not to save, and autosaves keep waiting", [] {
            for (Pass p : {Pass::Delivered, Pass::Unsure}) {
                Run r({A, B}); r.g.answer = [p] { return p; };
                r.press(); CHECK(r.g.said("Do NOT save") == 1); CHECK(r.g.said("FIXED") == 0);
                r.g.held = 0; r.seconds(1); CHECK(r.g.held > 0);
            }
        }},
        {"a story that can't be read for a moment doesn't spoil anything", [] {
            Run r({A, B}); r.g.blind = 5;
            r.g.answer = [&] { r.g.blind = 10; r.g.goneAt = r.g.t + 500; return Pass::Delivered; };
            r.press(); CHECK(r.g.passes == 1); CHECK(r.g.said("FIXED") == 1); CHECK(r.g.hints.size() == 2);
        }},
        {"ViceHook's answers are read right", [] {
            CHECK(readViceHook(kGood) == Pass::Delivered);
            CHECK(readViceHook("the call faulted: how far it got is unknown; check with flow guid") == Pass::Unsure);
            CHECK(readViceHook("the current script thread doesn't run the story program; try again") == Pass::TryAgain);
            CHECK(readViceHook("the runner is paused (a mission is probably in progress): refused, nothing done") == Pass::Mission);
            CHECK(readViceHook("more than one runner found: refused, nothing done") == Pass::Refused);
            CHECK(readViceHook("error: story graph runner unavailable in VISE") == Pass::Refused);
            CHECK(readViceHook("") == Pass::Refused);
        }},
        {"another save loaded during the check is not taken for a fix", [] {
            for (bool menu : {true, false}) {
                Run r({A, B});
                r.g.answer = [&] { if (menu) r.g.readable = false; else r.g.nodes = {1, 2, 3}; return Pass::Delivered; };
                r.press(); CHECK(r.g.said("FIXED") == 0); CHECK(r.g.said("Do NOT save") == 1); CHECK(r.g.ticked.empty());
            }
        }},
        {"a mission in progress is reported as such, and nothing changes", [] {
            Run r({A, B}); r.g.answer = [] { return Pass::Mission; }; r.press();
            CHECK(r.g.passes == 1); CHECK(r.g.said("a mission is running") == 1); CHECK(r.g.ticked.empty());
            r.g.held = 0; r.seconds(1); CHECK(r.g.held == 0);
        }},
        {"a running autosave goes first and is not held; one that never ends doesn't block for good", [] {
            Run r({A, B}); r.g.saving = true;
            r.g.answer = [&] { CHECK(r.g.held == 0); CHECK(r.g.t > 29000); r.g.goneAt = r.g.t + 500; return Pass::Delivered; };
            r.press(); CHECK(r.g.passes == 1);
        }},
        {"untested combinations are never passed", [] {
            for (auto& n : std::vector<std::vector<uint32_t>>{{A, C}, {B, C}, {A, B, C}}) {
                Run r(n); r.press(); CHECK(r.g.passes == 0); CHECK(r.g.said("never tested") == 1);
            }
        }},
        {"the key answers on a healthy save and in the main menu", [] {
            Run r({kTeamBuilding}); r.press(); CHECK(r.g.said("Nothing to fix") == 1);
            r.pressClose(); r.g.readable = false; r.press(); CHECK(r.g.said("can't read the story") == 1);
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
