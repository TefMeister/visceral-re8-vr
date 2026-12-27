// accuracytest.cpp -- handgun accuracy from the hold and the speed (src/accuracymath.h, RE8-230). No game.
// Tefa's nine numbers are written out here again by hand.
#include "../src/accuracymath.h"
#include <cstdio>

using namespace vr8::accuracymath;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }
static bool near(float a, float b, float eps = 1e-4f) { return std::fabs(a - b) < eps; }

int main() {
    const Settings s;
    // Tefa 2026-11-11, word for word: one handed 30 / 50 / 75; extra mag in hand 40 / 65 / 85; both hands 50 / 80 / 100
    check(percent(ONE, RUN, s) == 30 && percent(ONE, WALK, s) == 50 && percent(ONE, STILL, s) == 75, "one hand: running 30, walking 50, still 75");
    check(percent(MAG, RUN, s) == 40 && percent(MAG, WALK, s) == 65 && percent(MAG, STILL, s) == 85, "a magazine in the left hand on the gun: 40, 65, 85");
    check(percent(BOTH, RUN, s) == 50 && percent(BOTH, WALK, s) == 80 && percent(BOTH, STILL, s) == 100, "both hands: 50, 80, 100");
    // the classes
    check(hold_class(false, false) == ONE && hold_class(false, true) == ONE, "the left hand off the gun is one hand, a magazine merely carried too");
    check(hold_class(true, true) == MAG && hold_class(true, false) == BOTH, "on the gun: with a magazine in it, or empty = both hands");
    check(ruled(true, true, false) && ruled(true, false, true), "a magazine handgun and a revolver are ruled (Tefa 2026-12-27: revolvers yes)");
    check(!ruled(false, true, false) && !ruled(true, false, false) && !ruled(false, false, true), "a long gun, the rocket pistol, the knife and the throwables are not");
    check(steadies(true, false, true) && !steadies(true, true, true), "a hand on the grip or the magazine steadies; a hand on the slide does not (Tefa 2026-12-27: no)");
    check(!steadies(false, false, true) && !steadies(true, false, false), "not docked, or LG let go: one hand");
    check(hold_class(steadies(true, true, true), false) == ONE, "the slide held: one hand's numbers");
    check(move_class(0.0f, s) == STILL && move_class(0.29f, s) == STILL && move_class(0.30f, s) == WALK, "under 0.30 m/s is standing still");
    check(move_class(1.66f, s) == WALK && move_class(2.30f, s) == WALK, "the game's walk (1.66) and a hurt run (2.30) are walking");
    check(move_class(2.60f, s) == RUN && move_class(3.43f, s) == RUN, "the game's run (3.43) is running");
    // the cone: 5 degrees at 0 %, 1.25 at 75 %, none at 100 %
    check(near(cone_rad(0, s), 5.0f * 3.14159265f / 180.0f) && near(cone_rad(75, s), 1.25f * 3.14159265f / 180.0f) && cone_rad(100, s) == 0.0f, "the cone: 5 deg at 0 %, 1.25 at 75 %, nothing at 100 %");
    {   // a setting gone wrong never widens past the cone or turns it inside out
        Settings bad; bad.pct[0][0] = -20; bad.pct[2][2] = 250;
        check(percent(ONE, RUN, bad) == 0 && percent(BOTH, STILL, bad) == 100, "a percentage outside 0..100 is cut to it");
    }
    // the clean aim takes +Z onto the direction, for directions all round
    {
        float worst = 0;
        int refused = 0;
        for (int i = 0; i < 400; ++i) {
            const float a = i * 0.37f, b = i * 0.011f - 1.5f;
            const V d{std::cos(b) * std::sin(a), std::sin(b), std::cos(b) * std::cos(a)};
            Q q{};
            if (!clean_aim(d, q)) { ++refused; continue; }
            const V f = rotate(q, V{0, 0, 1});
            worst = std::fmax(worst, std::fabs(f.x - d.x) + std::fabs(f.y - d.y) + std::fabs(f.z - d.z));
            check(near(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w, 1.0f, 1e-3f), "the clean aim is a unit turn");
        }
        check(worst < 1e-3f && refused == 0, "the clean aim points the bullet along the ray, 400 directions");
        Q q{};
        check(!clean_aim(V{0, 0, -1}, q), "straight along -Z: refused (the game's own turn stays), never a division by zero");
    }
    // every bullet inside its cone, and spread over it; 100 % dead straight
    {
        const float dl = std::sqrt(1.0f + 4.0f + 9.0f);
        const V d{1.0f / dl, 2.0f / dl, 3.0f / dl};   // a unit direction (the hook hands the sums a unit one too)
        Q clean{};
        clean_aim(d, clean);
        const float cone = cone_rad(50, s);   // 2.5 degrees
        float most = 0, sum = 0;
        int n = 0, inner = 0;
        unsigned r = 12345u;
        auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (r & 0xFFFFFF) / 16777216.0f; };
        for (int i = 0; i < 4000; ++i) {
            const float a = off_aim(scattered(clean, cone, rnd(), rnd()), d);
            most = std::fmax(most, a); sum += a; ++n;
            if (a < cone * 0.70711f) ++inner;
        }
        check(most <= cone + 1e-3f, "4000 bullets at 50 %: none outside the 2.5 degree cone");
        check(near(sum / n, cone * 2.0f / 3.0f, cone * 0.05f), "spread evenly: the mean angle is two thirds of the cone");
        check(std::abs(inner - 2000) < 150, "... and half of them inside the inner half of its area");
        float straight = 0;
        for (int i = 0; i < 100; ++i) straight = std::fmax(straight, off_aim(scattered(clean, cone_rad(100, s), rnd(), rnd()), d));
        check(straight < 1e-3f, "100 %: every bullet dead on the aim (Tefa: \"100% no bullet spread\")");
        check(near(off_aim(scattered(clean, cone, 1.0f, 0.3f), d), cone, 1e-3f) && off_aim(scattered(clean, cone, 0.0f, 0.3f), d) < 1e-3f, "the edge of the cone and its middle are reached exactly");
    }
    // the speed, eased
    {
        float v = 0;
        for (int i = 0; i < 18; ++i) v = eased_speed(v, 3.43f, 1.0f / 90.0f, s);   // 0.2 s of running
        check(v > 2.0f && v < 3.43f, "0.2 s into a run the eased speed is most of the way there");
        for (int i = 0; i < 90; ++i) v = eased_speed(v, 3.43f, 1.0f / 90.0f, s);
        check(near(v, 3.43f, 0.01f), "... and it arrives");
        check(eased_speed(2.0f, 3.0f, 0.5f, s) == 0.0f, "a step of half a second (a load): the speed starts again from 0");
        check(eased_speed(2.0f, 3.0f, 0.0f, s) == 2.0f && eased_speed(2.0f, std::nanf(""), 0.011f, s) == 2.0f, "no time gone, or a speed that is not a number: kept as it was");
    }
    std::printf("accuracytest: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
