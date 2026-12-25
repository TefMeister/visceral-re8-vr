// magroundstest.cpp -- the shipped rule of the magazine's look (src/magroundsmath.h), played frame by frame against the GAME'S own
// rule as read off re8.exe (app.WeaponGunCore.lateUpdate: with its flag true, the rounds are on when the count is over 0). No game.
#include "../src/magroundsmath.h"
#include <cstdio>
#include <functional>
#include <vector>

using namespace vr8::magroundsmath;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

// one gun: the game's side, and magrounds.cpp's frame() in the same order
struct World {
    int count = 0;                     // the gun's own rounds, the game's record
    bool flag = true, part = true;     // IsEnableVanishEmptyPartsDisp; the rounds' mesh part
    int out = -1;                      // reload::rounds_out()
    bool due = false;                  // rack::due()
    bool honours = true;               // false = a game that ignores the flag (the fear the read-back is there for)
    int again = 0, writes = 0;
    Rule rule;
    std::vector<std::function<void()>> gate;   // what was asked last frame is made at the start of this one
    void frame(std::function<void()> reload = {}) {
        auto now = std::move(gate); gate.clear();
        for (auto& r : now) r();                                    // gate::run()
        if (reload) reload();                                       // reload::frame(), rack::frame()
        if (rule.step(wanted(out, due))) {                          // magrounds::frame()
            if (rule.look == Look::GAME) flag = true;
            else { flag = false; part = rule.look == Look::FULL; ++writes; }
        } else if (rule.look != Look::GAME && part != (rule.look == Look::FULL)) { part = rule.look == Look::FULL; ++again; }
        if (flag || !honours) part = count > 0;                     // the game's lateUpdate, then the picture
    }
};

static void wants() {
    check(wanted(-1, false) == Look::GAME, "in the gun, nothing due: the game's own look");
    check(wanted(9, false) == Look::FULL && wanted(1, false) == Look::FULL, "out with rounds: shown");
    check(wanted(0, false) == Look::EMPTY && wanted(0, true) == Look::EMPTY, "out with none: hidden");
    check(wanted(-1, true) == Look::FULL, "in, its rack due: shown");
}

static void last_round_fired() {   // Tefa: "the mag in hand changes to the empty model when that one last round is fired"
    World w; w.count = 10; w.frame();
    w.frame([&] { w.out = 9; w.gate.push_back([&] { w.count = 1; }); });      // B: one stays in the chamber
    check(w.part, "pulled out with 9: full");
    w.frame(); w.frame();
    check(w.part && w.count == 1, "... and with only the chambered round in the gun");
    w.count = 0;                                                             // the shot
    for (int i = 0; i < 200; ++i) { w.frame(); if (!w.part) break; }
    check(w.part, "the chambered round fired: the magazine in the hand keeps its look");
    check(w.writes == 1 && w.again == 0, "... written once, never again");
}

static void only_the_chambered_one() {   // "... should only be the one that comes out of the gun when all but one ammo is depleted"
    World w; w.count = 1; w.frame();
    check(w.part, "1 in the gun: the game shows rounds");
    w.frame([&] { w.out = 0; w.gate.push_back([&] { w.count = 1; }); });
    check(!w.part, "the magazine that comes out then is the empty one, on the first picture");
    w.frame(); check(!w.part, "... and stays it though the gun counts 1");
}

static void fresh_into_an_empty_gun() {   // "the mag that goes in full from the pouch when the gun is empty"
    World w; w.count = 0; w.frame();
    check(!w.part, "an empty gun: the game hides them");
    w.frame([&] { w.out = 12; });
    check(w.part, "a fresh magazine in the hand is full on its first picture");
    for (int i = 0; i < 30; ++i) { w.frame(); check(w.part, "... and on every one"); }
    // home; the count comes one frame later (no rack for this gun)
    w.frame([&] { w.out = -1; w.gate.push_back([&] { w.count = 12; }); });
    bool blink = !w.part;
    for (int i = 0; i < 10; ++i) { w.frame(); blink = blink || !w.part; }
    check(!blink, "home: no empty blink before the count is in");
    check(w.flag && w.rule.look == Look::GAME, "... and the look is the game's again");
    w.count = 0; w.frame();
    check(!w.part, "... which hides them when it is shot empty");
}

static void fresh_with_a_rack() {
    World w; w.count = 0; w.out = 12; w.frame();
    w.frame([&] { w.out = -1; w.gate.push_back([&] { w.due = true; }); });
    bool blink = !w.part;
    for (int i = 0; i < 100; ++i) { w.frame(); blink = blink || !w.part; }
    check(!blink && w.count == 0, "a rack due: the seated magazine stays full though the game counts none");
    w.frame([&] { w.gate.push_back([&] { w.due = false; w.count = 12; }); });   // racked
    for (int i = 0; i < 10; ++i) { w.frame(); blink = blink || !w.part; }
    check(!blink && w.flag, "racked: the game's look, no blink");
}

static void empty_one_back_in() {
    World w; w.count = 1; w.out = 0; w.frame();
    w.frame([&] { w.out = -1; });
    for (int i = 0; i < HAND_BACK_FRAMES + 1; ++i) w.frame();
    check(w.part && w.flag, "the empty one back in with 1 in the chamber: the game's look (it shows rounds at 1)");
}

static void swap_in_one_go() {   // the spare goes in by itself: the gun's own mesh turns from the old magazine into the spare
    World w; w.count = 0; w.out = 0; w.frame();
    check(!w.part, "the old one: empty");
    w.frame([&] { w.out = 12; });
    check(w.part && !w.flag, "the spare on its way in: full on the same picture");
}

static void a_game_that_does_not_listen() {
    World w; w.honours = false; w.count = 0; w.out = 12; w.frame();
    for (int i = 0; i < 20; ++i) w.frame();
    check(w.again == 20, "were the flag ignored, every frame would say so in the log");
}

static void hand_back_length() {
    Rule r;
    check(r.step(Look::FULL) && !r.step(Look::FULL), "a change is told once");
    int kept = 0;
    while (!r.step(Look::GAME) && kept < 50) ++kept;
    check(kept == HAND_BACK_FRAMES - 1 && r.look == Look::GAME, "our look is kept 3 frames, the third hands it back");
    check(!r.step(Look::GAME), "... once");
    r.step(Look::FULL); r.step(Look::GAME); r.step(Look::EMPTY);
    check(r.look == Look::EMPTY && r.left == HAND_BACK_FRAMES, "a new want in between counts anew");
}

int main() {
    wants(); last_round_fired(); only_the_chambered_one(); fresh_into_an_empty_gun(); fresh_with_a_rack(); empty_one_back_in();
    swap_in_one_go(); a_game_that_does_not_listen(); hand_back_length();
    std::printf("magroundstest: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
