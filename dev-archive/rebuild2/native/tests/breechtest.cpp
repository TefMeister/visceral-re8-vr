// breechtest.cpp -- the shipped rules of the guns that open to load (src/breechmath.h), played through by hand. No game.
// tools/build.sh runs it.
#include "../src/breechmath.h"
#include <cstdio>

using namespace vr8;
using namespace vr8::breechmath;
static int fails = 0, checks = 0;
static void check(bool ok, const char* what) { ++checks; if (!ok) { std::printf("FAIL %s\n", what); ++fails; } }
static bool near(float a, float b, float tol = 1e-3f) { return std::fabs(a - b) < tol; }

static void drum() {
    Drum d;
    DrumIn in;
    in.lt = true;
    check(d.step(in) == DrumSays::NOTHING && !d.open, "drum: LT with no hand on it does nothing");
    in.docked = true;
    check(d.step(in) == DrumSays::TAKEN, "drum: LG + LT takes it");
    in.left_m = 0.03f;
    check(d.step(in) == DrumSays::NOTHING && near(d.pulled, 0.6f) && !d.open, "drum: 3 cm out is not open yet");
    in.lt = false;
    check(d.step(in) == DrumSays::SLIPPED && d.pulled == 0.0f && !d.open, "drum: LT let go early: it stays shut");
    in.lt = true; d.step(in); in.left_m = 0.081f;
    check(d.step(in) == DrumSays::OPENED && d.open, "drum: 5 cm from where it was taken opens it");
    in.in_hand = 3; in.free = 3;
    check(d.step(in) == DrumSays::NOTHING, "drum: the LT that opened it loads nothing");
    in.lt = false; d.step(in); in.lt = true;
    check(d.step(in) == DrumSays::LOAD && d.step(in) == DrumSays::NOTHING, "drum: one round per LT press");
    in.in_hand = 0; in.lt = false; d.step(in); in.lt = true;
    check(d.step(in) == DrumSays::SHUT && !d.open, "drum: LT with no round in the hand shuts it");
    check(d.step(in) == DrumSays::NOTHING && !d.dragging, "drum: the LT that shut it does not take it again");
    in.lt = false; d.step(in); in.lt = true;
    check(d.step(in) == DrumSays::TAKEN, "drum: a fresh LT does");
    in.docked = false;
    check(d.step(in) == DrumSays::NOTHING && !d.dragging, "drum: LG let go drops the drag");
    d.open = true; d.shut();
    check(!d.open, "drum: a flick shuts it");
}

static void flick() {
    Flick f;
    int got = 0;
    for (int i = 0; i <= 8 && got == 0; ++i) got = f.step({0.02f * (float)i, 0, 0}, 1.0f + 0.011f * (float)i);
    check(got == 1, "flick: 1.8 m/s to the right shuts it");
    check(f.step({1, 0, 0}, 1.2f) == 0, "flick: not twice within its rest");
    Flick g; got = 0;
    for (int i = 0; i <= 8 && got == 0; ++i) got = g.step({0, 0.025f * (float)i, 0}, 1.0f + 0.011f * (float)i);
    check(got == 2, "flick: 2.3 m/s up shuts it");
    Flick h; got = 0;
    for (int i = 0; i <= 60 && got == 0; ++i) got = h.step({0.008f * (float)i, 0, 0}, 1.0f + 0.011f * (float)i);
    check(got == 0, "flick: walking pace (0.7 m/s) does not");
    Flick l; got = 0;
    for (int i = 0; i <= 8 && got == 0; ++i) got = l.step({-0.03f * (float)i, 0, 0}, 1.0f + 0.011f * (float)i);
    check(got == 0, "flick: to the left does not");
}

