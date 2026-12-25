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

    Play h;   // by hand: a nudge is enough
    h.in.tap = true; h.run(0.3f);
    h.in.both = true; h.in.down_m = 0.10f; s = h.run(0.05f);
    check((s & GRABBED) && h.b.ang == 0.0f, "barrel: taken where it is, no jump");
    h.in.down_m = 0.115f; h.run(0.05f);
    check(h.b.ang > 0.05f && h.b.ang < 0.2f, "barrel: 1.5 cm down: it follows the hand, no more");
    h.in.down_m = 0.121f; s = h.run(0.5f);
    check((s & NUDGED) && (s & OPENED) && h.b.ang == 1.0f, "barrel: 2 cm down: it goes all the way open by itself");
    h.in.down_m = 0.05f; s = h.run(0.5f);
    check(s == 0 && h.b.ang == 1.0f, "barrel: the same LT does not shut it again");
    h.in.both = false; h.run(0.3f);
    check(h.b.ang == 1.0f && h.b.open, "barrel: let go open, it stays open");
    h.in.both = true; h.run(0.02f); h.in.down_m = 0.09f; s = h.run(0.1f);
    check(h.b.ang == 1.0f && !(s & NUDGED), "barrel: open and pulled further down: nothing");
    h.in.down_m = 0.069f; s = h.run(0.5f);
    check((s & NUDGED) && (s & SHUT) && (s & LATCH_SHUT) && h.b.ang == 0.0f && !h.b.latch && !h.b.blocks_fire(), "barrel: 2 cm up from there: all the way shut, the latch too, though the hand still holds on");
    h.in.both = false; h.run(0.2f); h.in.tap = true; h.run(0.3f);
    h.in.both = true; h.run(0.02f); h.in.down_m += 0.01f; h.run(0.02f); h.in.both = false; s = h.run(0.6f);
    check(h.b.ang == 0.0f && h.b.latch && !(s & SHUT), "barrel: let go before the nudge: still shut, its latch still open");
    Play c;
    c.in.both = true; s = c.run(0.1f); c.in.tap = true; s |= c.run(0.3f); c.in.down_m = 0.03f; s |= c.run(0.5f);
    check((s & LATCHED) && (s & OPENED), "barrel: LG + LT already held when B opens the latch: the nudge works");
    Play u;
    u.in.tap = true; u.run(0.3f); u.in.both = true; u.run(0.02f); u.in.down_m = -0.10f; u.run(0.1f); u.in.down_m = -0.079f; s = u.run(0.5f);
    check((s & OPENED), "barrel: the hand went up first: the nudge down counts from there");
}

