// walltest.cpp -- the hand wall's SHIPPED sums (src/wallmath.h) against cases worked out by hand; no game.
// tools/build.sh runs it after the build. 2026-12-02.
#include "wallmath.h"

#include <cstdio>

using namespace vr8::wallmath;

static int g_bad = 0;
static void check(bool ok, const char* what) {
    if (!ok) { ++g_bad; std::printf("WALL TEST FAILED: %s\n", what); }
}
static bool near(float a, float b, float eps = 1e-4f) { return std::fabs(a - b) < eps; }

int main() {
    const Sizes sizes{0.045f, 0.040f, 0.07f, true};
    // two arms pointing at each other along x, wrists 30 cm apart: hand middles 16 cm apart, nothing touches
    {
        Arm a[2] = {{{-0.418f, 0, 0}, {-0.15f, 0, 0}, 0}, {{0.418f, 0, 0}, {0.15f, 0, 0}, 0}};
        const Out o = solve(a, sizes);
        check(o.touch == NONE, "apart: no touch");
        check(near(o.gap[0], 0.16f - 0.09f), "apart: the hands' gap is 7 cm");
        check(near(len(o.push[0]), 0) && near(len(o.push[1]), 0), "apart: no push");
    }
    // the same, wrists 20 cm apart: hand middles 6 cm apart, 3 cm of overlap, both still: 1.5 cm each, apart along x
    {
        Arm a[2] = {{{-0.368f, 0, 0}, {-0.10f, 0, 0}, 0}, {{0.368f, 0, 0}, {0.10f, 0, 0}, 0}};
        const Out o = solve(a, sizes);
        check(o.touch == HAND_HAND, "meeting: hand against hand");
        check(near(o.gap[0], -0.03f), "meeting: 3 cm of overlap");
        check(near(o.push[0].x, -0.015f) && near(o.push[1].x, 0.015f), "meeting, both still: half each, apart");
        // after the push the hands just touch
        Arm b[2] = {a[0], a[1]};
        b[0].wrist = b[0].wrist + o.push[0]; b[0].elbow = b[0].elbow + o.push[0];
        b[1].wrist = b[1].wrist + o.push[1]; b[1].elbow = b[1].elbow + o.push[1];
        check(near(solve(b, sizes).gap[0], 0.0f), "meeting: after the push the gap is zero");
    }
    // the left hand moving at 1 m/s into a still right hand: the mover gives way (almost all of it)
    {
        Arm a[2] = {{{-0.368f, 0, 0}, {-0.10f, 0, 0}, 1.0f}, {{0.368f, 0, 0}, {0.10f, 0, 0}, 0}};
        const Out o = solve(a, sizes);
        check(o.push[0].x < -0.027f && o.push[1].x < 0.002f, "a moving hand into a still one: the mover gives way");
        check(near(o.push[1].x - o.push[0].x, 0.03f), "... and together they make up the whole overlap");
    }
    // the right hand laid across the middle of the left forearm from above, 5.9 cm from its line (the shotgun rest
    // of 2026-12-01): the reach is 8.5 cm, so 2.6 cm of overlap, apart up and down
    {
        Arm a[2] = {{{0, 0, 0}, {0.268f, 0, 0}, 0}, {{0.134f, 0.059f, 0.338f}, {0.134f, 0.059f, 0.07f}, 0}};
        const Out o = solve(a, sizes);
        check(o.touch == RIGHT_HAND_LEFT_ARM, "the rest: the right hand on the left forearm");
        check(near(o.gap[2], 0.059f - 0.085f), "the rest: 2.6 cm of overlap");
        check(o.push[1].y > 0.012f && o.push[0].y < -0.012f && near(o.push[1].x, 0) && near(o.push[1].z, 0), "the rest: apart up and down only");
    }
    // hand against hand not counted (a gun in the right hand): the same meeting gives no push
    {
        Sizes no_pair = sizes;
        no_pair.hands_pair = false;
        Arm a[2] = {{{-0.368f, 0, 0}, {-0.10f, 0, 0}, 0}, {{0.368f, 0, 0}, {0.10f, 0, 0}, 0}};
        const Out o = solve(a, no_pair);
        check(o.touch != HAND_HAND, "with a gun: hand against hand is not counted");
    }
    // dead centre (the two hand middles in one spot): a push with real numbers in it, not a division by zero
    {
        Arm a[2] = {{{-0.338f, 0, 0}, {-0.07f, 0, 0}, 0}, {{0.338f, 0, 0}, {0.07f, 0, 0}, 0}};
        const Out o = solve(a, sizes);
        check(std::isfinite(o.push[0].x) && std::isfinite(o.push[0].y) && len(o.push[0]) > 0.01f, "dead centre: a finite push");
    }
    // F-691: the wall gives way beside a grip zone
    {
        check(zone_yield(-0.02f) == 0.0f && zone_yield(0.0f) == 0.0f && zone_yield(YIELD_NEAR_M) == 0.0f, "yield: inside a zone and up to 1 cm outside, no push");
        check(zone_yield(YIELD_FAR_M) == 1.0f && zone_yield(0.30f) == 1.0f, "yield: from 4 cm out, the whole push");
        check(near(zone_yield(0.025f), 0.5f), "yield: half way between, half the push");
        check(zone_yield(std::nanf("")) == 0.0f, "yield: a gap that is not a number pushes nothing");
        float was = -1.0f;
        bool rising = true;
        for (float g = -0.05f; g < 0.10f; g += 0.001f) { const float k = zone_yield(g); rising = rising && k >= was && k >= 0.0f && k <= 1.0f; was = k; }
        check(rising, "yield: never falls as the hand goes away, never outside 0..1");
        // the three stalls of 2026-12-26 (the palm held 0.1, 1.3 and 0.2 cm outside the edge): the push kept there is nothing
        check(zone_yield(0.001f) == 0.0f && zone_yield(0.013f) < 0.11f && zone_yield(0.002f) == 0.0f, "yield: at the three measured stalls the wall lets go");
    }
    if (g_bad == 0) std::printf("walltest: all checks pass\n");
    return g_bad == 0 ? 0 : 1;
}
