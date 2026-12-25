// SPDX-License-Identifier: GPL-3.0-or-later
// Tests for the logic, against a small copy of the game's story. g++ -std=c++17 tests/test_unfuck.cpp && ./a.out
#include "../src/unfuck.h"

#include <cstdio>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace unfuck;

static int failed, checks;
#define CHECK(c) do { checks++; if (!(c)) { failed++; printf("  FAIL %s, line %d: %s\n", test, __LINE__, #c); } } while (0)
static const char* test = "";

static const uint32_t kTeamBuilding = 0x23DCA5C3;
static const char* kPosted = "runner 1\nposted {node 0xD9573744, kind 0, port 0x0}: applies on the runner's next tick";

struct FakeGame : Game {
    uint64_t now = 0;
    bool visible = true, readable = true, stuck = false, contentStuck = false;
    std::string answer = kPosted;
    int tryAgain = 0;                       // that many answers first
    std::set<uint32_t> nodes{1, 2, 3, kTeamBuilding};
    std::set<uint64_t> on;                  // content, by the first half of its id
    uint64_t gone = 0;                      // the story takes the node away a frame later, as ViceHook says
    uint64_t back = 0;                      // the game switches the spare on again, this long after it went off
    bool holdWorks = true, wantsSave = false;  // the game asks for a save when a node goes
    uint64_t heldUntil = 0, wentOff = 0;
    int saves = 0, badSaves = 0;            // badSaves: with any part of the spare in it
    int leaves = 0, offs = 0, reads = 0;
    std::vector<uint32_t> ticked;
    std::vector<std::string> said, logged;
    std::function<void()> each;             // runs after every wait

    void broken(const Mission& real = kReal[0]) {
        for (const Mission& m : {kSpare, real}) nodes.insert(m.node), on.insert(m.guid[0]);
    }
    void wait(uint32_t ms) override {
        now += ms ? ms : 16;
        if (gone && now > gone) nodes.erase(kSpare.node), gone = 0, wantsSave = true;
        if (back && wentOff && now >= wentOff + back) nodes.insert(kSpare.node), on.insert(kSpare.guid[0]), wentOff = 0;
        if (wantsSave && now >= heldUntil) wantsSave = false, saves++, badSaves += spare();
        if (each) each();
    }
    bool screenVisible() override { return visible; }
    bool isOn(const Mission& m) override { return on.count(m.guid[0]) != 0; }
    void switchOff(const Mission& m) override { offs++, wentOff = now; if (!contentStuck) on.erase(m.guid[0]); }
    bool holdSaves(uint32_t ms) override { if (holdWorks) heldUntil = now + ms; return holdWorks; }
    void dropSaves() override { wantsSave = false; }
    bool activeNodes(std::vector<uint32_t>& out) override {
        reads++;
        if (!readable) return out.clear(), false;
        return out.assign(nodes.begin(), nodes.end()), true;
    }
    std::string leave(uint32_t node) override {
        leaves++;
        if (tryAgain > 0) return tryAgain--, "the current script thread doesn't run the story program; try again";
        if (node != kSpare.node || !nodes.count(node)) return "node 0xD9573744 is not active: the runner would ignore it";
        if (answer == kPosted && !stuck) gone = now;
        return answer;
    }
    void tickOff(uint32_t line) override { ticked.push_back(line); }
    void say(const std::string& s) override { said.push_back(s); }
    void log(const std::string& s) override { logged.push_back(s); }