struct Shell {   // the GM 79's chamber and the left hand at 90 pictures a second, the game's count kept beside it
    Chamber c;
    ChamberIn in;
    float now = 1.0f;
    int thrown = 0, back = 0, seated = 0;
    unsigned run(float seconds) {
        unsigned all = 0;
        for (int i = 0; i < (int)(seconds * 90.0f + 0.5f); ++i) {
            now += 1.0f / 90.0f;
            const unsigned s = c.step(in, now);
            if (s & SWAPS) in.spent = false;
            if (s & CASE_OUT) in.spent = false;
            if (s & LIVE_OUT) { in.live = false; ++in.carried; }
            if (s & SEATED) { in.live = true; --in.carried; ++seated; }
            if (s & THROWN) ++thrown;
            if (s & TO_POUCH) ++back;
            all |= s;
        }
        return all;
    }
};
static void chamber() {
    Shell a;   // Tefa 2026-12-25: a live one in the hand, brought to a barrel with a spent case in it
    a.in.open = a.in.spent = true; a.in.carried = 3;
    a.in.at_pouch = true; a.in.lg = true;
    check((a.run(0.05f) & TOOK_ONE) && a.c.held == Held::LIVE, "chamber: LG at the pouch takes one, though a case is still in the barrel");
    a.in.at_pouch = false; a.run(0.2f);
    a.in.at_well = true; a.in.away = false;
    unsigned s = a.run(0.02f);
    check((s & GOES_IN) && (s & SWAPS) && a.c.held == Held::IN, "chamber: brought to the chamber end, the swap begins by itself");
    s = a.run(1.0f);
    check(a.seated == 1 && a.in.carried == 2 && a.c.held == Held::CASE && a.thrown == 0, "chamber: the live one is in, the spent one stays in the hand");
    a.in.lg = false; s = a.run(0.05f);
    check((s & THROWN) && a.c.held == Held::EMPTY && a.thrown == 1, "chamber: until LG is let go");

    Shell b;   // LG let go the moment it has begun
    b.in.open = b.in.spent = true; b.in.carried = 1; b.in.at_pouch = b.in.lg = true; b.run(0.05f);
    b.in.at_pouch = false; b.in.at_well = true; b.in.away = false; b.run(0.02f); b.in.lg = false; b.run(1.0f);
    check(b.seated == 1 && b.in.live && b.thrown == 1 && b.back == 0 && b.c.held == Held::EMPTY, "chamber: LG let go in the middle: the round still goes in, the case falls at the end");
    Shell b2;
    b2.in.open = true; b2.in.carried = 1; b2.in.at_pouch = b2.in.lg = true; b2.run(0.05f);
    b2.in.at_pouch = false; b2.in.at_well = true; b2.run(0.02f); b2.in.lg = false; b2.run(0.05f); b2.in.lg = true; b2.run(1.0f);
    check(b2.seated == 1 && b2.c.held == Held::EMPTY && b2.thrown == 0, "chamber: an empty barrel: straight in, nothing is thrown");

    Shell d;   // an empty hand
    d.in.open = d.in.spent = d.in.at_well = true; d.in.carried = 2; d.in.lg = true;
    check((d.run(0.02f) & CASE_OUT) && d.c.held == Held::OUT, "chamber: LG there with an empty hand: the case comes out");
    d.run(0.5f);
    check(d.c.held == Held::CASE, "chamber: ... into the hand");
    d.in.at_well = false; d.in.at_pouch = true; s = d.run(0.05f);
    check((s & THROWN) && (s & TOOK_ONE) && d.c.held == Held::LIVE, "chamber: LG held into the pouch with the case: it is swapped for a live one there");
    d.in.at_pouch = false; d.in.lg = false; d.run(0.05f);
    check(d.back == 1 && d.in.carried == 2, "chamber: LG let go on the way: the live one is back in the pouch");

    Shell e;   // a live one in the barrel
    e.in.open = e.in.live = e.in.at_well = true; e.in.away = false; e.in.carried = 2; e.in.lg = true;
    check(e.run(0.3f) == 0 && e.in.live, "chamber: LG alone never takes a live one out");
    e.in.lt = true; s = e.run(0.5f);
    check((s & LIVE_OUT) && !(s & GOES_IN) && e.c.held == Held::LIVE && e.in.carried == 3, "chamber: LG + LT does, and it does not go straight back in");
    e.in.away = true; e.in.at_well = false; e.run(0.1f); e.in.away = false; e.in.at_well = true;
    check((e.run(0.02f) & GOES_IN), "chamber: ... only after the hand was away");
    Shell f;
    f.in.live = f.in.at_pouch = f.in.lg = true; f.in.carried = 4;
    check((f.run(0.05f) & NONE_THERE) && f.c.held == Held::EMPTY, "chamber: a loaded barrel: the pouch gives nothing");
    Shell g;
    g.in.spent = g.in.at_pouch = g.in.lg = true; g.in.carried = 1; g.run(0.05f); g.in.at_pouch = false; g.in.at_well = true; g.run(0.5f);
    check(g.c.held == Held::LIVE && g.seated == 0, "chamber: the barrel not open: nothing goes in");
    g.in.open = true;
    check((g.run(0.02f) & SWAPS), "chamber: ... until it falls open under the hand");

    bool order = true;   // the case is out before the live one starts in; every move ends where it should
    for (int i = 0; i <= 100; ++i) { const LoadMoves m = load_moves(0.01f * (float)i, true); if ((m.on_line > 0.0f && m.case_out < 1.0f) || (m.in > 0.0f && m.on_line < 1.0f)) order = false; }
    const LoadMoves end = load_moves(CASE_OUT_S + ROUND_GOES_IN_S + 0.001f, true), first = load_moves(0.0f, true);
    check(order && end.done && end.in == 1.0f && first.case_out == 0.0f && !first.done, "chamber: out first, then onto the line, then in");
}

