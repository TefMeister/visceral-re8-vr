// sidestest.cpp -- the SHIPPED table of sides and its mirror (src/sidestable.h), no game (2026-12-30, RE8-273 + RE8-274).
// tools/build.sh runs it. The numbers of the mirror check are the game's own (the two mountings of the M1851 Wolfsbane).
#include "../src/sidestable.h"

#include <cmath>
#include <cstdio>
#include <cwchar>

using namespace vr8;

namespace {
int g_bad = 0, g_done = 0;
void check(bool ok, const char* what) { ++g_done; if (!ok) { ++g_bad; std::printf("sidestest: FAILED: %s\n", what); } }

struct V { double x, y, z; };
struct Q { double x, y, z, w; };
Q mul(Q a, Q b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
V turn(Q q, V v) { const Q r = mul(mul(q, Q{v.x, v.y, v.z, 0}), Q{-q.x, -q.y, -q.z, q.w}); return {r.x, r.y, r.z}; }
Q about(int axis, double deg) {
    const double h = deg * 3.14159265358979 / 360.0, s = std::sin(h);
    return {axis == 0 ? s : 0, axis == 1 ? s : 0, axis == 2 ? s : 0, std::cos(h)};
}
Q euler(double x, double y, double z) { return mul(mul(about(1, y), about(0, x)), about(2, z)); }   // the engine's order (handpose.cpp, measured)
double apart_deg(Q a, Q b) {
    const double d = std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return 2.0 * std::acos(d > 1.0 ? 1.0 : d) * 180.0 / 3.14159265358979;
}
double apart(V a, V b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
struct P { V p; Q q; };
P join(P a, P b) { const V r = turn(a.q, b.p); return {{a.p.x + r.x, a.p.y + r.y, a.p.z + r.z}, mul(a.q, b.q)}; }
P flip(P a) { return {sides::mirrored_place(a.p), sides::mirrored_turn(a.q)}; }
} // namespace

int main() {
    using namespace sides;
    // THE GUN IN THE RIGHT HAND: every slot the hands' code named before the table (bridge.h's numbers written out, so a row that
    // is changed by accident is caught here and not in the headset)
    const Side &gun = holder(false), &work = worker(false);
    check(gun.right() && !work.right(), "right-handed: the right hand holds the gun, the left hand works on it");
    check((int)work.grip == 40 && (int)work.trigger == 41 && (int)work.low == 44 && (int)work.high == 45, "the left hand's buttons");
    check((int)work.asleep == 12 && (int)work.at == 24 && (int)work.turn == 50, "the left controller");
    check((int)gun.grip == 42 && (int)gun.trigger == 43 && (int)gun.low == 46 && (int)gun.high == 47, "the right hand's buttons");
    check((int)gun.asleep == 13 && (int)gun.at == 27 && (int)gun.turn == 54, "the right controller");
    check(work.ik == 1 && gun.ik == 0, "the game's list of hands: right first");
    check(work.hand == 0 && gun.hand == 1, "the pulses: 0 left, 1 right");
    check(std::wcscmp(work.wrist, L"L_Hand") == 0 && std::wcscmp(gun.wrist, L"R_Hand") == 0, "the wrists");
    // THE GUN IN THE LEFT HAND: the same two rows, the other way round
    check(&holder(true) == &work && &worker(true) == &gun, "left-handed: the two rows change places");

    // THE MIRROR
    const P right{{-0.058, -0.031, -0.001}, euler(19.9, -81.6, -77.0)}, left{{0.062, -0.037, 0.010}, euler(14.0, 96.0, 85.0)};
    const P m = flip(right);
    check(apart_deg(m.q, left.q) < 16.0 && apart_deg(right.q, left.q) > 140.0, "the Wolfsbane's right mounting mirrored turns as its left one");
    check(apart(m.p, left.p) < 0.014, "... and sits where its left one sits");
    const P twice = flip(m);
    check(apart(twice.p, right.p) < 1e-12 && apart_deg(twice.q, right.q) < 1e-5, "mirrored twice = as it was");
    // poses mirrored one by one still fit together: hand to gun to magazine
    const P a{{0.11, -0.04, 0.05}, euler(100.5, -11.5, 131.5)}, b{{-0.02, 0.07, -0.13}, euler(-33.0, 51.0, 12.0)};
    const P whole = flip(join(a, b)), parts = join(flip(a), flip(b));
    check(apart(whole.p, parts.p) < 1e-12 && apart_deg(whole.q, parts.q) < 1e-5, "a chain mirrored whole = its links mirrored one by one");
    // a point left of the gun's middle is as far right of it, no higher and no further forward
    const V v = mirrored_place(V{0.03, -0.125, 0.4});
    check(v.x == -0.03 && v.y == -0.125 && v.z == 0.4, "a place: only left and right change");

    std::printf("sidestest: %d checks, %d failed\n", g_done, g_bad);
    return g_bad == 0 ? 0 : 1;
}
