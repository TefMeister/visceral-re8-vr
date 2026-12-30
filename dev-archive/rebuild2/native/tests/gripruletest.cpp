// gripruletest.cpp -- which hold the left hand takes on a pistol (src/griprules.h, RE8-285 + RE8-287), every case. No game.
// Tefa 2026-12-26: the magazine's bottom whenever the magazine is in, whatever the rack; the old two-handed grip ONLY with no magazine in.
#include "../src/griprules.h"
#include "../src/magrelease.h"
#include "../src/smoothmath.h"
#include <cstdio>
#include <initializer_list>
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
    // F-726: the zone's line reaches from about the held palm down to under the magazine
    check(PISTOL_GRIP_OFF_M[1] + PISTOL_GRIP_LEN_M * 0.5f > -0.02f && PISTOL_GRIP_OFF_M[1] - PISTOL_GRIP_LEN_M * 0.5f < -0.10f, "the pistol's grip zone runs from the palm down under the magazine");
    // RE8-353: the magazine held under the look of the two-handed grip
    check(masked(true, true, false), "a pistol with a kept two-handed hold: the hand on the magazine looks like the grip");
    check(!masked(true, true, true), "... not with a spare magazine in the hand");
    check(!masked(true, false, false), "... nor with no two-handed hold kept for that gun");
    check(!masked(false, true, false), "a rifle's magazine is held as a magazine");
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
        // the spare in the left hand (RE8-273, Tefa 2026-12-30: "RG + B on the gun ejects the mag"): the working hand on it, its grip held
        { Rule r; const auto a = r.step(true, true, false, false, true, false, true, true); check(a.release && !a.by_trigger, "the spare: RG on the gun and B's tap: its magazine goes"); }
        { Rule r; const auto a = r.step(true, true, false, true, true, false, true, true); check(a.release, "the spare: the same with the hand on the magazine itself"); }
        { Rule r; const auto a = r.step(true, true, false, false, true, false, true, false); check(!a.release, "the spare: B with the hand away from the gun does nothing"); }
        { Rule r; const auto a = r.step(true, true, false, true, false, false, true, true); check(!a.release, "the spare: B with RG not held does nothing"); }
        { Rule r; const auto a = r.step(true, false, true, true, true, false, true, true); check(!a.release, "the spare: a trigger does nothing to its magazine"); }
        { Rule r; const auto a = r.step(false, true, false, false, false, true); check(a.release && !a.by_trigger, "the switch off: B on a long gun too, as before"); }
    }
    // RE8-227 + RE8-295: how much the gun hand is smoothed; never melee
    {
        using vr8::smoothmath::Now;
        using vr8::smoothmath::strength;
        using vr8::smoothmath::Settings;
        using vr8::smoothmath::Held;
        const Now rifle{Held::GUN, true, false, false, false, false};
        const Settings four;   // right 4, left 4, the single-hand guns on
        Settings ten = four; ten.right = 10.0f;
        check(four.right == 4.0f && four.left == 4.0f && four.single, "with no file: right 4, left 4, the single-hand guns on");
        check(strength(rifle, four) == 4.0f, "a gun in hand, in play: the right hand's strength");
        Now knife = rifle, bomb = rifle, bare = rifle, bottle = rifle;
        knife.held = Held::MELEE; bomb.held = Held::THROWN; bare.held = Held::BARE; bottle.held = Held::OTHER;
        for (const Now& n : {knife, bomb, bare, bottle})
            check(strength(n, four) == 0.0f && strength(n, ten) == 0.0f, "NO GUN (the knife, a bomb, bare hands, the med bottle): raw, whatever the strength (Tefa: never melee)");
        // RE8-359 (Tefa 2026-12-29: "melee, throwables and also bare hands, all with a saparate on/off")
        check(!four.melee && !four.thrown && !four.bare, "with no file the three are OFF");
        {
            struct { bool Settings::* on; const Now* is; const char* what; } const kinds[] = {{&Settings::melee, &knife, "melee"}, {&Settings::thrown, &bomb, "throwables"}, {&Settings::bare, &bare, "bare hands"}};
            for (const auto& k : kinds) {
                Settings one = four; one.right = 6.0f; one.*k.on = true;
                char say[120];
                for (const Now* n : {&knife, &bomb, &bare}) {
                    std::snprintf(say, sizeof say, "%s ON alone: that one gets the right hand's strength, the other two stay raw", k.what);
                    check(strength(*n, one) == (n == k.is ? 6.0f : 0.0f), say);
                }
                std::snprintf(say, sizeof say, "%s ON: the med bottle stays raw, a rifle is what it was", k.what);
                check(strength(bottle, one) == 0.0f && strength(rifle, one) == 6.0f, say);
                Now out = *k.is; out.in_play = false;
                Now sleeping = *k.is; sleeping.asleep = true;
                Now placed = *k.is; placed.puppet = true;
                std::snprintf(say, sizeof say, "%s ON: still raw in a film, asleep, or placed by the app", k.what);
                check(strength(out, one) == 0.0f && strength(sleeping, one) == 0.0f && strength(placed, one) == 0.0f, say);
                one.right = 0.0f;
                std::snprintf(say, sizeof say, "%s ON with the right hand's slider at 0: raw", k.what);
                check(strength(*k.is, one) == 0.0f, say);
            }
            using vr8::smoothmath::Left;
            using vr8::smoothmath::left_free;
            const Left free{true, false, false, false};
            Settings on = four; on.bare = true; on.left = 7.0f;
            check(left_free(free, four) == 0.0f, "the free left hand: raw with bare hands OFF (Tefa 2026-12-27)");
            check(left_free(free, on) == 7.0f, "... ON: the LEFT hand's own strength");
            check(left_free({true, false, false, true}, on) == 0.0f, "... busy (on the gun, a magazine, a shell): raw");
            check(left_free({false, false, false, false}, on) == 0.0f && left_free({true, true, false, false}, on) == 0.0f && left_free({true, false, true, false}, on) == 0.0f, "... not in play, asleep, placed by the app: raw");
            Settings others = four; others.melee = others.thrown = true;
            check(left_free(free, others) == 0.0f, "melee and throwables ON do not touch the left hand");
            on.left = 40.0f; check(left_free(free, on) == 10.0f, "... more than 10 is 10");
            on.left = -1.0f; check(left_free(free, on) == 0.0f, "... less than 0 is raw");
        }
        Now film = rifle; film.in_play = false;
        check(strength(film, four) == 0.0f, "not in play: raw");
        Now asleep = rifle; asleep.asleep = true;
        check(strength(asleep, four) == 0.0f, "the controller asleep: raw");
        Now robot = rifle; robot.puppet = true;
        check(strength(robot, four) == 0.0f, "the app places a hand: raw (no lag in its measurements)");
        Settings zero = four; zero.right = 0.0f;
        Settings minus = four; minus.right = -3.0f;
        check(strength(rifle, zero) == 0.0f && strength(rifle, minus) == 0.0f, "the right hand's strength 0 (or less): raw");
        Settings much = four; much.right = 25.0f;
        check(strength(rifle, much) == 10.0f, "more than 10 is 10");
        Now pistol = rifle; pistol.pistol = true;
        check(strength(pistol, four) == 4.0f, "a pistol in one hand, the single-hand guns on: the right hand's strength");
        Settings long_only = four; long_only.single = false;
        check(strength(pistol, long_only) == 0.0f, "the single-hand guns OFF: a pistol or a revolver is raw (Tefa 2026-12-27)");
        check(strength(rifle, long_only) == 4.0f, "... and a two-handed gun keeps the right hand's strength");
        Settings left_only = four; left_only.left = 9.0f;
        check(strength(rifle, left_only) == 4.0f && strength(pistol, left_only) == 4.0f, "the left hand's number does not touch the gun hand");
        pistol.left_on_gun = true;
        check(strength(pistol, four) == 1.0f, "a pistol in two hands: turned down by 75 % (Tefa 2026-12-26)");
        check(strength(pistol, long_only) == 0.0f, "... and raw with the single-hand guns off");
        Now two = rifle; two.left_on_gun = true;
        check(strength(two, four) == 4.0f, "a long gun in two hands: all of it");
    }
    std::printf("griprule test: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
