// gripruletest.cpp -- which hold the left hand takes on a pistol (src/griprules.h, RE8-285 + RE8-287), every case. No game.
// Tefa 2026-12-26: the magazine's bottom whenever the magazine is in, whatever the rack; the old two-handed grip ONLY with no magazine in.
#include "../src/griprules.h"
#include "../src/magrelease.h"
#include "../src/smoothmath.h"
#include <cstdio>
#include <cstring>

using namespace vr8::griprules;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

int main() {
    // all four cases of pistol x magazine
    for (int pistol = 0; pistol < 2; ++pistol)
        for (int mag = 0; mag < 2; ++mag) {
            const Gun g{pistol != 0, mag != 0};
            const bool want = pistol == 0 || mag == 0;   // written out again, not the shipped line
            char what[120];
            std::snprintf(what, sizeof what, "two-handed grip: pistol %d, magazine in %d: should be %s", pistol, mag, want ? "there" : "not there");
            check(may_start(g) == want, what);
            check((why_not(g)[0] == 0) == want, "a refusal has its reason, an allowed take has none");
        }
    // Tefa's lines, one by one
    check(!may_start({true, true}), "the magazine in: no two-handed grip (the hand takes the magazine's bottom)");
    check(may_start({true, false}), "no magazine in: the old two-handed grip can be used");
    check(stays({true, true}, true), "a two-handed grip held when a magazine goes in stays while LG is held");
    check(!stays({true, true}, false), "... and LG let go ends it");
    check(!may_start({true, true}), "after that, with the magazine in: the magazine's bottom again, not the two-handed grip");
    check(std::strstr(why_not({true, true}), "magazine") != nullptr, "the reason names the magazine");
    // long guns keep their front grip whatever the magazine does
    check(may_start({false, true}) && may_start({false, false}), "a rifle keeps its front grip with the magazine in or out");
    check(PISTOL_GRIP_ZONE_M > 0.03f && PISTOL_GRIP_ZONE_M < 0.12f, "the zone's size is a hand's, not a room's");
    // RE8-286: what lets a seated magazine go
    {
        using vr8::magrelease::Rule;
        { Rule r; const auto a = r.step(true, true, false, false, false, false); check(a.release && !a.by_trigger, "a pistol: B's tap lets it go, hand under it or not"); }
        { Rule r; const auto a = r.step(true, false, true, true, true, false); check(!a.release, "a pistol: the left trigger does nothing to its magazine"); }
        { Rule r; const auto a = r.step(false, true, false, true, true, false); check(!a.release, "a long gun: B does nothing to its magazine, even with the hand on it"); }
        { Rule r; const auto a = r.step(false, false, true, true, true, false); check(a.release && a.by_trigger, "a long gun: the hand on the magazine, LG held, the left trigger pressed: it comes out"); }
        { Rule r; const auto a = r.step(false, false, true, false, true, false); check(!a.release, "a long gun: the trigger with the hand NOT on the magazine: it stays in"); }
        { Rule r; const auto a = r.step(false, false, true, true, false, false); check(!a.release, "a long gun: the trigger with LG not held: it stays in"); }
        {   // a trigger kept down is one press: held while the hand comes onto the magazine does not let it go
            Rule r;
            check(!r.step(false, false, true, false, true, false).release, "the trigger down before the hand is on the magazine: nothing");
            check(!r.step(false, false, true, true, true, false).release, "... and the hand arriving with it still down: nothing (a press is an edge)");
            check(!r.step(false, false, false, true, true, false).release, "let up: nothing");
            check(r.step(false, false, true, true, true, false).release, "pressed again with the hand on it: out");
            check(!r.step(false, false, true, true, true, false).release, "still down the next frame: once only");
        }
        { Rule r; const auto a = r.step(false, true, false, false, false, true); check(a.release && !a.by_trigger, "the switch off: B on a long gun too, as before"); }
    }
    // RE8-227 + RE8-295: how much the gun hand is smoothed; never melee
    {
        using vr8::smoothmath::Now;
        using vr8::smoothmath::strength;
        const Now rifle{true, true, false, false, false, false};
        check(strength(rifle, true, 4.0f) == 4.0f, "a gun in hand, in play: its strength");
        Now knife = rifle; knife.gun = false;
        check(strength(knife, true, 4.0f) == 0.0f && strength(knife, true, 10.0f) == 0.0f, "NO GUN (the knife, a bomb, bare hands): raw, whatever the strength (Tefa: never melee)");
        Now film = rifle; film.in_play = false;
        check(strength(film, true, 4.0f) == 0.0f, "not in play: raw");
        Now asleep = rifle; asleep.asleep = true;
        check(strength(asleep, true, 4.0f) == 0.0f, "the controller asleep: raw");
        Now robot = rifle; robot.puppet = true;
        check(strength(robot, true, 4.0f) == 0.0f, "the app places a hand: raw (no lag in its measurements)");
        check(strength(rifle, false, 4.0f) == 0.0f, "switched off in the file: raw");
        check(strength(rifle, true, 0.0f) == 0.0f && strength(rifle, true, -3.0f) == 0.0f, "a gun whose own strength is 0 (or less): raw");
        check(strength(rifle, true, 25.0f) == 10.0f, "more than 10 is 10");
        Now pistol = rifle; pistol.pistol = true;
        check(strength(pistol, true, 4.0f) == 4.0f, "a pistol in one hand: all of it");
        pistol.left_on_gun = true;
        check(strength(pistol, true, 4.0f) == 1.0f, "a pistol in two hands: turned down by 75 % (Tefa 2026-12-26)");
        Now two = rifle; two.left_on_gun = true;
        check(strength(two, true, 4.0f) == 4.0f, "a long gun in two hands: all of it");
    }
    std::printf("griprule test: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
