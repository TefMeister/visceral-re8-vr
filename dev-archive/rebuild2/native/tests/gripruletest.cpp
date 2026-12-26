// gripruletest.cpp -- the shipped rules for a pistol's two-handed grip (src/griprules.h, RE8-285 + RE8-287), every case. No game.
#include "../src/griprules.h"
#include <cstdio>
#include <cstring>

using namespace vr8::griprules;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

int main() {
    // START: all eight cases of pistol x magazine x rack
    for (int pistol = 0; pistol < 2; ++pistol)
        for (int mag = 0; mag < 2; ++mag)
            for (int rack = 0; rack < 2; ++rack) {
                const Gun g{pistol != 0, mag != 0, rack != 0};
                const bool want = pistol == 0 || (mag != 0 && rack == 0);   // written out again, not the shipped line
                char what[120];
                std::snprintf(what, sizeof what, "start: pistol %d, magazine in %d, rack due %d: should be %s", pistol, mag, rack, want ? "allowed" : "refused");
                check(may_start(g) == want, what);
                check((why_not(g)[0] == 0) == want, "a refusal has its reason, an allowed take has none");
            }
    // Tefa's own lines, one by one
    check(!may_start({true, false, false}), "the magazine ejected: the left hand cannot dock on the grip");
    check(stays({true, false, false}, true), "two hands on while the magazine is ejected: they stay while LG is held");
    check(!stays({true, false, false}, false), "... and LG let go ends it");
    check(!may_start({true, false, false}), "after that: no grip before a new magazine is in");
    check(may_start({true, true, false}), "a new magazine in a gun that was not empty: the grip is back");
    check(!may_start({true, true, true}), "a new magazine in a gun that ran dry: not before the rack");
    check(may_start({true, true, false}), "racked: the grip is back");
    check(std::strcmp(why_not({true, false, true}), "no magazine in the pistol") == 0, "no magazine is said before the rack");
    check(std::strcmp(why_not({true, true, true}), "the pistol wants its rack first") == 0, "the rack is said when the magazine is in");
    // long guns are never refused
    check(may_start({false, false, true}), "a rifle with its magazine out and a rack due keeps its front grip");
    std::printf("griprule test: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
