// fingertest.cpp -- the shipped finger sums (src/fingermath.h) against cases worked out by hand. No game. tools/build.sh.
#include "../src/fingermath.h"
#include <cstdio>

using namespace vr8::fingermath;
static int fails = 0;
static void check(bool ok, const char* what) { if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }
static bool near(float a, float b, float tol = 1e-4f) { return std::fabs(a - b) < tol; }

int main() {
    V p{}, q{};
    // two parallel tubes 5 cm apart, 1 cm thick each: 3 cm of air
    check(near(gap({{0, 0, 0}, {0.1f, 0, 0}, 0.01f}, {{0, 0.05f, 0}, {0.1f, 0.05f, 0}, 0.01f}, p, q), 0.03f), "parallel tubes");
    // crossing tubes, one 2 cm above the other: the nearest points are where they cross
    check(near(gap({{-0.1f, 0, 0}, {0.1f, 0, 0}, 0.005f}, {{0, 0.02f, -0.1f}, {0, 0.02f, 0.1f}, 0.005f}, p, q), 0.01f) && near(p.x, 0) && near(q.z, 0), "crossing tubes");
    // end to end on one line: 4 cm between the ends
    check(near(gap({{0, 0, 0}, {0.1f, 0, 0}, 0.0f}, {{0.14f, 0, 0}, {0.2f, 0, 0}, 0.0f}, p, q), 0.04f) && near(p.x, 0.1f) && near(q.x, 0.14f), "end to end");
    // a ball (a == b) against a tube: 3 cm from the line, radii 1 cm + 1 cm
    check(near(gap({{0.05f, 0.03f, 0}, {0.05f, 0.03f, 0}, 0.01f}, {{0, 0, 0}, {0.1f, 0, 0}, 0.01f}, p, q), 0.01f), "ball against tube");
    // overlapping: negative by the overlap
    check(near(gap({{0, 0, 0}, {0.1f, 0, 0}, 0.01f}, {{0, 0.015f, 0}, {0.1f, 0.015f, 0}, 0.01f}, p, q), -0.005f), "overlap is negative");

    // a flat hand along +x: knuckles at x = 0.09, bones 4 / 3 / 2.4 cm; the thumb out to the side
    const Sizes s{0.010f, 0.009f, 0.008f, 0.011f, 0.03f, 0.04f};
    V fl[FINGERS][BONES], fr[FINGERS][BONES];
    for (int f = 0; f < FINGERS; ++f) {
        const float z = 0.02f * (float)(f - 1);
        fl[f][0] = {0.09f, 0, z}; fl[f][1] = {0.13f, 0, z}; fl[f][2] = {0.16f, 0, z};
    }
    const Arm left = build(fl, {0, 0, 0}, {-0.27f, 0, 0}, s);
    check(near(left.shape[2].b.x, 0.16f + 0.03f * TIP_K), "the tip is the last bone carried on");
    check(near(left.shape[PALM].b.x, 0.09f) && near(left.shape[FOREARM].a.x, -0.27f), "palm and forearm");
    // the other hand the same, 10 cm above. The middle finger's knuckle bone starts right under the END of the other
    // hand's palm tube (3 cm thick), which is nearer than the finger above it: 10 cm less 3 cm less 1 cm, straight down
    for (int f = 0; f < FINGERS; ++f) for (int b = 0; b < BONES; ++b) { fr[f][b] = fl[f][b]; fr[f][b].y += 0.10f; }
    const Gaps g = measure(left, build(fr, {0, 0.10f, 0}, {-0.27f, 0.10f, 0}, s));
    check(near(g.gap[1], 0.10f - 0.030f - 0.010f) && g.with[1] == PALM && near(g.normal[1].y, -1.0f), "finger under the other palm: the gap, the shape, the way out");
    // the index finger sits 2 cm to the side of that palm's line: the slanted distance, less the same radii
    check(near(g.gap[0], std::sqrt(0.10f * 0.10f + 0.02f * 0.02f) - 0.040f) && g.with[0] == PALM, "the finger beside it: the slanted gap");
    // the other hand lowered to 1.8 cm above: the middle finger is 4 cm less 1.8 cm inside that palm
    for (int f = 0; f < FINGERS; ++f) for (int b = 0; b < BONES; ++b) fr[f][b].y = 0.018f;
    const Gaps g2 = measure(left, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s));
    check(near(g2.gap[1], 0.018f - 0.040f), "inside: negative by the overlap");
    if (fails == 0) std::printf("fingertest: all checks pass\n");
    return fails == 0 ? 0 : 1;
}
