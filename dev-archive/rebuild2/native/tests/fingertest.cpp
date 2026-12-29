// fingertest.cpp -- the shipped finger sums (src/fingermath.h) against cases worked out by hand. No game. tools/build.sh.
#include "../src/fingermath.h"
#include <cstdio>
#include <initializer_list>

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
    // 2026-12-17 (stage 2, Tefa's question 13): each shape kind its own air; a pair keeps the larger of the two airs
    {
        const Airs mine{0.001f, 0.002f, 0.003f, 0.004f, 0.005f, 0.006f}, theirs{0.0f, 0.0f, 0.0f, 0.0f, 0.009f, 0.0f};
        const Arm a = build(fl, {0, 0, 0}, {-0.27f, 0, 0}, s, mine);
        check(near(a.shape[0].air, 0.001f) && near(a.shape[1].air, 0.002f) && near(a.shape[2].air, 0.003f), "a finger's three bones: knuckle, middle, tip air");
        check(near(a.shape[12].air, 0.004f) && near(a.shape[PALM].air, 0.005f) && near(a.shape[FOREARM].air, 0.006f), "thumb, palm, forearm air");
        const Gaps ga = measure(a, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s, theirs));
        check(ga.with[1] == PALM && near(ga.air[1], 0.009f), "under the other palm: the palm's larger air counts");
        check(near(measure(a, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s)).air[1], 0.001f) || near(measure(a, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s)).air[1], 0.002f) || near(measure(a, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s)).air[1], 0.003f), "no air on the other side: the finger bone's own");
        check(near(measure(left, build(fr, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s)).air[0], 0.0f), "no airs given: none (b249 kept its one number in the rule)");
    }
    // a finger that is not there: touches nothing, and nothing touches it
    V fg[FINGERS][BONES];
    for (int f = 0; f < FINGERS; ++f) for (int b = 0; b < BONES; ++b) fg[f][b] = fr[f][b];
    fg[1][1] = fg[1][0]; fg[1][2] = fg[1][0];                            // the middle finger folded to a point
    const Arm holed = build(fg, {0, 0.018f, 0}, {-0.27f, 0.018f, 0}, s);
    check(holed.gone[1] && !holed.gone[0], "a finger folded to a point is gone");
    check(measure(holed, left).with[1] == -1, "a gone finger touches nothing");
    const Gaps g3 = measure(left, holed);
    for (int f = 0; f < FINGERS; ++f) check(g3.with[f] < 3 || g3.with[f] > 5, "nothing touches a gone finger");

    // THE BEND, both hands answering the same overlap (the twitch Tefa saw on b243). A toy pair of fingers: the gap is
    // start + mm_true x (bend of one + bend of the other). Whatever the lever's error (the real movement 0.5 to 2 x the
    // guessed one), the gap must settle between 0 and the air kept, and never swing in again once it is out.
    const BendRule rule{0.35f, 3.0f, 2.0f, 0.25f, 2.0f, 1.25f, 0.015f, 0.25f};
    for (float err : {0.5f, 1.0f, 2.0f})
        for (float start : {-3.0f, -12.0f, -40.0f}) {
            const float lever = 0.07f, guessed = lever * 1.25f * 1000.0f * 3.14159265f / 180.0f, real = guessed * err;
            float a = 0, b = 0, gap_mm = start;
            int swings = 0;
            bool out = false;
            for (int i = 0; i < 400; ++i) {
                a = bend_next(a, gap_mm, lever, 1.0f, 50.0f, rule);
                b = bend_next(b, gap_mm, lever, 1.0f, 50.0f, rule);
                gap_mm = start + real * (a + b);
                if (gap_mm >= 0.0f) out = true; else if (out) { ++swings; out = false; }
            }
            check(gap_mm > -0.05f && gap_mm <= 2.6f && swings == 0, "two fingers on one overlap settle without a swing");
        }
    // the old rule's failure, kept as a case: hands apart again, the bend runs all the way back
    float back = 30.0f;
    for (int i = 0; i < 100; ++i) back = bend_next(back, 150.0f, 0.07f, 1.0f, 50.0f, rule);
    check(back == 0.0f, "air around it: the bend runs back to nothing");
    check(bend_next(5.0f, -4.0f, 0.07f, 0.1f, 50.0f, rule) == 5.0f && bend_next(5.0f, -4.0f, 0.005f, 1.0f, 50.0f, rule) == 5.0f, "from the side, or at the knuckle: held, not bent");
    check(bend_next(11.9f, -30.0f, 0.07f, 1.0f, 12.0f, rule) == 12.0f, "the thumb's limit");
    // WHICH WAY, from everything a finger is inside. A finger along +x from a knuckle at the origin, bending about +z
    // (more bend carries its points toward +y). One fat shape under it: the way out is up, more bend.
    {
        const Sizes thin{0.010f, 0.009f, 0.008f, 0.011f, 0.010f, 0.010f};
        V me_f[FINGERS][BONES], far_f[FINGERS][BONES];
        for (int f = 0; f < FINGERS; ++f) for (int b = 0; b < BONES; ++b) { me_f[f][b] = {0.04f * (float)b, 0, 1.0f + (float)f}; far_f[f][b] = {5.0f + (float)b, 5.0f, (float)f}; }
        for (int b = 0; b < BONES; ++b) me_f[0][b] = {0.04f * (float)b, 0, 0};
        const Arm me = build(me_f, {-0.1f, 0, 1.0f}, {-0.4f, 0, 1.0f}, thin);
        const Knuckle k{{0, 0, 0}, {0, 0, 1}};
        Arm under = build(far_f, {5, 5, 5}, {6, 5, 5}, thin), both = under;
        under.shape[PALM] = {{0.06f, -0.012f, -0.05f}, {0.06f, -0.012f, 0.05f}, 0.010f};       // crossing under the finger, 12 mm below its line
        const Turn up = turn_of(me, under, 0, k, 0.015f);
        check(up.along > 0.9f && near(up.lever_m, 0.06f, 0.005f), "one shape under the finger: more bend is the way out");
        both.shape[PALM] = under.shape[PALM];
        both.shape[FOREARM] = {{0.06f, 0.012f, -0.05f}, {0.06f, 0.012f, 0.05f}, 0.010f};       // and the same above it
        check(std::fabs(turn_of(me, both, 0, k, 0.015f).along) < 0.05f, "squeezed between two shapes: no way wins, the finger holds");
        check(bend_next(20.0f, -6.0f, 0.06f, turn_of(me, both, 0, k, 0.015f).along, 50.0f, rule) == 20.0f, "and its bend does not move");
    }

    // 2026-12-18 (RE8-179): an ADDED zone sphere on the other arm counts as one of its shapes. The other hand far away
    // (5 m), one added ball of 1 cm sitting 3 cm above the left middle finger's middle bone: 3 cm less 1 cm less 0.9 cm
    {
        V far_f[FINGERS][BONES];
        for (int f = 0; f < FINGERS; ++f) for (int b = 0; b < BONES; ++b) far_f[f][b] = {fl[f][b].x + 5, 5, 5};
        Arm other = build(far_f, {5, 5, 5}, {4.7f, 5, 5}, s);
        check(measure(left, other).gap[1] > 4.0f, "far away: no added shapes, nothing near");
        other.extra[0] = {{0.145f, 0.03f, 0}, {0.145f, 0.03f, 0}, 0.010f, 0.004f};
        other.extras = 1;
        const Gaps ge = measure(left, other);
        check(near(ge.gap[1], 0.03f - 0.010f - 0.009f) && ge.with[1] == SHAPES, "an added zone sphere is measured, numbered after the 17");
        check(near(ge.air[1], 0.004f), "its own air counts");
        other.extras = EXTRA_MAX + 50;   // a count past the room is held to it, never read past the list
        check(shapes_of(other) == SHAPES + EXTRA_MAX, "the count is held to EXTRA_MAX");
        other.extras = 1;
        // the added shape on the arm ITSELF is never measured against its own fingers
        Arm self = left;
        self.extra[0] = {{0.145f, 0.0f, 0}, {0.145f, 0.0f, 0}, 0.010f, 0.0f};
        self.extras = 1;
        check(near(measure(self, other).gap[1], ge.gap[1]), "an arm's own added shapes do not touch its own fingers");
    }
    // 2026-12-19 (RE8-198): the gun's own shapes as a plain list: the same ball, measured by measure_tubes, numbered 0
    {
        const Tube gunlist[2] = {{{3, 3, 3}, {3, 3, 3.1f}, 0.01f, 0.0f}, {{0.145f, 0.03f, -0.05f}, {0.145f, 0.03f, 0.05f}, 0.010f, 0.0f}};
        const Gaps gg = measure_tubes(left, gunlist, 2);
        check(near(gg.gap[1], 0.03f - 0.010f - 0.009f) && gg.with[1] == 1, "a gun shape is measured, numbered in its own list");
        check(measure_tubes(left, gunlist, 0).with[1] == -1, "no gun shapes: nothing measured");
        check(measure_tubes(left, gunlist, 2, 1).gap[1] >= gg.gap[1] - 1e-6f, "the outer bones alone are never nearer than the whole finger");
        check(measure_tubes(left, gunlist, 2).gap[1] < 0.02f && measure_tubes(left, gunlist, 1).gap[1] > 2.0f, "only the first n are read");
        // RE8-199: a gun shape keeps only its own air, even when the finger's own is larger
        Tube metal = gunlist[1];
        metal.air = 0.0005f; metal.sole_air = true;
        Arm fat = left;
        for (Tube& t : fat.shape) t.air = 0.004f;
        check(near(measure_tubes(fat, &metal, 1).air[1], 0.0005f), "the gun's own air alone counts (the finger rests on the metal)");
        metal.sole_air = false;
        check(near(measure_tubes(fat, &metal, 1).air[1], 0.004f), "without it the larger air counts, as before");
    }
    // RE8-199: WRAP: a finger with air closes toward the gun, a little a frame; inside or already on it, it holds
    {
        const BendRule wr{0.35f, 3.0f, 0.5f, 0.25f, 2.0f, 1.25f, 0.015f, 0.25f};
        const float b1 = wrap_next(0.0f, 6.0f, 0.06f, 1.0f, 50.0f, wr);
        check(b1 > 0.0f && b1 <= 3.0f, "air of 6 mm, more bend goes toward the gun: it bends in, at most 3 degrees a frame");
        check(wrap_next(0.0f, 6.0f, 0.06f, -1.0f, 50.0f, wr) < 0.0f, "less bend goes toward it: it opens toward it");
        check(wrap_next(5.0f, 0.7f, 0.06f, 1.0f, 50.0f, wr) == 5.0f, "on the metal (within its air and the tolerance): it holds");
        check(wrap_next(5.0f, -1.0f, 0.06f, 1.0f, 50.0f, wr) == 5.0f, "inside: wrap leaves it to the push out");
        check(wrap_next(5.0f, 6.0f, 0.06f, 0.1f, 50.0f, wr) == 5.0f, "the gun beside the finger's swing: it holds");
        float b = 0.0f;
        for (int i = 0; i < 200; ++i) {   // a finger closing on a surface 6 mm away: the gap shrinks as it bends; it settles on its air
            const float gap = 6.0f - b * (0.06f * 1.25f * 1000.0f * 3.14159265f / 180.0f);
            b = wrap_next(b, gap, 0.06f, 1.0f, 50.0f, wr);
        }
        const float final_gap = 6.0f - b * (0.06f * 1.25f * 1000.0f * 3.14159265f / 180.0f);
        check(final_gap > 0.0f && final_gap < 0.5f + WRAP_TOL_MM + 0.05f, "it settles ON the metal: never inside, within its air and the tolerance");
        const Knuckle k{{0, 0, 0}, {0, 0, 1}};
        check(toward_of(k, {0.05f, 0, 0}, {0, -1, 0}).along > 0.9f && toward_of(k, {0.05f, 0, 0}, {0, 1, 0}).along < -0.9f, "the bend moves the point up: a gun above = +1, below = -1");
    }
    {   // F-742: tilt and turn each move an added sphere's line by their whole angle, whatever way the bone lies; none = the line as it was
        const V lines[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.6f, 0.0f, 0.8f}, {0.1f, 0.2f, 0.974679f}};
        const float deg = 3.14159265f / 180.0f;
        for (const V& d : lines) {
            check(len(aimed(d, 0, 0) - d) < 1e-5f, "no tilt, no turn: the line stays");
            check(std::fabs(std::acos(dot(aimed(d, 30 * deg, 0), d)) - 30 * deg) < 1e-3f, "30 degrees of tilt move it 30 degrees");
            check(std::fabs(std::acos(dot(aimed(d, 0, 30 * deg), d)) - 30 * deg) < 1e-3f, "30 degrees of turn move it 30 degrees");
            check(std::fabs(dot(aimed(d, 30 * deg, 0) - d, aimed(d, 0, 30 * deg) - d) - (1 - std::cos(30 * deg)) * (1 - std::cos(30 * deg))) < 1e-3f, "... and in two ways square to each other");
            check(std::fabs(len(aimed(d, 0.7f, -1.1f)) - 1) < 1e-4f, "still a line of length one");
        }
    }
    if (fails == 0) std::printf("fingertest: all checks pass\n");
    return fails == 0 ? 0 : 1;
}
