// gateload.cpp -- see gateload.h
#include "gateload.h"

#include "ammo.h"
#include "bbutton.h"
#include "breech.h"
#include "breechmath.h"
#include "breechset.h"
#include "bridge.h"
#include "gate.h"
#include "gun.h"
#include "gunrounds.h"
#include "gunsounds.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "pool.h"
#include "puppet.h"
#include "spare.h"
#include "ready.h"
#include "reload.h"

#include <algorithm>
#include <cstdio>

namespace vr8::gateload {

using namespace posemath;
using namespace breechmath;
using breechset::v;
using leftgrip::Part;

namespace {
constexpr const char* GUN = "ri3008_Inventory";
// ---- the named numbers (the old build's settings.h, Tefa's passes of 2026-11-01 to 11-06) --------------------------
constexpr float FOLLOW_S = 0.03f;            // the gun follows the left hand with this light smoothing ("must not be frozen but move normally")
constexpr float GLIDE_S = 0.15f;             // the right hand onto the cover, and off it
constexpr float RETURN_S = 0.25f;            // ... back onto the grip before the thumb shuts the cover
constexpr float HANDOVER_S = 0.30f, DROP_S = 0.12f;   // the gun back onto the right controller; ... when LG was let go
constexpr float COVER_R_M = 0.10f;           // the cover's zone when zones.json names none
constexpr float CASE_AT_OPEN_S = 0.15f, CASE_AFTER_TURN_S = 0.05f, CASE_PUSH_MS = 0.4f;
constexpr float REACH_S = 0.10f, PUSH_S = 0.12f, ENTRY_M = 0.03f;   // a round's way in: to behind the hole, then in
static_assert(REACH_S + PUSH_S <= GATE_IN_S + 1e-6f, "the drum would turn with the round half way in");
constexpr float HAND_BACK_S = 0.20f;         // the left hand eases back after it turned the drum
constexpr float SAME_M = 1e-6f;
constexpr int MAX_LINES = 300, ROUNDS_MAX = gunrounds::MAX;

enum class Phase { OFF, HELD, RETURN, HANDOVER };
const char* const PHASE_NAME[] = {"off", "held", "return", "handover"};
enum class Ch : unsigned char { LIVE, SPENT, EMPTY };

// ---- the gun ----------------------------------------------------------------------------------------------------
unsigned g_gen = ~0u;
MO *g_tf = nullptr, *g_cyl = nullptr, *g_lid = nullptr, *g_cyl_on = nullptr, *g_lid_on = nullptr;   // _on: the joint it hangs on
Pose g_cyl_rest{}, g_lid_rest{};             // on that joint
Pose g_cyl_base{}, g_lid_base{};             // that joint in the gun's own frame, read while the right hand has the gun
bool g_base_ok = false;
bool g_ok = false, g_cyl_wrote = false, g_lid_wrote = false, g_place_ok = false;
Pose g_gun_w{}, g_cyl_w{}, g_lid_w{};        // as drawn this frame
bool g_open = false;
float g_lid_k = 0.0f, g_turn = 0.0f;         // drawn: the cover's swing 0..1, the drum's turn in chambers
float g_hand_k = 0.0f;                       // ... how far the left hand has gone round with it, 0..1
int g_turns = 0;
Ch g_ch[ROUNDS_MAX]{};
int g_n = 0, g_palm = 0;                     // chambers; rounds drawn in the right palm
Vec3 g_hole{};                               // the hole behind the drum, in the drum's own frame at the opening
float g_case_t = -1.0f;                      // a case leaves the hole then; < 0 = none waiting
int g_in_i = -1;                             // the round on its way in, since g_in_t0, from g_in_from
float g_in_t0 = 0.0f;
Pose g_in_from{};

// ---- the hands --------------------------------------------------------------------------------------------------
Phase g_phase = Phase::OFF;
Gate g_gate;
float g_phase_t0 = 0.0f, g_ho_len = HANDOVER_S, g_last = -1.0f, g_last_carry = -1.0f;
bool g_keep_left = false, g_lg_was = false, g_b_was = false;
Pose g_room{}, g_gun_room{}, g_gun_in_left{}, g_right_in_gun{}, g_gun_in_right{}, g_ho_from{}, g_local{};
bool g_parented = false, g_take = false;     // g_take: LG asked for the gun: it is taken at the next carry()
MO* g_hung_on = nullptr;                     // what the gun hung on when it was taken
float g_ru = 0.0f;                           // the right hand: 0 the controller's, 1 on the cover
Pose g_vr_right{}, g_asked{}, g_right_last{}, g_fingers{}, g_reach{};   // g_reach: the round in the fingers, in the hand target's frame
bool g_asked_ok = false, g_fingers_ok = false;
float g_cover_d = -1.0f, g_cover_r = COVER_R_M;
Vec3 g_cover_c{};
int g_lines = 0;

template <class... A> void say(const char* fmt, A... a) {
    if (g_lines++ >= MAX_LINES) return;
    char t[300];
    std::snprintf(t, sizeof t, fmt, a...);
    LOGI("%s gateload: %s", TAG, t);
}

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& tf_local_position() { static Call c("via.Transform", "get_LocalPosition", 0); return c; }
Call& tf_local_rotation() { static Call c("via.Transform", "get_LocalRotation", 0); return c; }
Call& tf_parent() { static Call c("via.Transform", "get_Parent", 0); return c; }
Call& j_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& j_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }
Call& j_parent() { static Call c("via.Joint", "get_Parent", 0); return c; }
Call& j_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
bool tf_pose(MO* tf, Pose& out) {
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool world_of(MO* j, Pose& out) {
    if (j == nullptr || !j_position().value(j, &out.p, sizeof out.p) || !j_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool local_of(MO* j, Pose& out) {
    if (j == nullptr || !j_local_position().value(j, &out.p, sizeof out.p) || !jointwriter::read_local_rotation(j, out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}

int free_now() { const int cap = ammo::capacity(), in = ammo::loaded(); return cap > 0 && in >= 0 ? std::max(0, cap - in) : 0; }
float step_deg() { return g_n > 0 ? 360.0f / (float)g_n : 0.0f; }
// the chamber at the hole once the drum has turned this many chambers
int at_hole(int turns) {
    int best = 0;
    float d = 1e9f;
    const Quat t = axis_turn({0, 0, 1}, step_deg() * (float)turns);
    for (int i = 0; i < g_n; ++i) {
        Pose s{};
        if (!gunrounds::seat(i, s)) continue;
        if (const float e = length(rotate(t, s.p) - g_hole); e < d) { d = e; best = i; }
    }
    return best;
}

void case_out(float delay) {   // the chamber at the hole gives up its case, if it has one
    if (g_n == 0 || g_ch[at_hole(g_turns)] != Ch::SPENT) return;
    g_ch[at_hole(g_turns)] = Ch::EMPTY;
    breech::set_emptied(breech::emptied() + 1);
    g_case_t = now_s() + delay;
}

void turn_drum() {   // one chamber on; what is there gives up its case
    ++g_turns;
    gunsounds::say(gunsounds::Moment::DRUM_TURN);   // RE8-226
    bridge::pulse(0, 0.4f);
    case_out(v(breechset::TURN_S) + CASE_AFTER_TURN_S);
}

void open_cover() {
    g_open = true;
    g_turns = 0;
    g_turn = 0.0f;
    g_n = gunrounds::count();
    g_in_i = -1;
    // the hole: the chamber nearest the cover's joint, HOLE_STEP on (Tefa 2026-11-07: "has to be the previous one")
    if (g_n > 0 && g_place_ok) {
        const Vec3 lid = rotate(conjugate(g_cyl_w.q), g_lid_w.p - g_cyl_w.p);
        int near_i = 0;
        float d = 1e9f;
        Pose s{};
        for (int i = 0; i < g_n; ++i) if (gunrounds::seat(i, s) && length(s.p - lid) < d) { d = length(s.p - lid); near_i = i; }
        gunrounds::seat(((near_i + (int)v(breechset::HOLE_STEP)) % g_n + g_n) % g_n, s);
        g_hole = s.p;
    }
    // what is in the drum, in the order the chambers come to the hole: the cases first, then the empty ones, then the live ones
    const int empty = breech::emptied(), cases = std::max(0, free_now() - empty);
    for (int k = 0; k < g_n; ++k) g_ch[at_hole(k)] = k < cases ? Ch::SPENT : k < cases + empty ? Ch::EMPTY : Ch::LIVE;
    bbutton::flick();
    bridge::pulse(1, 0.5f);
    gunsounds::say(gunsounds::Moment::OPENS);
    say("right B: the cover is OPEN (loaded %d of %d, %d spent case(s)): LG anywhere takes the gun in the left hand", ammo::loaded(), ammo::capacity(), cases);
    case_out(CASE_AT_OPEN_S);
}
void shut_cover(const char* why) {
    g_open = false;
    g_case_t = -1.0f;
    g_in_i = -1;
    bbutton::flick();
    bridge::pulse(1, 0.5f);
    gunsounds::say(gunsounds::Moment::SHUTS);
    say("%s: the cover is SHUT (loaded %d)", why, ammo::loaded());
}

// the room in the world now, and the left controller in the room (boltright.cpp: both from the left controller's two readings)
bool room_now(Pose& left_room) {
    Pose w{};
    if (!leftgrip::controller_world(false, w.p, w.q) || !leftgrip::controller_room(false, left_room.p, left_room.q)) return false;
    g_room = mul(w, inverse(left_room));
    return true;
}
bool right_target(Pose& out) {
    MO* ik = leftgrip::ik_right();
    return ik != nullptr && is_managed(ik) && tf_pose(field_obj(ik, "Target"), out);
}

void to(Phase p, const char* why) {
    say("%s -> %s (%s)", PHASE_NAME[(int)g_phase], PHASE_NAME[(int)p], why);
    g_phase = p;
    g_phase_t0 = now_s();
}
void handover(float seconds, bool keep_left, const char* why) {
    g_ho_len = seconds;
    g_keep_left = keep_left;
    g_ho_from = g_gun_room;
    g_gate.rounds = 0;
    g_gate.docked = false;
    to(Phase::HANDOVER, why);
}
void finish(const char* why) {   // the gun is the right hand's again, NOW: its own place on what it hangs on is put back,
    g_take = false;               // also when it was put away in the middle of this (or it would come out again beside the hand)
    if (g_phase == Phase::OFF) return;
    if (g_parented && is_managed(g_tf) && tf_parent().ptr(g_tf) == g_hung_on) jointwriter::put_gun_back_now(g_tf, g_local.p, g_local.q);
    to(Phase::OFF, why);
    g_gate = Gate{};
    g_ru = 0.0f;
    g_asked_ok = false;
}

bool take() {
    Pose left_w{}, left_room{}, right{}, gun{};
    if (!right_target(right) || !tf_pose(g_tf, gun) || !leftgrip::controller_world(false, left_w.p, left_w.q) || !room_now(left_room)) {
        say("LG with the cover open, but the left controller, the gun or the right hand could not be read: not taken");
        return false;
    }
    g_gun_in_left = mul(inverse(left_w), gun);
    g_right_in_gun = mul(inverse(gun), right);
    g_gun_in_right = inverse(g_right_in_gun);
    g_gun_room = mul(inverse(g_room), gun);
    g_hung_on = tf_parent().ptr(g_tf);
    g_parented = g_hung_on != nullptr && tf_local_position().value(g_tf, &g_local.p, sizeof g_local.p) && tf_local_rotation().value(g_tf, &g_local.q, sizeof g_local.q) && finite(g_local);
    g_gate.start(bridge::flag(bridge::S_R_GRIP), bridge::flag(bridge::S_R_TRIGGER));
    if (g_n > 0 && free_now() > 0 && g_ch[at_hole(g_turns)] == Ch::LIVE) turn_drum();   // LG was let go before the drum had turned on
    g_vr_right = right;
    g_asked_ok = false;
    g_ru = 0.0f;
    g_last_carry = -1.0f;
    return true;
}

void load_one() {
    const int i = at_hole(g_turns);
    g_in_i = i;
    g_in_t0 = now_s();
    g_in_from = g_fingers;
    if (g_n > 0) g_ch[i] = Ch::LIVE;
    gate::ask(gate::Kind::Reload, []() {
        const int empty = breech::emptied();   // before the round goes in (breech.cpp load_one)
        const int n = ammo::load_from_carried(1);
        ammo::tell_display();
        if (n > 0) breech::set_emptied(empty - 1);
        if (n > 0) gunsounds::say(gunsounds::Moment::ROUND_IN);
        say("RT: %s (loaded %d, carried %d, %d left in the hand)", n > 0 ? "a round is in" : "NO round went in", ammo::loaded(), ammo::carried(), g_gate.rounds);
    });
}

void right_hand() {   // HELD: the right hand's jobs, the drum's turn
    GateIn in;
    in.rg = bridge::flag(bridge::S_R_GRIP);
    in.rt = bridge::flag(bridge::S_R_TRIGGER);
    in.turn_s = v(breechset::TURN_S);
    Vec3 pouch{}, rp{};
    Quat rq{};
    float r = 0.0f;
    in.at_pouch = leftgrip::controller_room(true, rp, rq) && reload::pouch_spot(pouch, r) && length(rp - pouch) < r && !ready::now().screen_open;
    in.at_cover = g_cover_d >= 0.0f && g_cover_d < g_cover_r;
    in.free = free_now();
    in.carried = std::max(0, ammo::carried());
    const unsigned s = g_gate.step(in, now_s());
    if (s & TOOK) { bridge::pulse(1, 0.5f); say("RG at the pouch: %d round(s) in the right hand (room for %d, %d carried)", g_gate.rounds, in.free, in.carried); }
    if (s & NONE_TO_TAKE) { bridge::pulse(1, 0.2f); say("RG at the pouch: nothing to take (room for %d, %d carried)", in.free, in.carried); }
    if (s & PUT_BACK) say("RG let go: the rounds go back in the pouch");
    if (s & DOCKED) { bridge::pulse(1, 0.4f); say("the right hand is at the cover (%.1f cm): RT puts one in", g_cover_d * 100.0f); }
    if (s & TURNED) { turn_drum(); say("the left hand turns the drum one chamber (%d turn(s))", g_turns); }
    if (s & ROUND_IN) { bridge::pulse(1, 0.6f); load_one(); }
    if (s & DONE) { g_gate.docked = false; to(Phase::RETURN, "the right hand is empty"); }
}
} // namespace

bool ours() { return breech::ours() && gun::is(GUN); }
bool works() { return ours() && g_ok; }
bool active() { return g_phase != Phase::OFF; }
bool right_free() { return g_phase == Phase::HELD; }
int rounds() { return active() ? g_gate.rounds : 0; }

bool gun(Vec3& p, Quat& q) {
    if (!active()) return false;
    p = g_gun_w.p;
    q = g_gun_w.q;
    return true;
}
bool gun_hand(Vec3& p, Quat& q) {
    if (!active()) return false;
    const Pose grip = mul(g_gun_w, g_right_in_gun);
    p = grip.p;
    q = grip.q;
    return true;
}

void frame() {
    const auto& g = gun::now();
    const auto& player = ready::now();
    if (g.generation != g_gen || !ours()) {
        finish("the gun changed or went away");
        g_open = g_ok = g_place_ok = g_base_ok = g_cyl_wrote = g_lid_wrote = false;
        g_lid_k = g_hand_k = 0.0f;
        g_case_t = -1.0f;
        g_in_i = -1;
        g_gen = g.generation;
        g_tf = nullptr;
        if (!ours()) return;
    }
    if (g_tf == nullptr) {
        g_tf = g.transform;
        g_cyl = jointwriter::joint_by_name(g_tf, L"Cylinder");
        g_lid = jointwriter::joint_by_name(g_tf, L"Lid");
        g_ok = local_of(g_cyl, g_cyl_rest) && gunrounds::rest_of(g_lid, g_lid_rest);
        g_lid_wrote = g_ok;      // put shut once: it may have been put away open
        g_cyl_on = g_ok ? j_parent().ptr(g_cyl) : nullptr;
        g_lid_on = g_ok ? j_parent().ptr(g_lid) : nullptr;
        LOGI("%s gateload: the %s: its drum and cover %s", TAG, g.kind->name, g_ok ? "found" : "NOT ALL FOUND: it cannot be loaded by hand");
    }
    if (!g_ok) { bridge::write(bridge::S_BLOCK_FIRE, 0.0f); return; }
    const bool here = player.hands_are_players && !puppet::on();
    const bool lg = here && !spare::beside() && bridge::flag(bridge::S_L_GRIP), b = here && bridge::flag(bridge::S_R_B);
    const bool tap = here && (bbutton::managing() ? bbutton::tapped() : b && !g_b_was);
    const bool lg_press = lg && !g_lg_was;
    g_lg_was = lg;
    g_b_was = b;
    if (tap) {
        if (g_phase == Phase::HELD) { g_gate.rounds = 0; g_gate.docked = false; to(Phase::RETURN, "right B"); }
        else if (g_phase == Phase::OFF && !g_open) open_cover();
        else if (g_phase == Phase::OFF) shut_cover("right B");
    }
    switch (g_phase) {
    case Phase::OFF:
        // LG anywhere (Tefa 2026-11-01), or a left hand that already holds the gun when the cover opens
        g_take = g_open && lg && (lg_press || leftgrip::docked() != Part::NONE);   // taken in carry(), where the gun and both hands are read of one frame
        break;
    case Phase::HELD:
        if (!lg) handover(DROP_S, false, "LG let go: the cover stays open");
        else right_hand();
        break;
    case Phase::RETURN:
        if (!lg) handover(DROP_S, false, "LG let go");
        else if (now_s() - g_phase_t0 >= RETURN_S) { shut_cover("the thumb"); handover(HANDOVER_S, true, "the right hand is on the grip"); }
        break;
    case Phase::HANDOVER:
        if (now_s() - g_phase_t0 >= g_ho_len) {
            const bool stay = g_keep_left && lg;
            finish("handed over");
            if (stay && leftgrip::has_hold("grip")) leftgrip::dock_on(Part::GRIP, nullptr);
        }
        break;
    }
    if ((g_phase == Phase::HELD || g_phase == Phase::RETURN) && g_place_ok && leftgrip::docked() != Part::SLIDE) {
        const Vec3 palm = g_cyl_w.p + rotate(g_gun_w.q, Vec3{v(breechset::LEFT_X_CM) * 0.01f, v(breechset::LEFT_Y_CM) * 0.01f, v(breechset::LEFT_Z_CM) * 0.01f});
        const Vec3 at = mul(inverse(mul(g_gun_w, g_right_in_gun)), Pose{palm, {}}).p;   // seen from the grip: good on any frame
        leftgrip::dock_on(Part::SLIDE, &at);
    }
    bridge::write(bridge::S_BLOCK_FIRE, g_open || active() ? 1.0f : 0.0f);
}

void carry() {
    g_place_ok = false;
    if (!ours() || !g_ok) return;
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last_carry < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    g_last_carry = now;
    if (g_take && g_phase == Phase::OFF && ready::now().hands_are_players && take()) {
        to(Phase::HELD, "LG with the cover open: the left hand has the gun");
        bridge::pulse(0, 0.5f);
    }
    g_take = false;
    if (active()) {
        bridge::write(bridge::S_BLOCK_AIM, 1.0f);   // RG takes rounds now, it is no aim (after boltright's word)
        if (!ready::now().hands_are_players) finish("the hands are not the player's");
    }
    if (active()) {
        // the right hand's target as the VR layer left it (what this file asked last frame, still standing, is not it)
        Pose vr{}, left_room{};
        if (right_target(vr) && !(g_asked_ok && length(vr.p - g_asked.p) < SAME_M)) g_vr_right = vr;
        const bool have = room_now(left_room);
        if (g_phase == Phase::HANDOVER)
            g_gun_w = blend(mul(g_room, g_ho_from), mul(g_vr_right, g_gun_in_right), smooth((now - g_phase_t0) / std::max(g_ho_len, 1e-3f)));
        else {
            if (have) g_gun_room = blend(g_gun_room, mul(left_room, g_gun_in_left), 1.0f - std::exp(-dt / FOLLOW_S));
            g_gun_w = mul(g_room, g_gun_room);
        }
        if (!jointwriter::carry_gun_now(g_tf, g_gun_w.p, g_gun_w.q)) { finish("the gun could not be placed"); return; }
    } else if (!tf_pose(g_tf, g_gun_w)) return;

    // the cover and the drum. What they hang on is read against the gun while the right hand has it: right after a carried gun
    // was moved its joints may still stand where they were
    Pose as_is{}, a{}, b{};
    if (!active() && (g_cyl_on == nullptr || world_of(g_cyl_on, a)) && (g_lid_on == nullptr || world_of(g_lid_on, b))) {
        const Pose to_gun = inverse(g_gun_w);
        g_cyl_base = g_cyl_on != nullptr ? mul(to_gun, a) : Pose{};
        g_lid_base = g_lid_on != nullptr ? mul(to_gun, b) : Pose{};
        g_base_ok = true;
    }
    if (!g_base_ok) return;
    g_lid_k = toward(g_lid_k, g_open ? 1.0f : 0.0f, dt, v(breechset::LID_S));
    if (g_open) g_turn = toward(g_turn, (float)g_turns, dt, v(breechset::TURN_S));
    const bool turning = g_open && (float)g_turns - g_turn > 1e-3f;
    g_hand_k = toward(g_hand_k, turning ? 1.0f : 0.0f, dt, turning ? v(breechset::TURN_S) : HAND_BACK_S);
    if (!g_open && !g_cyl_wrote && local_of(g_cyl, as_is)) g_cyl_rest = as_is;   // the game turns it at each shot
    if (g_lid_k <= 0.0f && !g_lid_wrote && local_of(g_lid, as_is)) g_lid_rest = as_is;
    const Pose cyl{g_cyl_rest.p, qnorm(qmul(g_cyl_rest.q, axis_turn({0, 0, 1}, step_deg() * g_turn)))};
    const Pose lid{g_lid_rest.p, qnorm(qmul(g_lid_rest.q, axis_turn({0, 0, 1}, v(breechset::LID_DEG) * smooth(g_lid_k))))};
    g_cyl_w = mul(mul(g_gun_w, g_cyl_base), cyl);
    g_lid_w = mul(mul(g_gun_w, g_lid_base), lid);
    if (g_open || g_cyl_wrote) {   // the turned drum is left as it stands: the game goes on from there
        jointwriter::ask_joint_local(jointwriter::Owner::Breech, g_cyl, cyl.p, cyl.q);
        g_cyl_wrote = g_open;
        if (!g_open) { g_cyl_rest = cyl; g_turns = 0; g_turn = 0.0f; }
    }
    if (g_lid_k > 0.0f || g_lid_wrote) {
        jointwriter::ask_joint_local(jointwriter::Owner::Breech, g_lid, lid.p, lid.q);
        g_lid_wrote = g_lid_k > 0.0f;
    }
    g_place_ok = finite(g_cyl_w) && finite(g_lid_w);
    // where a round goes in: behind the hole, moved by the app's "well" row (the gun's axes)
    Vec3 off{v(breechset::COVER_X_CM) * 0.01f, v(breechset::COVER_Y_CM) * 0.01f, v(breechset::COVER_Z_CM) * 0.01f}, tuned{};
    g_cover_r = COVER_R_M;
    leftgrip::zone_numbers("well", tuned, g_cover_r);
    g_cover_c = g_lid_w.p + rotate(g_gun_w.q, off + tuned);
}

namespace {
// the right hand: the controller's while it is free, on the cover while docked, on the carried gun's grip on the way back.
// true = `out` is asked for; false = left where the VR layer has it (which is what `out` then says)
bool place_right(float now, Pose& out) {
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    g_last = now;
    const Pose grip = mul(g_gun_w, g_right_in_gun);
    out = grip;
    if (g_phase == Phase::HELD) {
        g_ru = toward(g_ru, g_gate.docked ? 1.0f : 0.0f, dt, GLIDE_S);
        // docked: the hand moved so that the round in its fingers sits at the cover, turned as it held the grip
        out = g_ru <= 0.0f ? g_vr_right : blend(g_vr_right, {g_cover_c - rotate(grip.q, g_reach.p), grip.q}, smooth(g_ru));
        g_right_last = out;
        return g_ru > 0.0f;
    }
    if (g_phase == Phase::RETURN) out = blend(g_right_last, grip, smooth((now - g_phase_t0) / RETURN_S));
    else if (!g_keep_left) out = blend(g_right_last, grip, smooth((now - g_phase_t0) / std::max(g_ho_len, 1e-3f)));   // LG let go in the middle
    return true;
}
} // namespace

void hands() {
    g_cover_d = -1.0f;
    g_fingers_ok = false;
    g_palm = 0;
    Pose stands{};
    if (!ours() || !g_place_ok) return;
    const float now = now_s();
    if (g_open && leftgrip::sphere_wanted("well")) pool::ball(pool::ball_slot(pool::WELL, false), g_cover_c, g_cover_r, pool::Colour::WELL);
    Vec3 ctrl{};
    Quat cq{};
    if (leftgrip::controller_world(true, ctrl, cq)) g_cover_d = length(ctrl - g_cover_c);
    if (active() && leftgrip::ik_right() != nullptr) {
        Pose out{}, round{};
        const bool have = right_target(stands);
        if (have && gunrounds::in_fingers(false, stands, stands, round)) g_reach = mul(inverse(stands), round);
        const bool ask = place_right(now, out);
        if (ask) jointwriter::ask_hand_target(jointwriter::Owner::Breech, leftgrip::ik_right(), out.p, out.q);
        g_asked = out;
        g_asked_ok = ask;
        g_fingers_ok = have && gunrounds::in_fingers(false, stands, ask ? out : stands, g_fingers);
    }

    // the rounds: the chambers as they are, a case on its way out, a round on its way in, the one in the fingers
    if (!g_open || g_n == 0) return;
    const Vec3 back = rotate(g_cyl_w.q, {0, 0, -1});
    const int hole = at_hole(g_turns);
    Pose s{};
    if (g_case_t >= 0.0f && now >= g_case_t) {
        g_case_t = -1.0f;
        gunsounds::say(gunsounds::Moment::CASE_OUT);
        if (gunrounds::seat(hole, s)) gunrounds::drop(hole, mul(g_cyl_w, s), scaled(back, CASE_PUSH_MS));
    }
    for (int i = 0; i < g_n; ++i) {
        if (g_ch[i] == Ch::EMPTY && !(g_case_t >= 0.0f && i == hole)) gunrounds::hide(i);
    }
    if (g_in_i >= 0 && gunrounds::seat(g_in_i, s)) {
        const Pose seat = mul(g_cyl_w, s), entry{seat.p + scaled(back, ENTRY_M), seat.q};
        const float t = now - g_in_t0;
        if (t >= REACH_S + PUSH_S) g_in_i = -1;
        else gunrounds::show_at(g_in_i, t < REACH_S ? blend(g_in_from, entry, smooth(t / REACH_S)) : blend(entry, seat, smooth((t - REACH_S) / PUSH_S)), false);
    }
    if (g_gate.rounds > 0 && g_fingers_ok) {   // the next one at the fingertips, the others in the palm, with the joints that are free
        Free free[HAND_MAX]{};
        int with[HAND_MAX]{};
        const int n = std::min(g_n, HAND_MAX);
        for (int k = 0; k < n; ++k) {
            const int i = at_hole(g_turns + k);
            const bool case_there = g_case_t >= 0.0f && i == hole;   // still in the drum, about to fall
            free[k] = g_ch[i] == Ch::LIVE || i == g_in_i || case_there || gunrounds::falling(i) ? Free::NO : g_ch[i] == Ch::EMPTY ? Free::EMPTY : Free::SPENT;
        }
        const int m = hand_rounds(free, n, g_gate.rounds, with);
        for (int a = 0; a < m; ++a) {
            Pose at = g_fingers;
            if (a > 0 && !gunrounds::in_palm(false, stands, g_asked_ok ? g_asked : stands, a - 1, m - 1, at)) break;
            gunrounds::show_at(at_hole(g_turns + with[a]), at, false);
            if (a > 0) ++g_palm;
        }
    }
}

void turn_hand(Vec3& p, Quat& q) {   // the left hand under the drum goes round with it a little, as if it pushed it on
    if (!ours() || !g_place_ok || g_hand_k <= 0.0f) return;
    const Pose out = mul(about(g_cyl_w.p, axis_turn(rotate(g_cyl_w.q, {0, 0, 1}), v(breechset::HAND_TURN_DEG) * smooth(g_hand_k))), {p, q});
    if (!finite(out)) return;
    p = out.p;
    q = out.q;
}
bool anchor(Vec3& world) { if (!ours() || !g_place_ok) return false; world = g_cyl_w.p; return true; }
bool well(Vec3& centre, float& radius_m) {
    if (!ours() || !g_place_ok) return false;
    centre = g_cover_c;
    radius_m = g_cover_r;
    return true;
}
float well_dist() { return ours() ? g_cover_d : -1.0f; }

std::string state_json() {
    char t[480];
    std::string ch;
    for (int i = 0; i < g_n; ++i) ch += g_ch[i] == Ch::LIVE ? 'L' : g_ch[i] == Ch::SPENT ? 'S' : 'E';
    std::snprintf(t, sizeof t,
                  ",\"breech\":{\"kind\":\"gate\",\"found\":%s,\"open\":%s,\"k\":%.3f,\"phase\":\"%s\",\"rounds\":%d,\"in_palm\":%d,\"docked\":%s,\"need_turn\":%s,\"turns\":%d,\"loaded\":%d,\"carried\":%d,"
                  "\"emptied\":%d,\"chambers\":\"%s\",\"well_d\":%.3f,\"part_w\":[%.4f,%.4f,%.4f]}",
                  g_ok ? "true" : "false", g_open ? "true" : "false", g_lid_k, PHASE_NAME[(int)g_phase], g_gate.rounds, g_palm, g_gate.docked ? "true" : "false", g_gate.need_turn ? "true" : "false", g_turns,
                  ammo::loaded(), ammo::carried(), breech::emptied(), ch.c_str(), g_cover_d, g_cyl_w.p.x, g_cyl_w.p.y, g_cyl_w.p.z);
    return t;
}

} // namespace vr8::gateload