struct Play {   // the barrel at 90 pictures a second
    Barrel b;
    BarrelIn in;
    float now = 1.0f;
    unsigned run(float seconds) {
        unsigned says = 0;
        for (int i = 0; i < (int)(seconds * 90.0f + 0.5f); ++i) { now += 1.0f / 90.0f; says |= b.step(in, now, 1.0f / 90.0f); in.tap = false; }
        return says;
    }
};
static void barrel() {
    Play p;
    p.in.pitch_rate = -600.0f;
    check(p.run(0.3f) == 0 && p.b.ang == 0.0f, "barrel: a flick with the latch shut opens nothing");
    p.in.pitch_rate = 0.0f; p.in.both = true;
    check((p.run(0.1f) & LATCHED) && p.b.ang == 0.0f, "barrel: LG + LT with the latch shut is refused");
    p.in.both = false; p.run(0.1f); p.in.tap = true;
    check((p.run(0.3f) & LATCH_OPEN) && p.b.latch && p.b.blocks_fire(), "barrel: B opens the latch, and no shot goes off then");
    p.in.pitch_rate = -600.0f; unsigned s = p.run(0.02f); p.in.pitch_rate = 0.0f; s |= p.run(0.5f);
    check((s & FELL) && (s & OPENED) && p.b.open && p.b.ang == 1.0f, "barrel: a flick down, and it falls all the way open");
    p.in.tap = true;
    check((p.run(0.2f) & HANGS) && p.b.latch, "barrel: B does nothing to an open one");
    p.in.pitch_rate = 600.0f; s = p.run(0.02f); p.in.pitch_rate = 0.0f; s |= p.run(0.4f);
    check((s & SWUNG) && (s & SHUT) && (s & LATCH_SHUT) && !p.b.latch && !p.b.open && !p.b.blocks_fire(), "barrel: a flick up shuts it, the latch shuts itself, it fires again");

    Play h;   // by hand
    h.in.tap = true; h.run(0.3f);
    h.in.both = true; h.in.down_m = 0.10f; s = h.run(0.05f);
    check((s & GRABBED) && h.b.ang == 0.0f, "barrel: taken where it is, no jump");
    h.in.down_m = 0.10f + BARREL_WAY_M * 0.5f; h.run(0.05f);
    check(near(h.b.ang, 0.5f), "barrel: half the way down is half open");
    h.in.down_m = 0.10f + BARREL_WAY_M * 1.3f; s = h.run(0.05f);
    check((s & OPENED) && h.b.ang == 1.0f, "barrel: pulled all the way it is open");
    h.in.both = false; h.run(0.3f);
    check(h.b.ang == 1.0f && h.b.open, "barrel: let go open, it stays open");
    h.in.both = true; h.run(0.02f); h.in.down_m -= BARREL_WAY_M; s = h.run(0.4f);
    check((s & SHUT) && (s & LATCH_SHUT) && h.b.ang == 0.0f, "barrel: lifted shut, the latch shuts though the hand still holds on");
    h.in.both = false; h.run(0.2f); h.in.tap = true; h.run(0.3f);
    h.in.both = true; h.in.down_m = 0.0f; h.run(0.02f); h.in.down_m = BARREL_WAY_M * 0.4f; h.run(0.02f); h.in.both = false; s = h.run(0.6f);
    check((s & LET_GO) && h.b.open, "barrel: let go part way, it falls open");
    Play c;
    c.in.tap = true; c.run(0.3f); c.in.both = true; c.run(0.02f); c.in.down_m = BARREL_WAY_M * 0.04f; c.run(0.02f); c.in.both = false; s = c.run(0.3f);
    check((s & SHUT) && c.b.ang == 0.0f, "barrel: let go almost shut, it clicks shut");
}

static void gate() {
    Gate g;
    GateIn in;
    g.start(false, false, false);
    in.at_pouch = true; in.free = 5; in.carried = 3; in.rg = true;
    check(g.step(in) == TOOK && g.rounds == 3, "gate: RG at the pouch takes what is carried, no more");
    check(g.step(in) == 0 && g.rounds == 3, "gate: held, it takes no more");
    in.at_pouch = false; in.at_cover = true; in.rt = true;
    check(g.step(in) == DOCKED && g.rounds == 3, "gate: RG held to the cover docks; RT already down puts nothing in");
    in.rt = false; g.step(in); in.rt = true;
    check(g.step(in) == ROUND_IN && g.rounds == 2 && g.need_turn, "gate: RT puts the first in");
    in.rt = false; g.step(in); in.rt = true;
    check(g.step(in) == TURN_FIRST && g.rounds == 2, "gate: not the next before the drum has turned");
    in.rt = false; in.lt = true;
    check(g.step(in) == TURNED && !g.need_turn, "gate: LT turns it");
    in.lt = false; g.step(in); in.lt = true;
    check(g.step(in) == NO_TURN, "gate: LT turns it once per round");
    in.lt = false; in.rt = true; g.step(in); in.rt = false; in.lt = true; g.step(in); in.lt = false; in.rt = true;
    check(g.step(in) == (ROUND_IN | DONE) && g.rounds == 0, "gate: the last one ends it");
    Gate b;
    in = GateIn{};
    b.start(true, false, false);
    in.rg = true; in.at_pouch = true; in.free = 0; in.carried = 9;
    check(b.step(in) == NONE_TO_TAKE && b.rounds == 0, "gate: a full drum takes nothing");
    in.at_pouch = false; b.step(in); in.at_pouch = true; in.free = 2;
    check(b.step(in) == TOOK && b.rounds == 2, "gate: RG held into the pouch counts as a press there");
    in.rg = false;
    check(b.step(in) == PUT_BACK && b.rounds == 0, "gate: RG let go puts them back");
}

static void places() {
    // the gun's own axes: +x its left, +y up, +z the muzzle's way
    const Pose d = crane({0, 0.05f, 0.10f}, 0.03f, 90.0f);
    const Vec3 at = d.p + rotate(d.q, {0, 0.05f, 0.10f});
    check(near(at.x, 0.03f) && near(at.y, 0.02f) && near(at.z, 0.10f), "crane: the drum swings out to the LEFT and down, not along the barrel");
    const Pose shut = crane({0, 0.05f, 0.10f}, 0.03f, 0.0f);
    check(near(length(shut.p), 0.0f), "crane: at no angle nothing moves");
    // the barrel tips about its own x (the gun's left): its muzzle goes down
    const Pose b = hinged({{0, 0, 0.2f}, {0, 0, 0, 1}}, {1, 0, 0}, 40.0f);
    const Vec3 muzzle = b.p + rotate(b.q, {0, 0, 0.5f}), hinge = b.p + rotate(b.q, {0, 0, 0.2f});
    check(muzzle.y < -0.15f && near(length(hinge - Vec3{0, 0, 0.2f}), 0.0f), "barrel: the muzzle tips down, the hinge stays");
    const Pose there = posemath::mul(b, posemath::inverse(b));
    check(near(length(there.p), 0.0f) && near(std::fabs(there.q.w), 1.0f), "a move and its way back is no move");
}

int main() {
    drum(); flick(); barrel(); gate(); places();
    std::printf("breechtest: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