static void gate() {
    Gate g;
    GateIn in;
    float t = 1.0f;
    g.start(false, false);
    in.at_pouch = true; in.free = 5; in.carried = 3; in.rg = true;
    check(g.step(in, t) == TOOK && g.rounds == 3, "gate: RG at the pouch takes what is carried, no more");
    check(g.step(in, t) == 0 && g.rounds == 3, "gate: held, it takes no more");
    in.at_pouch = false; in.at_cover = true; in.rt = true;
    check(g.step(in, t) == DOCKED && g.rounds == 3, "gate: RG held to the cover docks; RT already down puts nothing in");
    in.rt = false; g.step(in, t += 0.01f); in.rt = true;
    check(g.step(in, t += 0.01f) == ROUND_IN && g.rounds == 2 && g.need_turn, "gate: RT puts the first in");
    in.rt = false; g.step(in, t += 0.01f); in.rt = true;
    check(g.step(in, t += 0.01f) == 0 && g.rounds == 2, "gate: a quick second RT waits for the drum");
    in.rt = false;
    int turned = 0, went_in = 0;
    float turned_at = 0.0f, in_at = 0.0f;
    for (int i = 0; i < 90; ++i) {
        const unsigned s = g.step(in, t += 1.0f / 90.0f);
        if (s & TURNED) { ++turned; if (turned == 1) turned_at = t; }
        if (s & ROUND_IN) { ++went_in; in_at = t; }
    }
    check(went_in == 1 && g.rounds == 1 && turned_at > 0.0f && in_at - turned_at >= in.turn_s - 0.02f, "gate: the drum turns by itself, then that round goes in, one only");
    check(turned == 2 && !g.need_turn, "gate: ... and the drum turns again, no LT");
    in.rt = true;
    check(g.step(in, t += 0.01f) == (ROUND_IN | DONE) && g.rounds == 0, "gate: the last one ends it");
    Gate c;
    c.start(false, false);
    in = GateIn{};
    in.at_pouch = in.rg = true; in.free = in.carried = 2; c.step(in, t); in.at_pouch = false; in.at_cover = true; c.step(in, t); in.rt = true; c.step(in, t);
    in.rg = in.rt = false; c.step(in, t += 0.1f);
    check(c.rounds == 0 && (c.step(in, t += 0.2f) & TURNED), "gate: RG let go after one: the drum still turns to the next chamber");
    Gate b;
    in = GateIn{};
    b.start(true, false);
    in.rg = true; in.at_pouch = true; in.free = 0; in.carried = 9;
    check(b.step(in, t) == NONE_TO_TAKE && b.rounds == 0, "gate: a full drum takes nothing");
    in.at_pouch = false; b.step(in, t); in.at_pouch = true; in.free = 2;
    check(b.step(in, t) == TOOK && b.rounds == 2, "gate: RG held into the pouch counts as a press there");
    in.rg = false;
    check(b.step(in, t) == PUT_BACK && b.rounds == 0, "gate: RG let go puts them back");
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

// the revolvers' rounds in the hand: one trigger press for each, the rest waits in the palm (Tefa 2026-11-11, 2026-12-25)
void palm() {
    int w[HAND_MAX]{};
    const Free five[5] = {Free::EMPTY, Free::EMPTY, Free::EMPTY, Free::EMPTY, Free::EMPTY};
    check(hand_rounds(five, 5, 5, w) == 5 && w[0] == 0 && w[4] == 4, "hand: an empty drum shows all five, the hole's one at the fingertips");
    check(hand_rounds(five, 5, 2, w) == 2, "hand: no more than are held");
    const Free fresh[5] = {Free::EMPTY, Free::SPENT, Free::SPENT, Free::SPENT, Free::SPENT};
    check(hand_rounds(fresh, 5, 5, w) == 5 && w[0] == 0 && w[1] == 4 && w[4] == 1, "hand: spent chambers lend theirs, the far side first");
    const Free turned[5] = {Free::NO, Free::SPENT, Free::SPENT, Free::SPENT, Free::NO};   // one in, the next case falling
    check(hand_rounds(turned, 5, 4, w) == 3 && w[0] == 3, "hand: while a case falls one is missing in the palm, never at the fingertips");
    const Free full[7] = {};
    check(hand_rounds(full, 7, 3, w) == 0, "hand: live rounds are never taken out of the drum for it");

    // a right hand held palm down, fingers forward (x its left, y up, z forward): index on the left; the left hand is its mirror
    const PalmSet set{0.0f, 0.0f, 0.02f, 0.013f};
    const Vec3 wrist{0, 0, 0}, idx{0.03f, 0, 0.09f}, lit{-0.03f, 0, 0.09f};
    Pose r{}, l{}, next{};
    check(palm_row(false, wrist, idx, lit, set, 0, 1, r) && near(r.p.y, -0.02f), "palm: the right hand's rounds lie under it, not on its back");
    check(palm_row(true, wrist, lit, idx, set, 0, 1, l) && near(l.p.y, -0.02f), "palm: the left hand's too");
    check(near(r.p.x, 0.0f) && near(r.p.z, 0.054f), "palm: one alone lies in the middle");
    check(rotate(r.q, {0, 0, 1}).z > 0.999f, "palm: its nose toward the fingers");
    check(palm_row(false, wrist, idx, lit, set, 0, 4, r) && palm_row(false, wrist, idx, lit, set, 1, 4, next) && near(length(next.p - r.p), 0.013f), "palm: a round's width apart");
    check(palm_row(false, wrist, idx, lit, set, 3, 4, next) && near(r.p.x + next.p.x, 0.0f) && next.p.x < r.p.x, "palm: the row is centred, from the index to the little finger");
    check(!palm_row(false, wrist, wrist, wrist, set, 0, 1, r), "palm: no hand, no rounds");
    // a handful, not a ruler (Tefa 2026-12-25)
    PalmSet loose = set; loose.mess = 1.0f;
    const auto nose = [](const Pose& p) { return rotate(p.q, Vec3{0, 0, 1}); };
    const auto apart = [&](const Pose& p, const Pose& q) { const Vec3 u = nose(p), w2 = nose(q); return std::acos(std::fmin(1.0f, u.x * w2.x + u.y * w2.y + u.z * w2.z)) * 57.29578f; };
    bool crooked = true, near_row = true, out_ok = true;
    for (int a = 0; a < 5; ++a) {
        Pose neat{}, mine{}, other{};
        palm_row(false, wrist, idx, lit, set, a, 5, neat); palm_row(false, wrist, idx, lit, loose, a, 5, mine);
        if (a < 4) { palm_row(false, wrist, idx, lit, loose, a + 1, 5, other); crooked = crooked && apart(mine, other) > 5.0f; }
        near_row = near_row && length(mine.p - neat.p) < 0.011f && apart(mine, neat) < 27.0f;
        out_ok = out_ok && mine.p.y <= neat.p.y + 0.0001f;   // never deeper into the hand than the neat row
    }
    check(crooked, "palm: no two neighbours lie parallel");
    check(near_row && out_ok, "palm: ... all still in the palm, none sunk into it");
    Pose of5{}, of4{};
    palm_row(false, wrist, idx, lit, loose, 4, 5, of5); palm_row(false, wrist, idx, lit, loose, 3, 4, of4);
    check(apart(of5, of4) < 0.1f && near(of5.p.z, of4.p.z), "palm: one taken: the others keep the way they lie");
    palm_row(true, wrist, lit, idx, loose, 2, 5, l); palm_row(false, wrist, idx, lit, loose, 2, 5, r);
    check(nose(l).y < 0.0f && nose(r).y < 0.0f, "palm: a tilted nose points out of the palm in both hands");
}

int main() {
    drum(); flick(); barrel(); chamber(); gate(); palm(); places();
    std::printf("breechtest: %d checks, %d failed\n", checks, fails);
    return fails == 0 ? 0 : 1;
}
