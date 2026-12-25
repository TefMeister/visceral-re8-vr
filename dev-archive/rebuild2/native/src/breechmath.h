// breechmath.h -- rebuild 2 (2026-12-25, RE8-224): THE RULES of the guns that open to load, with no game in them, so
// native/tests/breechtest.cpp runs the shipped rules. breech.cpp and gateload.cpp feed them the hands and draw what they say.
//
// The rules and the numbers are the old build's (breech.cpp, gate.cpp; engine-research/inbox/2026-12-22-reader-guns-that-open-
// to-load.md), each with Tefa's word where there is one:
//   Drum    the Handcannon PZ: LG on the drum, LT held and the hand dragged out to the left opens it; one round per LT; LT with
//           no round in the hand shuts it, or a flick of the gun hand right or up (2026-10-27, 11-01).
//   Barrel  the GM 79: right B flicks the latch; then a flick muzzle-down, or LG + LT on its top or its front grip and "even a
//           little bit of motion controller movement in the direction, down when opening, up when closing" (Tefa 2026-12-25):
//           the barrel goes the whole way by itself. Shut, the latch shuts itself (2026-11-25).
//   Chamber the GM 79's one round and the left hand. Tefa 2026-12-25: no hand docks at the chamber any more; "once bringing the
//           ammo to the activation zone the animation takes over and shows the reload regardless of LG being held or not". A
//           spent case still in there is swapped: it comes out, the live one goes in, the case stays in the hand until LG
//           is let go.
//   Gate    the Wolfsbane, once its cover is open and the left hand has the gun: RG at the pouch takes the rounds, RG held to
//           the cover docks the right hand, RT puts them in one at a time, and the left hand turns the drum by itself after
//           each (Tefa 2026-12-25; until then LT turned it, 2026-11-06).
#pragma once
#include "posemath.h"

