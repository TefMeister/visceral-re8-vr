// tablettest.cpp -- the shipped rule of picking a weapon tablet (src/tabletmath.h), played through by hand. No game.
#include "../src/tabletmath.h"
#include <cstdio>
#include <limits>

using vr8::tabletmath::Pick;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }

int main() {
    const bool all[4] = {true, true, true, true}, no_hip[4] = {true, false, true, true};
    Pick p;
    check(!p.step(0, 0, all) && p.lit == -1, "the hold begins: nothing lit");
    check(!p.step(2.7f, 2.7f, all) && p.lit == -1, "3.8 cm away: still nothing");
    check(p.step(3, 3, all) && p.lit == 0, "up and right: the right shoulder's");
    check(!p.step(3, 3, all), "standing there: no second change");
    check(!p.step(2.3f, 2.3f, all) && p.lit == 0, "3.3 cm: a lit one stays lit");
    check(p.step(1.5f, 1.5f, all) && p.lit == -1, "back in the middle: none");
    check(p.step(5, -4, all) && p.lit == 1, "down and right: the right hip's");
    check(!p.step(5, 0.8f, all) && p.lit == 1, "0.8 cm over the line: it stays");
    check(p.step(5, 1.2f, all) && p.lit == 0, "1.2 cm over: the neighbour");
    check(p.step(-5, -5, all) && p.lit == 2, "down and left: the left hip's");
    check(p.step(-5, 5, all) && p.lit == 3, "up and left: the left shoulder's");
    check(p.step(5, -5, no_hip) && p.lit == -1, "a tablet with no weapon is not lit");
    check(p.step(5, 5, no_hip) && p.lit == 0, "its neighbour is");
    check(p.step(std::numeric_limits<float>::quiet_NaN(), 5, all) && p.lit == -1, "a hand that is not there lights nothing");
    p.step(6, 6, all);
    check(p.step(6, 6, no_hip) == false && p.lit == 0, "another slot going empty changes nothing");
    const bool none[4] = {};
    check(p.step(6, 6, none) && p.lit == -1, "the lit slot going empty puts it out");
    std::printf("tablettest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