    bool spare() const { return nodes.count(kSpare.node) || on.count(kSpare.guid[0]); }
    bool real(const Mission& m = kReal[0]) const { return nodes.count(m.node) && on.count(m.guid[0]); }
    bool says(const char* s) const { return !said.empty() && said.back().find(s) != std::string::npos; }
};
static void run(Unfuck& mod, int seconds) { for (int i = 0; i < seconds; i++) mod.second(); }

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> tests = {
        {"the spare copy goes, the real one stays", [] {
            for (const Mission& real : kReal) {
                FakeGame g; Unfuck mod(g); g.broken(real); run(mod, 9);
                CHECK(g.leaves == 0); CHECK(g.spare());
                run(mod, 2); CHECK(g.saves == 0);  // the game's save waits for the check
                run(mod, 5); CHECK(g.saves == 1); CHECK(g.badSaves == 0);
                CHECK(!g.spare()); CHECK(g.real(real)); CHECK(g.nodes.count(kTeamBuilding)); CHECK(g.nodes.size() == 5);
                CHECK(g.leaves == 1); CHECK(g.offs == 1);
                CHECK(g.said.size() == 1); CHECK(g.says("FIXED. There is one Fully Catered now, and you can play it."));
                CHECK(g.ticked == std::vector<uint32_t>{0xA28A5F4D});
                run(mod, 3600); CHECK(g.said.size() == 1); CHECK(g.leaves == 1); CHECK(g.offs == 1);
            }
        }},
        {"a healthy save is left alone, and the story isn't even read", [] {
            for (int kind = 0; kind < 4; kind++) {  // nothing; only the spare (Delivery Method isn't done yet); only a real one
                FakeGame g; Unfuck mod(g);
                if (kind) { const Mission& m = kind == 1 ? kSpare : kReal[kind - 2]; g.nodes.insert(m.node), g.on.insert(m.guid[0]); }
                const auto nodes = g.nodes; const auto on = g.on;
                run(mod, 3600);
                CHECK(g.nodes == nodes); CHECK(g.on == on); CHECK(g.said.empty()); CHECK(g.reads == 0); CHECK(g.leaves == 0);
                CHECK(g.heldUntil == 0); CHECK(g.logged == std::vector<std::string>{"Fully Catered isn't duplicated here"});
            }
        }},
        {"nothing happens while the screen is dark, and a loaded save gets ten seconds", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.visible = false; run(mod, 600); CHECK(g.reads == 0); CHECK(g.leaves == 0);
            g.visible = true; run(mod, 9); g.visible = false; run(mod, 1); g.visible = true; run(mod, 9); CHECK(g.leaves == 0);
            run(mod, 1); CHECK(!g.spare());
        }},
        {"during a mission it waits, without a word, and then does it", [] {
            FakeGame g; Unfuck mod(g); g.broken();
            g.answer = "the runner is paused (a mission is probably in progress): refused, nothing done";
            run(mod, 1200); CHECK(g.spare() && g.real()); CHECK(g.offs == 0); CHECK(g.said.empty()); CHECK(g.logged.size() == 1);
            CHECK(g.leaves > 10 && g.leaves < 40);  // each one costs the game a moment
            g.answer = kPosted; run(mod, 45); CHECK(!g.spare() && g.real()); CHECK(g.says("FIXED"));
        }},
        {"the copy that is being played can end by itself", [] {
            FakeGame g; Unfuck mod(g); g.broken(); g.answer = "the runner is paused"; run(mod, 60);
            g.nodes.erase(kSpare.node), g.nodes.erase(kReal[0].node), g.on.clear();
            run(mod, 600); CHECK(g.said.empty()); CHECK(g.offs == 0);
        }},
        {"try again: in another frame", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.tryAgain = 50; run(mod, 10); CHECK(g.leaves == 51); CHECK(g.says("FIXED"));
            FakeGame h; Unfuck other(h); h.broken(), h.tryAgain = 1000000; run(other, 40);
            CHECK(h.leaves == 200); CHECK(h.offs == 0); CHECK(h.said.empty());
            h.each = [&] { h.visible = false; }; run(other, 1), h.visible = true, h.each = nullptr;
            h.tryAgain = 0; run(other, 60); CHECK(!h.spare()); CHECK(h.says("FIXED"));
        }},
        {"the save changes in the middle: no message about the wrong one", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.tryAgain = 1000000;
            g.each = [&] { if (g.leaves == 3) g.visible = false; };
            run(mod, 10); CHECK(g.leaves == 3); CHECK(g.offs == 0);
            FakeGame h; Unfuck other(h); h.broken(); h.each = [&] { if (h.offs) h.visible = false; };
            run(other, 60); CHECK(h.said.empty()); CHECK(h.ticked.empty());
        }},
        {"content without its node, as a save editor leaves it, is switched off too", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.nodes.erase(kSpare.node); run(mod, 10);
            CHECK(g.leaves == 0); CHECK(!g.spare() && g.real()); CHECK(g.says("FIXED"));
        }},
        {"the spare isn't touched if the real one isn't active: the story would be stuck", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.nodes.erase(kReal[0].node); run(mod, 1200);
            CHECK(g.leaves == 0); CHECK(g.offs == 0); CHECK(g.said.empty()); CHECK(g.logged.size() == 1);
        }},
        {"the story can't be read: later", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.readable = false; run(mod, 600); CHECK(g.leaves == 0); CHECK(g.offs == 0);
            CHECK(g.logged.size() == 1); g.readable = true; run(mod, 45); CHECK(g.says("FIXED"));
        }},
        {"a failure is never FIXED: it's said again every two minutes, and nothing is saved or tried any more", [] {
            for (int kind = 0; kind < 3; kind++) {
                FakeGame g; Unfuck mod(g); g.broken();
                if (kind == 0) g.answer = "PostNodeEvent faulted 0xC0000005";
                if (kind == 1) g.stuck = true;
                if (kind == 2) g.contentStuck = true;
                g.each = [&] { if (g.now % 60000 == 0) g.wantsSave = true; };  // and the game goes on wanting to save
                run(mod, 30); CHECK(g.said.size() == 1); CHECK(g.logged.back().compare(0, 2, "> ") == 0);
                CHECK(g.says("I couldn't fix it. Close the game without saving")); CHECK(g.says("doesn't autosave"));
                const size_t lines = g.logged.size(); run(mod, 3600);
                CHECK(g.said.size() > 25 && g.said.size() < 35); CHECK(g.logged.size() == lines);
                for (auto& m : g.said) CHECK(m == g.said[0]);
                CHECK(g.saves == 0); CHECK(g.leaves == 1); CHECK(g.real()); CHECK(g.ticked.empty());
                CHECK(g.offs == (kind == 0 ? 0 : 1)); CHECK(!g.wantsSave);  // forgotten, not only late
            }
        }},
        {"it comes back: no FIXED, or no FIXED for long", [] {
            for (uint64_t back : {500, 2000, 4500}) {  // within the check
                FakeGame g; Unfuck mod(g); g.broken(), g.back = back; run(mod, 600);
                for (auto& m : g.said) CHECK(m.find("I couldn't fix it") != std::string::npos);
                CHECK(!g.said.empty()); CHECK(g.saves == 0); CHECK(g.ticked.empty());
            }
            FakeGame h; Unfuck other(h); h.broken();  // on and off, every three seconds
            h.each = [&] { if (h.offs) h.now / 1000 % 3 ? void(h.on.erase(kSpare.guid[0])) : void(h.on.insert(kSpare.guid[0])); };
            run(other, 60); CHECK(h.says("I couldn't fix it")); CHECK(h.said[0].find("FIXED") != 0);
            for (uint64_t back : {8000, 20000, 60000, 600000}) {  // after it
                FakeGame g; Unfuck mod(g); g.broken(), g.back = back; run(mod, 1200);
                CHECK(g.said.size() > 2); CHECK(g.said[0].find("FIXED") == 0); CHECK(g.leaves == 1);
                for (size_t i = 1; i < g.said.size(); i++) CHECK(g.said[i].find("I couldn't fix it") != std::string::npos);
            }
        }},
        {"the autosave can't be held: it still works, and the report says so", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.holdWorks = false; run(mod, 60); CHECK(g.says("FIXED"));
            CHECK(g.logged[0] == "the game's autosave can't be held here"); CHECK(g.badSaves == 0);
            FakeGame h; Unfuck other(h); h.broken(), h.holdWorks = false, h.stuck = true; run(other, 60);
            CHECK(h.says("I couldn't fix it")); CHECK(!h.says("doesn't autosave"));  // it doesn't promise what it can't do
        }},
        {"VISE can't do it, and says so once", [] {
            FakeGame g; Unfuck mod(g); g.broken(), g.answer = "error: story graph runner unavailable in VISE"; run(mod, 1200);
            CHECK(g.said.size() == 1); CHECK(g.says("With VISE, use Fully Unfucked 2.1.0")); CHECK(g.offs == 0);
            CHECK(g.spare() && g.real()); CHECK(g.heldUntil == 0);
        }},
        {"the next broken save of the same session is fixed too", [] {
            FakeGame g; Unfuck mod(g);
            for (int i = 1; i <= 3; i++) {
                g.visible = false; run(mod, 3); g.broken(); g.visible = true; run(mod, 60);  // a load darkens the screen
                CHECK(!g.spare() && g.real()); CHECK(g.said.size() == static_cast<size_t>(i)); CHECK(g.says("FIXED"));
            }
        }},
        {"messages fit in the hint box", [] {
            for (const char* a : {kPosted, "in VISE", "faulted"}) {
                FakeGame g; Unfuck mod(g); g.broken(), g.answer = a; run(mod, 60);
                CHECK(!g.said.empty() && g.said[0].size() <= 255);
            }
        }},
    };
    for (auto& t : tests) test = t.first, t.second();
    printf("%zu tests, %d checks, %d failed\n", tests.size(), checks, failed);
    return failed != 0;
}
