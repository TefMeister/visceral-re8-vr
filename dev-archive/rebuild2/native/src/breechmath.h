// breechmath.h -- rebuild 2 (2026-12-25, RE8-224): THE RULES of the guns that open to load, with no game in them, so
// native/tests/breechtest.cpp runs the shipped rules. breech.cpp and gateload.cpp feed them the hands and draw what they say.
//
// The rules and the numbers are the old build's (breech.cpp, gate.cpp; engine-research/inbox/2026-12-22-reader-guns-that-open-
// to-load.md), each with Tefa's word where there is one:
//   Drum    the Handcannon PZ: LG on the drum, LT held and the hand dragged out to the left opens it; one round per LT; LT with
//           no round in the hand shuts it, or a flick of the gun hand right or up (2026-10-27, 11-01).
//   Barrel  the GM 79: right B flicks the latch; then a flick muzzle-down, or LG + LT on the barrel pulled down, opens it; let
//           go part way it falls open; the hand or a flick up shuts it and the latch shuts itself (2026-11-23, 11-25).
//   Gate    the Wolfsbane, once its cover is open and the left hand has the gun: RG at the pouch takes the rounds, RG held to
//           the cover docks the right hand, RT puts one in, LT turns the drum before the next (2026-11-01, 11-06).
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
constexpr float BARREL_CLICKS = 0.06f;                         // let go this near shut: it clicks shut
constexpr float BARREL_FALL0 = 2.0f, BARREL_FALL = 14.0f;      // falling open: whole swings a second, and per second squared
constexpr float BARREL_SWING_S = 0.15f;                        // swung shut
constexpr float BARREL_FLICK_DEG_S = 420.0f, BARREL_COOL_S = 0.35f;
struct BarrelIn {
    bool tap = false;          // right B
    bool both = false;         // LG + LT with the left hand on the barrel or its front grip
    float down_m = 0.0f;       // how far the left hand is under the gun hand
    float pitch_rate = 0.0f;   // the gun's turn, degrees a second, + = the muzzle comes up
};
enum BarrelSays : unsigned { LATCH_OPEN = 1, LATCH_SHUT = 2, LATCHED = 4, GRABBED = 8, FELL = 16, SWUNG = 32, OPENED = 64, SHUT = 128, LET_GO = 256, HANGS = 512 };
struct Barrel {
    enum class Move { NONE, HAND, FALLING, SHUTTING };
    bool latch = false;        // the latch is open
    bool open = false;         // hanging fully open: a case comes out, a round goes in
    float ang = 0.0f;          // 0 shut .. 1 hanging open
    Move move = Move::NONE;
    float vel = 0.0f, latch_t = -1.0f, ref = 0.0f, ang0 = 0.0f, last_flick = -10.0f;
    bool latch_to = false, both_was = false, part_open = false;
    unsigned step(const BarrelIn& in, float now, float dt) {
        unsigned says = 0;
        const bool grab = in.both && !both_was;
        both_was = in.both;
        const bool shut = ang <= 0.001f;
        if (in.tap) {
            if (!shut) says |= HANGS;
            else if (latch_t < 0.0f) { latch_t = now; latch_to = !latch; }
        }
        if (latch_t >= 0.0f && now - latch_t >= LATCH_S) {
            latch_t = -1.0f;
            if (shut && latch != latch_to) { latch = latch_to; says |= latch ? LATCH_OPEN : LATCH_SHUT; }
        }
        if (move != Move::HAND && grab) {
            if (!latch) says |= LATCHED;
            else { move = Move::HAND; ref = in.down_m; ang0 = ang; vel = 0.0f; says |= GRABBED; }
        }
        if (move == Move::HAND) {
            if (in.both) {
                ang = std::clamp(ang0 + (in.down_m - ref) / BARREL_WAY_M, 0.0f, 1.0f);
                if (ang <= 0.0f && part_open) move = Move::NONE;   // brought shut: the hand's part ends, though it still holds on
            } else if (ang <= BARREL_CLICKS) move = Move::SHUTTING;
            else if (ang >= 0.999f) move = Move::NONE;
            else { move = Move::FALLING; vel = 0.0f; says |= LET_GO; }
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
        if (ang > 0.001f) part_open = true;
        else if (part_open && move != Move::HAND) {
            part_open = false;
            open = false;
            says |= SHUT;
            if (latch) { latch_t = now; latch_to = false; }   // the thumb shuts the latch by itself (Tefa 2026-11-25)
        }
        return says;
    }
    bool blocks_fire() const { return latch || ang > 0.02f; }
};

// ---- the Wolfsbane's loading: the right hand's jobs while the left hand has the gun ------------------------------
struct GateIn {
    bool rg = false, rt = false, lt = false;
    bool at_pouch = false, at_cover = false;   // the right hand in the ammo pouch / at the loading cover
    int free = 0, carried = 0;
};
enum GateSays : unsigned { TOOK = 1, NONE_TO_TAKE = 2, PUT_BACK = 4, DOCKED = 8, UNDOCKED = 16, ROUND_IN = 32, TURN_FIRST = 64, TURNED = 128, NO_TURN = 256, DONE = 512 };
struct Gate {
    int rounds = 0;            // in the right hand
    bool docked = false, need_turn = false;
    bool rg_was = false, rt_was = false, lt_was = false, pouch_was = false;
    void start(bool rg, bool rt, bool lt) { *this = Gate{}; rg_was = rg; rt_was = rt; lt_was = lt; }
    unsigned step(const GateIn& in) {
        unsigned says = 0;
        // RG pressed in the pouch, or already held when the hand comes in (the left hand's rule, RE8-144)
        const bool take = in.at_pouch && in.rg && (!rg_was || !pouch_was);
        const bool rt = in.rt && !rt_was, lt = in.lt && !lt_was;
        rg_was = in.rg; rt_was = in.rt; lt_was = in.lt; pouch_was = in.at_pouch;
        if (lt) {
            if (need_turn) { need_turn = false; says |= TURNED; }
            else says |= NO_TURN;
        }
        if (!in.rg) {
            if (rounds > 0) { rounds = 0; says |= PUT_BACK; }
            if (docked) { docked = false; says |= UNDOCKED; }
            return says;
        }
        if (take && rounds == 0 && !docked) {
            rounds = std::max(0, std::min(in.free, in.carried));
            says |= rounds > 0 ? TOOK : NONE_TO_TAKE;
        }
        if (!docked && rounds > 0 && in.at_cover) { docked = true; return says | DOCKED; }
        if (docked && rt) {
            if (need_turn) return says | TURN_FIRST;
            --rounds;
            need_turn = true;
            says |= ROUND_IN;
            if (rounds == 0) says |= DONE;   // it held no more than the drum had room for: full, or the ammo is out
        }
        return says;
    }
};

// ---- where the opened parts go, in the gun's own axes (+x its left, +y up, +z the muzzle's way) -------------------
// the drum swung out to the left about a line along the barrel, `down_m` under the drum's middle
inline Pose crane(const Vec3& drum, float down_m, float deg) { return posemath::about({drum.x, drum.y - down_m, drum.z}, posemath::axis_turn({0, 0, 1}, -deg)); }
// a part turned about its own axis where it sits: the move that takes it (and all that rides on it) there
inline Pose hinged(const Pose& part, Vec3 own_axis, float deg) { return posemath::about(part.p, posemath::axis_turn(rotate(part.q, own_axis), deg)); }

} // namespace vr8::breechmath