namespace vr8::breechmath {

using posemath::Pose;

// ---- the gun hand's flick that shuts an open drum (after Andyalpa's RE7 gesture, made firmer: Tefa 2026-11-01, worn: "flick is
// too sensitive"). `p`: the right controller seen from where the headset faces: x right, y up, z ahead.
constexpr float FLICK_MIN_S = 0.035f, FLICK_MAX_S = 0.17f, FLICK_COOL_S = 0.8f;
constexpr float FLICK_RIGHT_M = 0.07f, FLICK_RIGHT_MS = 1.3f, FLICK_UP_M = 0.08f, FLICK_UP_MS = 1.6f;
struct Flick {
    Vec3 from{};
    float t = -10.0f, cool = -10.0f;
    int step(const Vec3& p, float now) {   // 0 none, 1 right, 2 up
        if (now < cool) return 0;
        if (now - t > FLICK_MAX_S) { from = p; t = now; return 0; }
        const float dt = now - t;
        if (dt < FLICK_MIN_S) return 0;
        const Vec3 d = p - from;
        const float all = length(d), level = std::sqrt(d.x * d.x + d.z * d.z);
        if (all < 1e-6f) return 0;
        const bool right = d.x >= FLICK_RIGHT_M && d.x / dt >= FLICK_RIGHT_MS && d.x >= 0.75f * level && d.x >= std::fabs(d.y) && std::fabs(d.y) <= 0.6f * all;
        const bool up = d.y >= FLICK_UP_M && d.y / dt >= FLICK_UP_MS && d.y >= 0.75f * all && d.y >= level;
        if (!right && !up) return 0;
        cool = now + FLICK_COOL_S;
        t = -10.0f;
        return right ? 1 : 2;
    }
};

// ---- the Handcannon's drum --------------------------------------------------------------------------------------
constexpr float DRUM_DRAG_M = 0.05f;
struct DrumIn {
    bool docked = false;     // the left hand holds the drum (LG)
    bool lt = false;
    float left_m = 0.0f;     // how far the left hand is out to the gun's left
    int in_hand = 0;         // rounds in the left hand
    int free = 0;            // chambers with nothing in them
};
enum class DrumSays { NOTHING, TAKEN, SLIPPED, OPENED, LOAD, SHUT };
struct Drum {
    bool open = false, dragging = false;
    bool lt_was = false, wait = false;   // wait: LT still down from the last thing it did: it must not do the next one too
    float from = 0.0f, pulled = 0.0f;    // pulled: how far the drag has come, 0..1 (for the drawing)
    DrumSays step(const DrumIn& in) {
        const bool press = in.lt && !lt_was;
        lt_was = in.lt;
        if (!in.lt) wait = false;
        if (!in.docked) { dragging = false; pulled = 0.0f; return DrumSays::NOTHING; }
        if (dragging) {
            pulled = std::clamp((in.left_m - from) / DRUM_DRAG_M, 0.0f, 1.0f);
            if (pulled >= 1.0f) { dragging = false; pulled = 0.0f; open = true; wait = true; return DrumSays::OPENED; }
            if (!in.lt) { dragging = false; pulled = 0.0f; return DrumSays::SLIPPED; }
            return DrumSays::NOTHING;
        }
        if (!open) {
            if (!in.lt || wait) return DrumSays::NOTHING;
            dragging = true;
            from = in.left_m;
            return DrumSays::TAKEN;
        }
        if (!press) return DrumSays::NOTHING;
        if (in.in_hand > 0 && in.free > 0) return DrumSays::LOAD;
        open = false;
        wait = true;
        return DrumSays::SHUT;
    }
    void shut() { open = dragging = false; pulled = 0.0f; wait = lt_was; }
};

// ---- the GM 79's latch and barrel -------------------------------------------------------------------------------
constexpr float LATCH_S = 0.10f;                               // the thumb's way onto the latch before it turns
constexpr float BARREL_WAY_M = 0.18f * 40.0f * 3.14159265f / 180.0f;   // the hand's way down for the whole swing (18 cm lever, 40 degrees)
constexpr float BARREL_CLICKS = 0.06f;                         // taken this near shut and let go before the nudge: it stays shut
constexpr float BARREL_WAS_OPEN = 0.25f;                       // it must have been this far open before its shutting shuts the latch
constexpr float BARREL_FALL0 = 2.0f, BARREL_FALL = 14.0f;      // falling open: whole swings a second, and per second squared
constexpr float BARREL_SWING_S = 0.15f;                        // swung shut
constexpr float BARREL_FLICK_DEG_S = 420.0f, BARREL_COOL_S = 0.35f;
struct BarrelIn {
    bool tap = false;          // right B
    bool both = false;         // LG + LT with the left hand on the barrel or its front grip
    float down_m = 0.0f;       // how far the left hand is under the gun hand
    float nudge_m = 0.02f;     // this much of the hand's way down or up is enough: the barrel goes the rest by itself
    float pitch_rate = 0.0f;   // the gun's turn, degrees a second, + = the muzzle comes up
};
enum BarrelSays : unsigned { LATCH_OPEN = 1, LATCH_SHUT = 2, LATCHED = 4, GRABBED = 8, FELL = 16, SWUNG = 32, OPENED = 64, SHUT = 128, LET_GO = 256, HANGS = 512, NUDGED = 1024 };
struct Barrel {
    enum class Move { NONE, HAND, FALLING, SHUTTING };
    bool latch = false;        // the latch is open
    bool open = false;         // hanging fully open: a case comes out, a round goes in
    float ang = 0.0f;          // 0 shut .. 1 hanging open
    Move move = Move::NONE;
    float vel = 0.0f, latch_t = -1.0f, ref = 0.0f, ang0 = 0.0f, last_flick = -10.0f;
    bool latch_to = false, both_was = false, part_open = false;
    bool used = false;         // this LG + LT has done its move: the next one needs a fresh press
    unsigned step(const BarrelIn& in, float now, float dt) {
        unsigned says = 0;
        const bool press = in.both && !both_was;
        both_was = in.both;
        if (!in.both) used = false;
        const bool shut = ang <= 0.001f;
        if (in.tap) {
            if (!shut) says |= HANGS;
            else if (latch_t < 0.0f) { latch_t = now; latch_to = !latch; }
        }
        if (latch_t >= 0.0f && now - latch_t >= LATCH_S) {
            latch_t = -1.0f;
            if (shut && latch != latch_to) { latch = latch_to; says |= latch ? LATCH_OPEN : LATCH_SHUT; }
        }
        if (move != Move::HAND && in.both && !used) {   // also when the latch opens under a hand that already holds on
            if (!latch) { if (press) says |= LATCHED; }
            else { move = Move::HAND; ref = in.down_m; ang0 = ang; vel = 0.0f; says |= GRABBED; }
        }
        if (move == Move::HAND) {
            if (in.both) {
                // the nudge counts from the furthest the hand has been the other way
                if (ang0 <= 0.001f) ref = std::min(ref, in.down_m);
                else if (ang0 >= 0.999f) ref = std::max(ref, in.down_m);
                const float d = in.down_m - ref;
                ang = std::clamp(ang0 + d / BARREL_WAY_M, 0.0f, 1.0f);
                if (d >= in.nudge_m) { move = Move::FALLING; vel = BARREL_FALL0; used = true; says |= NUDGED; }
                else if (d <= -in.nudge_m) { move = Move::SHUTTING; used = true; says |= NUDGED; }
            } else if (ang0 <= BARREL_CLICKS) move = Move::SHUTTING;
            else { move = Move::FALLING; vel = 0.0f; if (ang < 0.999f) says |= LET_GO; }
        }
        if (now - last_flick >= BARREL_COOL_S && move != Move::HAND) {
            if (latch && shut && in.pitch_rate <= -BARREL_FLICK_DEG_S) { move = Move::FALLING; vel = BARREL_FALL0; last_flick = now; says |= FELL; }
            else if (ang > 0.5f && in.pitch_rate >= BARREL_FLICK_DEG_S) { move = Move::SHUTTING; last_flick = now; says |= SWUNG; }
        }
        if (move == Move::FALLING) {
            vel += BARREL_FALL * dt;
            ang = std::min(1.0f, ang + vel * dt);
            if (ang >= 1.0f) { move = Move::NONE; vel = 0.0f; }
        } else if (move == Move::SHUTTING) {
            ang = std::max(0.0f, ang - dt / BARREL_SWING_S);
            if (ang <= 0.0f) move = Move::NONE;
        }
        if (!open && ang >= 0.999f) { open = true; says |= OPENED; }
        else if (open && ang < 0.9f) open = false;
        if (ang > BARREL_WAS_OPEN) part_open = true;
        else if (ang <= 0.001f && part_open && move != Move::HAND) {
            part_open = false;
            open = false;
            says |= SHUT;
            if (latch) { latch_t = now; latch_to = false; }   // the thumb shuts the latch by itself (Tefa 2026-11-25)
        }
        return says;
    }
    bool blocks_fire() const { return latch || ang > 0.02f; }
};

// ---- the GM 79's one round: the left hand, the pouch, the chamber ------------------------------------------------
constexpr float CASE_OUT_S = 0.25f;                            // the case's way out of the chamber's back
constexpr float ROUND_GOES_IN_S = 0.35f, ROUND_ON_LINE = 0.6f; // a grenade's way in; the first part of it onto the chamber's line
struct LoadMoves { float case_out = 1.0f, on_line = 0.0f, in = 0.0f; bool done = false; };   // each 0..1
inline LoadMoves load_moves(float t, bool swap) {              // t: seconds since the grenade came to the chamber
    LoadMoves m;
    if (swap) { m.case_out = posemath::smooth(t / CASE_OUT_S); t -= CASE_OUT_S; }
    const float line = ROUND_GOES_IN_S * ROUND_ON_LINE;
    m.on_line = posemath::smooth(t / line);
    m.in = posemath::smooth((t - line) / (ROUND_GOES_IN_S - line));
    m.done = t >= ROUND_GOES_IN_S;
    return m;
}
struct ChamberIn {
    bool lg = false, lt = false;
    bool at_pouch = false, at_well = false, away = true;       // away: well clear of the chamber end
    bool free = true;                                          // the left hand has hold of no part
    bool nearest = true;                                       // ... and none is nearer to it than the chamber end
    bool open = false, spent = false, live = false;            // the barrel hangs open; what is in it
    int carried = 0;
    bool busy = false;                                         // the game's count is being changed: nothing new is begun
};
enum ChamberSays : unsigned { TOOK_ONE = 1, NONE_THERE = 2, TO_POUCH = 4, GOES_IN = 8, SWAPS = 16, SEATED = 32, CASE_OUT = 64, LIVE_OUT = 128, THROWN = 256 };
enum class Held { EMPTY, LIVE, CASE, IN, OUT };                // IN, OUT: the animation has it; it runs to its end, LG or not
struct Chamber {
    Held held = Held::EMPTY;
    bool swap = false, live_out = false;
    bool must_leave = false;                                   // a grenade just taken out goes in again only after the hand was away
    bool let_go = false;                                       // LG was let go while the animation ran
    float t0 = 0.0f;
    bool lg_was = false, lt_was = false, pouch_was = false;
    unsigned step(const ChamberIn& in, float now) {
        if (in.busy) { if (!in.lg) let_go = true; return 0; }  // (a press now is seen on the next frame)
        const bool press = in.lg && !lg_was, lt_press = in.lt && !lt_was;
        const bool into_pouch = in.lg && in.at_pouch && (press || !pouch_was);
        lg_was = in.lg; lt_was = in.lt; pouch_was = in.at_pouch;
        if (in.away) must_leave = false;
        unsigned says = 0;
        if (held == Held::IN || held == Held::OUT) {
            if (!in.lg) let_go = true;
            if (held == Held::IN) {
                if (!load_moves(now - t0, swap).done) return 0;
                says |= SEATED;
                held = swap ? Held::CASE : Held::EMPTY;
            } else {
                if (now - t0 < CASE_OUT_S) return 0;
                held = live_out ? Held::LIVE : Held::CASE;
                must_leave = live_out;
            }
            return let_go ? says | drop() : says;
        }
        if (!in.lg) return drop();
        if (into_pouch && in.free && (held == Held::EMPTY || held == Held::CASE)) {
            if (!in.live && in.carried > 0) {
                says |= drop() | TOOK_ONE;                     // a case still in the hand is thrown away for it
                held = Held::LIVE;
                must_leave = false;
            } else if (held == Held::EMPTY) says |= NONE_THERE;
        }
        if (!in.open || !in.at_well) return says;
        if (held == Held::LIVE && !in.live && !must_leave) {
            begin(Held::IN, now);
            swap = in.spent;
            says |= swap ? GOES_IN | SWAPS : GOES_IN;
        } else if (held == Held::EMPTY && in.free && in.nearest && in.spent && press) {
            begin(Held::OUT, now);
            live_out = false;
            says |= CASE_OUT;
        } else if (held == Held::EMPTY && in.free && in.nearest && in.live && lt_press) {   // a live one only with LT as well: the hand is here after every load
            begin(Held::OUT, now);
            live_out = true;
            says |= LIVE_OUT;
        }
        return says;
    }
private:
    void begin(Held h, float now) { held = h; t0 = now; let_go = false; }
    unsigned drop() {
        const Held was = held;
        held = Held::EMPTY;
        return was == Held::CASE ? THROWN : was == Held::LIVE ? TO_POUCH : 0u;
    }
};

// ---- the Wolfsbane's loading: the right hand's jobs while the left hand has the gun ------------------------------
constexpr float GATE_IN_S = 0.22f;                             // a round's way into its chamber; then the drum turns
struct GateIn {
    bool rg = false, rt = false;
    float turn_s = 0.15f;                                      // the drum's turn: no round goes in before it is over
    bool at_pouch = false, at_cover = false;   // the right hand in the ammo pouch / at the loading cover
    int free = 0, carried = 0;
};
enum GateSays : unsigned { TOOK = 1, NONE_TO_TAKE = 2, PUT_BACK = 4, DOCKED = 8, UNDOCKED = 16, ROUND_IN = 32, TURNED = 128, DONE = 512 };
struct Gate {
    int rounds = 0;            // in the right hand
    bool docked = false, need_turn = false;
    bool asked = false;        // RT came while the last one was still going in or the drum turning: it goes in right after
    float in_t = -10.0f;       // the last one went in then
    bool rg_was = false, rt_was = false, pouch_was = false;
    void start(bool rg, bool rt) { *this = Gate{}; rg_was = rg; rt_was = rt; }
    unsigned step(const GateIn& in, float now) {
        unsigned says = 0;
        // RG pressed in the pouch, or already held when the hand comes in (the left hand's rule, RE8-144)
        const bool take = in.at_pouch && in.rg && (!rg_was || !pouch_was);
        const bool rt = in.rt && !rt_was;
        rg_was = in.rg; rt_was = in.rt; pouch_was = in.at_pouch;
        if (need_turn && now - in_t >= GATE_IN_S) { need_turn = false; says |= TURNED; }   // the left hand turns it, whatever the right one does
        if (!in.rg) {
            asked = false;
            if (rounds > 0) { rounds = 0; says |= PUT_BACK; }
            if (docked) { docked = false; says |= UNDOCKED; }
            return says;
        }
        if (take && rounds == 0 && !docked) {
            rounds = std::max(0, std::min(in.free, in.carried));
            says |= rounds > 0 ? TOOK : NONE_TO_TAKE;
        }
        if (!docked && rounds > 0 && in.at_cover) { docked = true; return says | DOCKED; }
        if (docked && rt) asked = true;
        if (docked && asked && rounds > 0 && !need_turn && now - in_t >= GATE_IN_S + in.turn_s) {
            asked = false;
            in_t = now;
            --rounds;
            says |= ROUND_IN;
            if (rounds == 0) says |= DONE;   // it held no more than the drum had room for: full, or the ammo is out
            else need_turn = true;
        }
        return says;
    }
};

// ---- the revolvers' rounds in the hand: one at the fingertips, the rest in a row in the palm ----------------------------
// (Tefa 2026-11-11 "as many ammo in the palm of hand, as is either needed to fill the drum or amount in the pouch"; 2026-12-25:
// still so, one trigger press for each). They are drawn with the round joints of chambers that have no live round.
enum class Free { NO, EMPTY, SPENT };   // NO: a live round, one on its way in, a case waiting at the hole or falling
constexpr int HAND_MAX = 7;
// free[k] = the k-th chamber from the hole on. out[0] = the fingertips' one, then the palm's: the empty ones first, then the
// spent ones from the far side (their cases are the last to be seen). Returns how many of the `rounds` can be drawn.
inline int hand_rounds(const Free* free, int n, int rounds, int* out) {
    int m = 0;
    rounds = std::min(rounds, HAND_MAX);
    for (int k = 0; k < n && m < rounds; ++k) if (free[k] == Free::EMPTY) out[m++] = k;
    for (int k = n - 1; k >= 0 && m < rounds; --k) if (free[k] == Free::SPENT) out[m++] = k;
    return m;
}
constexpr float PALM_ALONG = 0.60f;      // the row's middle, from the wrist (0) to the knuckles (1)
// metres: the row moved along the fingers, toward the little finger, out of the palm; one to the next. mess: 0 = a neat row, 1 = MESS
struct PalmSet { float along, across, out, step, mess = 0.0f; };
// 2026-12-25 (Tefa: "the bullets must sit somewhat messily inside the palm, not in a perfect parallel placement"): each round its own
// small turn and slide, the same every time (nothing flickers), counted from the little finger's end: the next one is taken from the
// other end, so the ones that stay keep theirs. Neighbours in the row cross by 15 degrees at most (more would push them through each
// other); the third and the sixth lie ON the others.
struct Mess { float twist, tilt, along, across, out; };   // degrees on the palm, degrees of the nose out of it; metres
constexpr Mess MESS[] = {{-8, 3, -0.003f, 0, 0}, {6, -2, 0.004f, 0, 0.001f}, {24, 5, 0.002f, -0.002f, 0.008f},
                         {-6, 4, -0.005f, 0, 0}, {9, -3, 0.003f, 0, 0.001f}, {-22, 6, 0, 0.002f, 0.009f}};
// the a-th of m rounds lying in the palm, nose toward the fingers; from the wrist and the index and little fingers' knuckles, so
// that no axis of the hand's joint is assumed
inline bool palm_row(bool left, const Vec3& wrist, const Vec3& index, const Vec3& little, const PalmSet& s, int a, int m, Pose& out) {
    const auto scaled = [](const Vec3& u, float k) { return Vec3{u.x * k, u.y * k, u.z * k}; };
    const auto cross = [](const Vec3& u, const Vec3& w) { return Vec3{u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x}; };
    const auto dot = [](const Vec3& u, const Vec3& w) { return u.x * w.x + u.y * w.y + u.z * w.z; };
    const auto unit = [&](Vec3& u) { const float l = length(u); if (!(l > 1e-4f)) return false; u = scaled(u, 1.0f / l); return true; };
    Vec3 along = scaled(index + little, 0.5f) - wrist;
    const Vec3 base = wrist + scaled(along, PALM_ALONG);
    if (!unit(along)) return false;
    Vec3 side = little - index;
    side = side - scaled(along, dot(side, along));
    Vec3 up = left ? cross(little - wrist, index - wrist) : cross(index - wrist, little - wrist);   // out of the palm: the hands mirror each other
    if (!unit(side) || !unit(up)) return false;
    const Mess& own = MESS[(m - 1 - a >= 0 ? m - 1 - a : 0) % (int)(sizeof MESS / sizeof *MESS)];
    const float across = ((float)a - (float)(m - 1) * 0.5f) * s.step + s.across + own.across * s.mess;
    out.p = base + scaled(along, s.along + own.along * s.mess) + scaled(side, across) + scaled(up, s.out + own.out * s.mess);
    out.q = 1.0f + along.z < 1e-5f ? Quat{1, 0, 0, 0} : posemath::qnorm({-along.y, along.x, 0.0f, 1.0f + along.z});   // +z (the nose) onto the fingers' line
    if (s.mess != 0.0f) {   // the nose out of the palm first, then the turn on it
        const Vec3 lift = cross(along, up);   // turning about it takes the nose toward `up`
        out.q = posemath::qnorm(posemath::qmul(posemath::axis_turn(up, own.twist * s.mess), posemath::qmul(posemath::axis_turn(lift, own.tilt * s.mess), out.q)));
    }
    return posemath::finite(out);
}

// ---- where the opened parts go, in the gun's own axes (+x its left, +y up, +z the muzzle's way) -------------------
// the drum swung out to the left about a line along the barrel, `down_m` under the drum's middle
inline Pose crane(const Vec3& drum, float down_m, float deg) { return posemath::about({drum.x, drum.y - down_m, drum.z}, posemath::axis_turn({0, 0, 1}, -deg)); }
// a part turned about its own axis where it sits: the move that takes it (and all that rides on it) there
inline Pose hinged(const Pose& part, Vec3 own_axis, float deg) { return posemath::about(part.p, posemath::axis_turn(rotate(part.q, own_axis), deg)); }

} // namespace vr8::breechmath
