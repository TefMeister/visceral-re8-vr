// partmove.cpp -- see partmove.h
#include "partmove.h"

#include "boltright.h"
#include "bridge.h"
#include "eject.h"
#include "gun.h"
#include "jointwriter.h"
#include "pumpparts.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "sides.h"
#include "spare.h"
#include "switches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace vr8::partmove {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
// each part's travel in its joint's parent's axes, metres (the old build's rack.cpp, worn: SLIDE_BACK_M, PUMP_BACK_M;
// +z is the muzzle's way, measured 2026-12-11 with the kick); a move's own "travel" in tracks.json sets the length
constexpr Vec3 SLIDE_TRAVEL{0.0f, 0.0f, -0.045f};
constexpr Vec3 PUMP_TRAVEL{0.0f, 0.0f, -0.080f};
constexpr float SLAM_S = 0.07f;            // a part let go runs its whole travel home in this long (b163, Tefa's word)
constexpr float SAME_M = 0.0002f;          // a joint read this near what was written last frame was NOT put back by the game
constexpr int MAX_LINES = 400;
// A BOLT'S LIFT (2026-12-22, RE8-223; the old build's rack.cpp, worn 2026-10-19 / 10-24): the bolt's joint turns about its
// own z before it slides ("+60 went into the gun"), on a timer and not by the hand's turn (the controllers' turn readings
// jumped). Up when a hand takes it, the pull only starts at the top; back home under BOLT_HOME it turns down by itself.
constexpr float BOLT_TURN_DEG = -60.0f;
constexpr float BOLT_LIFT_S = 0.12f;
constexpr float BOLT_HOME = 0.08f;         // the bolt this near home turns down
constexpr float BOLT_WAS_BACK = 0.50f;     // pulled past this, then home again: the stroke is over (it stays down until LT is let go)
constexpr const char* MOVE_RACK = "rack";            // the slide's right side / the pump / the bolt
constexpr const char* MOVE_RACK_LEFT = "rack-left";  // a pistol's slide taken from the left
constexpr const char* MOVE_MAG = "mag-insert";       // the magazine's (puppet.cpp, reload.cpp): only its frame is told here
// the joint names tried in order (gun survey 2026-10-24: the M1897's pump is Reload_Slider, the W870's is Slide; the
// WCX's charging handle is Handle with its Bolt under it; the Dragoon's is Lever)
const wchar_t* const PUMP_JOINTS[] = {L"Reload_Slider", L"Pump", L"Forend", L"Slide"};
const wchar_t* const RACK_JOINTS[] = {L"Slide", L"Handle", L"Lever", L"Bolt"};
// a second joint that moves as much as the part (the M1897's bolt cover opens with its pump, Tefa 2026-11-01)
struct Follow { const char* gun; const wchar_t* joint; };
const Follow FOLLOW[] = {{"ri3036_Inventory", L"Bolt"}, {"ri3084_Inventory", L"Bolt"}, {"ri3147_Inventory", L"Bolt"}};

struct Pose { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

unsigned g_generation = ~0u;
MO* g_joint = nullptr;           // the part's joint on the gun in hand
MO* g_parent = nullptr;          // its parent joint (the travel is in its axes)
MO* g_follow = nullptr;
MO* g_hammer = nullptr;          // 2026-12-29 (F-725, pumpparts.h): the M1897's hammer and carrier, turned as far as the pump is pulled
MO* g_carrier = nullptr;
pumpparts::Hammer g_hammer_at;
bool g_hammer_new = true;
std::string g_joint_name;
Vec3 g_rest{}, g_follow_rest{};  // local places at rest
bool g_rest_ok = false, g_rest_from_bind = false;
Vec3 g_travel{};                 // the full travel, the parent's axes
float g_p = 0.0f;                // how far the part is pulled now
float g_game_p = 0.0f;           // how far the GAME has it (its own slide: a shot, an empty gun's lock)
bool g_driving = false;          // this file writes the joint this frame
bool g_wrote = false;            // ... and did last frame
Vec3 g_written{};
Vec3 g_lag_local{};              // the part's place wanted this frame minus where its joint stood when read
bool g_pulling = false;          // the hand's pull is live (LT held on a docked part)
float g_u0 = 0.0f, g_p0 = 0.0f;
float g_turn = 0.0f;             // a bolt's lift, 0 = down, 1 = up
Quat g_rest_rot{0, 0, 0, 1};     // the bolt joint's own turn at rest
bool g_rest_rot_ok = false, g_turn_wrote = false;
bool g_was_back = false, g_stroke_over = false;
bool g_closed = false;           // rack.cpp: the part is kept shut until the game lets its own lock go
bool g_keep_shut = false;        // rack.cpp: a bolt whose action is due stays shut while no hand has it (keep_shut())
constexpr float CLOSED_UNTIL = 0.5f;
const char* g_by = "none";       // "app" | "hand" | "home" | "none"
float g_last = -1.0f;
int g_lines = 0;
unsigned long long g_driven_frames = 0, g_put_back_frames = 0;

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

Call& joint_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& joint_base_local_position() { static Call c("via.Joint", "get_BaseLocalPosition", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }
Call& joint_parent() { static Call c("via.Joint", "get_Parent", 0); return c; }
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

bool local_of(MO* joint, Vec3& out) { return joint != nullptr && joint_local_position().value(joint, &out, sizeof out) && std::isfinite(out.x); }
bool gun_world(Pose& out) {
    if (boltright::gun(out.p, out.q)) return true;   // 2026-12-22: the rifle as the left hand carries it this frame
    MO* tf = gun::now().transform;
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return std::isfinite(out.p.x) && std::isfinite(out.q.w);
}
// the axes the part's local place is in: its parent joint's turn in the world (the gun's own when it has none)
Quat parent_turn(const Pose& gun) {
    Quat q{};
    if (g_parent != nullptr && joint_rotation().value(g_parent, &q, sizeof q) && std::isfinite(q.w)) return qnorm(q);
    return gun.q;
}

void say(const char* fmt, float a = 0.0f, float b = 0.0f, float c = 0.0f) {
    if (g_lines++ >= MAX_LINES) return;
    char text[320];
    std::snprintf(text, sizeof text, fmt, a, b, c);
    LOGI("%s partmove: %s", TAG, text);
}

const char* kind_word(const gun::Kind& k) { return k.pump ? "pump" : k.shape == gun::Shape::PISTOL ? "slide" : k.bolt ? "bolt" : "charging handle"; }
const char* title(const gun::Kind& k) { return k.pump ? "Pump action" : k.shape == gun::Shape::PISTOL ? "Slide rack" : "Bolt rack"; }

// the move a part of this gun has ("" = none)
const char* move_of(const gun::Kind& k, leftgrip::Part part) {
    if (g_joint == nullptr) return "";
    switch (part) {
    case leftgrip::Part::SLIDE: return k.rack ? MOVE_RACK : "";
    case leftgrip::Part::SLIDE_LEFT: return k.rack && k.shape == gun::Shape::PISTOL ? MOVE_RACK_LEFT : "";
    case leftgrip::Part::GRIP: return k.pump ? MOVE_RACK : "";
    default: return "";
    }
}
// the hold key's move for a part that has no move of its own (RE8-154 step B); the Grip zones window's row names
const char* hold_of(leftgrip::Part part) {
    switch (part) {
    case leftgrip::Part::SLIDE: return "hold-part";
    case leftgrip::Part::SLIDE_LEFT: return "hold-slide-left";
    case leftgrip::Part::GRIP: return "hold-grip";
    case leftgrip::Part::MAG: return "hold-mag";
    case leftgrip::Part::MAG_HC: return "hold-mag-hc";
    default: return "";
    }
}
leftgrip::Part part_of_row(const std::string& row) {
    if (row == "part") return leftgrip::Part::SLIDE;
    if (row == "slide-left") return leftgrip::Part::SLIDE_LEFT;
    if (row == "grip") return leftgrip::Part::GRIP;
    if (row == "mag") return leftgrip::Part::MAG;          // (no move of its own: only its hold key, hold_of())
    if (row == "mag-hc") return leftgrip::Part::MAG_HC;
    return leftgrip::Part::NONE;
}
const char* spot_of(leftgrip::Part part) {   // handpose.cpp's names for the left hand docked there
    switch (part) {
    case leftgrip::Part::SLIDE: return "slide";
    case leftgrip::Part::SLIDE_LEFT: return "slide from the left";
    case leftgrip::Part::GRIP: return "front grip";
    default: return "";
    }
}

// a new gun in hand: its part's joint, the joint's rest, its travel
void look(const gun::Now& g) {
    g_joint = g_parent = g_follow = g_hammer = g_carrier = nullptr;
    g_hammer_new = true;
    g_joint_name.clear();
    g_rest_ok = g_rest_from_bind = g_driving = g_wrote = g_pulling = false;
    g_p = g_game_p = 0.0f;
    g_closed = false;
    g_turn = 0.0f;
    g_rest_rot_ok = g_turn_wrote = g_was_back = g_stroke_over = false;
    g_lag_local = {0, 0, 0};
    g_by = "none";
    if (g.transform == nullptr || g.kind == nullptr || !(g.kind->rack || g.kind->pump)) return;
    const bool pump = g.kind->pump;
    for (const wchar_t* name : (pump ? PUMP_JOINTS : RACK_JOINTS)) {
        if ((g_joint = jointwriter::joint_by_name(g.transform, name)) == nullptr) continue;
        for (const wchar_t* c = name; *c != 0; ++c) g_joint_name += (char)*c;
        break;
    }
    if (g_joint == nullptr) { say("this gun has none of the part joints the table names: no move for it"); return; }
    g_parent = joint_parent().ptr(g_joint);
    for (const auto& f : FOLLOW)
        if (g.id == f.gun) {
            g_follow = jointwriter::joint_by_name(g.transform, f.joint);
            if (switches::off("pumpparts")) continue;
            g_hammer = jointwriter::joint_by_name(g.transform, L"Hammer");
            g_carrier = jointwriter::joint_by_name(g.transform, L"Carrier");
            say(g_hammer != nullptr && g_carrier != nullptr ? "the hammer and the shell carrier go with the pump" : "the hammer or the shell carrier was NOT FOUND: the game moves it");
        }
    g_travel = pump ? PUMP_TRAVEL : SLIDE_TRAVEL;
    if (g.kind->bolt) {
        g_rest_rot_ok = jointwriter::read_local_rotation(g_joint, g_rest_rot);
        if (g_rest_rot_ok) g_rest_rot = qnorm(g_rest_rot);
        say(g_rest_rot_ok ? "a bolt: it lifts (%.0f degrees in %.2f s) before it is pulled" : "a bolt, but its joint's turn was NOT READ: no lift", BOLT_TURN_DEG, BOLT_LIFT_S);
    }
    // the rest: the joint's bind place when the engine gives it (an empty gun's slide is drawn locked back, so the place
    // at the first look can be the pulled one: the old build's worn fault of 2026-11-01), else the place now
    Vec3 now{}, bind{};
    const bool have_now = local_of(g_joint, now);
    const bool have_bind = joint_base_local_position().value(g_joint, &bind, sizeof bind) && std::isfinite(bind.x);
    if (have_bind) { g_rest = bind; g_rest_ok = g_rest_from_bind = true; }
    else if (have_now) { g_rest = now; g_rest_ok = true; }
    if (g_follow != nullptr) {
        Vec3 fb{};
        if (joint_base_local_position().value(g_follow, &fb, sizeof fb) && std::isfinite(fb.x)) g_follow_rest = fb;
        else if (!local_of(g_follow, g_follow_rest)) g_follow = nullptr;
    }
    if (g_lines++ < MAX_LINES)
        LOGI("%s partmove: %s: the %s is the joint %s%s; its rest %.4f %.4f %.4f (%s), now %.4f %.4f %.4f; travel %.1f cm along %s%s", TAG,
             g.kind->name, kind_word(*g.kind), g_joint_name.c_str(), g_parent != nullptr ? "" : " (no parent joint: the gun's own axes)",
             g_rest.x, g_rest.y, g_rest.z, g_rest_from_bind ? "the bind place" : have_now ? "as it stood at the first look" : "NOT READ",
             now.x, now.y, now.z, length(g_travel) * 100.0f, "the parent's -z", g_follow != nullptr ? "; a second joint follows it" : "");
}

float travel_length(const char* move) {
    const float own = puppet::track_view(move).travel;
    return own > 0.0f ? own : length(g_travel);
}
Vec3 travel_for(const char* move) {
    const float len = length(g_travel);
    return len > 1e-6f ? scaled(g_travel, travel_length(move) / len) : g_travel;
}
} // namespace

float pulled() { return g_p; }
void close_now() { g_closed = true; }
void keep_shut(bool on) {
    if (on != g_keep_shut) say(on ? "the part (bolt or pump) is kept shut until a hand works it" : "the part is no longer kept shut");
    g_keep_shut = on;
}
bool by_someone() { return g_by[0] == 'h' && g_by[1] == 'a' || g_by[0] == 'a'; }   // "hand" or "app", not "home" / "none"

void pose() {
    const auto& g = gun::now();
    if (g.generation != g_generation) { g_generation = g.generation; look(g); }
    g_lag_local = {0, 0, 0};
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    g_last = now;
    if (g_joint == nullptr || !g_rest_ok || g.kind == nullptr || !ready::now().hands_are_players) { g_driving = g_wrote = g_pulling = false; g_by = "none"; return; }

    // where the joint stands before anything is written this frame: the game's own place for it, unless it is still
    // what this file wrote last frame (then the game did not put it back, and its own place is not known this frame)
    Vec3 read{};
    const bool have_read = local_of(g_joint, read);
    const Vec3 tr_rack = travel_for(MOVE_RACK);
    const float len2 = dot(tr_rack, tr_rack);
    const bool put_back = have_read && (!g_wrote || length(read - g_written) > SAME_M);
    if (put_back && len2 > 1e-9f) g_game_p = std::clamp(dot(read - g_rest, tr_rack) / len2, 0.0f, 1.0f);
    if (g_wrote) { ++g_driven_frames; if (put_back) ++g_put_back_frames; }

    // the source: the app's slider, else the hand's pull, else home
    std::string zone, move;
    float step = 0.0f;
    const char* by = "none";
    const char* live = "";               // the move whose travel applies
    bool hold = false;                   // the part is held where pulled says (written every frame)
    if (puppet::part_step(zone, move, step) && move == move_of(*g.kind, part_of_row(zone))) {
        const int steps = std::max(1, puppet::track_view(move.c_str()).steps);
        g_p = std::clamp(step / (float)steps, 0.0f, 1.0f);
        g_pulling = false;
        by = "app";
        live = move == MOVE_RACK_LEFT ? MOVE_RACK_LEFT : MOVE_RACK;
        hold = true;
    } else {
        const leftgrip::Part docked = leftgrip::app_has_hand() ? leftgrip::Part::NONE : leftgrip::docked();
        const char* m = move_of(*g.kind, docked);
        Pose gun{};
        Vec3 hand{};
        const bool lt = !spare::beside() && bridge::flag(sides::work_hand().trigger);   // the work hand's: LT, or RT on a gun in the left hand
        // THE THIRD SOURCE (2026-12-22, boltright.h): the RIGHT hand on the bolt; boltright.cpp measures its controller along
        // the bolt's line on the rifle as the left hand carries it
        float u = 0.0f;
        bool have_u = !puppet::on() && boltright::pull_u(u);
        if (have_u) m = MOVE_RACK;
        else if (m[0] != 0 && lt && gun_world(gun) && leftgrip::real_work_hand(hand)) {
            // the controller along the part's travel line, in the gun's own frame (moving the whole gun pulls nothing)
            const Vec3 tr0 = travel_for(m);
            u = dot(hand - gun.p, rotate(parent_turn(gun), scaled(tr0, 1.0f / std::max(length(tr0), 1e-6f))));
            have_u = true;
        }
        if (have_u) {
            const float len = length(travel_for(m));
            if (!g_pulling) { g_pulling = true; g_u0 = u; g_p0 = g_driving ? g_p : g_game_p; g_was_back = g_stroke_over = false; say("the hand's pull is live (LT on the docked part), from %.0f %% pulled", g_p0 * 100.0f); }
            const bool bolt = g.kind->bolt && g_rest_rot_ok;
            if (bolt && (g_stroke_over || (g_turn < 1.0f && g_p0 <= BOLT_HOME))) g_u0 = u;   // not up yet (or done): the pull's zero is where the hand is
            g_p = g_stroke_over ? 0.0f : std::clamp(g_p0 + (u - g_u0) / std::max(len, 1e-6f), 0.0f, 1.0f);
            if (bolt && g_p >= BOLT_WAS_BACK) g_was_back = true;
            if (bolt && g_was_back && g_p <= BOLT_HOME && !g_stroke_over) { g_stroke_over = true; g_p = 0.0f; say("the bolt is home again: it turns down"); }
            by = "hand";
            live = m;
            hold = true;
        } else if (g_pulling) {
            g_pulling = false;
            say("the pull was let go at %.0f %%: the part runs home", g_p * 100.0f);
        }
    }
    if (g_closed && (g_game_p < CLOSED_UNTIL || hold)) g_closed = false;   // the game let its own lock go (a shot), or a hand has it
    if (!hold && (g_closed || g_keep_shut)) {   // 2026-12-22 (rack.h): racked: shut, though the game still draws its empty-gun lock; or a bolt that is due
        g_p = std::max(0.0f, g_p - dt / SLAM_S);
        g_driving = true;
        by = "closed";
    } else if (!hold) {
        if (g_driving) {   // home: toward where the game has it, the whole travel in SLAM_S
            const float stepd = dt / SLAM_S;
            if (std::fabs(g_p - g_game_p) <= stepd) { g_p = g_game_p; g_driving = false; }
            else { g_p += g_p > g_game_p ? -stepd : stepd; by = "home"; }
        } else {
            g_p = g_game_p;   // nobody pulls: the hand on the part rides the game's own slide
        }
    } else {
        g_driving = true;
    }
    if (std::string(by) != g_by && g_lines < MAX_LINES) {
        if (std::string(by) == "app") say("the app's slider has the part (%.0f %% pulled)", g_p * 100.0f);
        else if (std::string(by) == "none" && g_driven_frames != 0) {
            LOGI("%s partmove: the part is the game's again; while it was driven (%llu frames) the game had put its joint back before %llu of them", TAG, g_driven_frames, g_put_back_frames);
            g_driven_frames = g_put_back_frames = 0;
        }
    }
    g_by = by;

    // a bolt's lift: up while a hand has it (and its stroke is not over) or while it is off home, else down
    bool turning = false;
    if (g.kind->bolt && g_rest_rot_ok) {
        const bool up = (hold && !g_stroke_over) || (g_p > BOLT_HOME && !(g_keep_shut && !hold));
        const float was = g_turn;
        g_turn = std::clamp(g_turn + (up ? dt : -dt) / BOLT_LIFT_S, 0.0f, 1.0f);
        if (was < 1.0f && g_turn >= 1.0f) say("the bolt is up");
        if (was > 0.0f && g_turn <= 0.0f) say("the bolt is down");
        turning = g_turn > 0.0f || g_turn_wrote;   // one more frame at rest after the way down
    }
    g_wrote = false;
    if (!g_driving && !turning) { g_turn_wrote = false; return; }
    const Vec3 tr = travel_for(live[0] != 0 ? live : MOVE_RACK);
    const Vec3 want = g_rest + scaled(tr, g_p);
    if (turning) {
        const float h = BOLT_TURN_DEG * g_turn * 3.14159265f / 360.0f;
        jointwriter::ask_joint_local(jointwriter::Owner::PartMove, g_joint, want, qnorm(qmul(g_rest_rot, Quat{0.0f, 0.0f, std::sin(h), std::cos(h)})));
        g_turn_wrote = g_turn > 0.0f;
    } else if (g.kind->bolt && g_rest_rot_ok) jointwriter::ask_joint_local(jointwriter::Owner::PartMove, g_joint, want, g_rest_rot);   // down: the game's motion lifts it too
    else jointwriter::ask_local_position(jointwriter::Owner::PartMove, g_joint, want);
    if (g_follow != nullptr) jointwriter::ask_local_position(jointwriter::Owner::PartMove, g_follow, g_follow_rest + scaled(tr, g_p));
    if (g_hammer != nullptr || g_carrier != nullptr) {
        g_hammer_at.step(eject::case_in(), g_hammer_new, g_p);
        g_hammer_new = false;
        const auto about_x = [](float deg) { const float h = deg * 3.14159265f / 360.0f; return Quat{std::sin(h), 0.0f, 0.0f, std::cos(h)}; };
        if (g_hammer != nullptr) jointwriter::ask_local_rotation(jointwriter::Owner::PartMove, g_hammer, about_x(g_hammer_at.deg()));
        if (g_carrier != nullptr) jointwriter::ask_local_rotation(jointwriter::Owner::PartMove, g_carrier, about_x(pumpparts::carrier_deg(g_p)));
    }
    g_written = want;
    g_wrote = true;
    if (have_read) g_lag_local = want - read;
}

bool hand_shift(leftgrip::Part part, Vec3& world_dp, Quat& world_dq, bool ride) {
    world_dp = {0, 0, 0};
    world_dq = {0, 0, 0, 1};
    const auto& g = gun::now();
    if (g.kind == nullptr) return false;
    Pose gun{};
    if (!gun_world(gun)) return false;
    const char* move = g_joint != nullptr && g_rest_ok ? move_of(*g.kind, part) : "";
    if (move[0] == 0) {
        // 2026-12-16 (RE8-154 step B): a part with NO move has a HOLD key: the move "hold-<row>", frame 0 (the app's six
        // sliders with the hand held on such a row). The hand's place and turn from its kept hold, in the gun's axes.
        const char* hold = hold_of(part);
        Vec3 hold_pos{};
        Quat hold_rot{0, 0, 0, 1};
        if (hold[0] == 0 || !puppet::track_hand(hold, 0.0f, hold_pos, hold_rot)) return false;
        world_dp = rotate(gun.q, sides::fit(hold_pos));
        world_dq = qnorm(qmul(qmul(gun.q, sides::fit(hold_rot)), conjugate(gun.q)));
        return std::isfinite(world_dp.x) && std::isfinite(world_dq.w);
    }
    Vec3 key_pos{};
    Quat key_rot{0, 0, 0, 1};
    puppet::track_hand(move, g_p * (float)std::max(1, puppet::track_view(move).steps), key_pos, key_rot);
    const Quat pq = parent_turn(gun);
    // ride: the whole travel so far (a kept hold is in the gun hand's frame); else none (the zone the hand was placed from
    // already sits on the part as drawn: leftgrip.cpp adds joint_lag() to its anchor)
    world_dp = rotate(pq, ride ? scaled(travel_for(move), g_p) : Vec3{0, 0, 0}) + rotate(gun.q, sides::fit(key_pos));
    world_dq = qnorm(qmul(qmul(gun.q, sides::fit(key_rot)), conjugate(gun.q)));
    return std::isfinite(world_dp.x) && std::isfinite(world_dq.w);
}
bool hand_shift_row(const std::string& window_row, Vec3& world_dp, Quat& world_dq, bool ride) {
    return hand_shift(part_of_row(window_row), world_dp, world_dq, ride);
}

bool part_frame(Vec3& rest_world, Vec3& travel_world, Vec3& axis_world) {
    static Call joint_position("via.Joint", "get_Position", 0);
    Pose gun{};
    Vec3 at{};
    Quat jq{};
    if (g_joint == nullptr || !g_rest_ok || !gun_world(gun) || !joint_position.value(g_joint, &at, sizeof at) || !std::isfinite(at.x) ||
        !joint_rotation().value(g_joint, &jq, sizeof jq) || !std::isfinite(jq.w)) return false;
    travel_world = rotate(parent_turn(gun), travel_for(MOVE_RACK));
    rest_world = at - scaled(travel_world, g_driving ? g_p : g_game_p);
    axis_world = rotate(qnorm(jq), Vec3{0.0f, 0.0f, 1.0f});
    return true;
}
float lift_deg() { return BOLT_TURN_DEG * g_turn; }

Vec3 joint_lag(MO* joint) {
    Pose gun{};
    if (joint == nullptr || joint != g_joint || !g_wrote || !gun_world(gun)) return {0, 0, 0};
    return rotate(parent_turn(gun), g_lag_local);
}

bool live_move(std::string& move, std::string& spot, float& frame, int& steps) {
    const auto& g = gun::now();
    if (g.kind == nullptr) return false;
    // the magazine's move: the app's slider, or in play the step on its guided way in
    float s = 0.0f;
    std::string m;
    if (puppet::move_step(m, s) && m == MOVE_MAG) { move = m; spot = "magazine in hand"; frame = s; steps = std::max(1, puppet::track_view(MOVE_MAG).steps); return true; }
    if (!puppet::on() && (s = reload::path_step()) >= 0.0f) { move = MOVE_MAG; spot = "magazine in hand"; frame = s; steps = std::max(1, puppet::track_view(MOVE_MAG).steps); return true; }
    // a part's move: the part the hand is docked on
    const leftgrip::Part docked = leftgrip::docked();
    const char* pm = move_of(*g.kind, docked);
    if (pm[0] == 0) return false;
    move = pm;
    spot = spot_of(docked);
    steps = std::max(1, puppet::track_view(pm).steps);
    frame = g_p * (float)steps;
    return true;
}

std::string state_json() {
    const auto& g = gun::now();
    char buf[256];
    std::snprintf(buf, sizeof buf, ",\"part\":{\"joint\":\"%s\",\"ok\":%s,\"p\":%.4f,\"game_p\":%.4f,\"travel\":%.4f,\"by\":\"%s\",\"bind\":%s,\"turn\":%.2f}",
                  g_joint_name.c_str(), g_joint != nullptr && g_rest_ok ? "true" : "false", g_p, g_game_p, length(g_travel), g_by, g_rest_from_bind ? "true" : "false", g_turn);
    std::string out = buf, rows;
    Vec3 at{};   // the joint's local place as it stands after the joint writer: what is drawn
    if (local_of(g_joint, at)) {
        std::snprintf(buf, sizeof buf, ",\"part_at\":[%.5f,%.5f,%.5f],\"part_rest\":[%.5f,%.5f,%.5f]", at.x, at.y, at.z, g_rest.x, g_rest.y, g_rest.z);
        out += buf;
    }
    if (g.kind != nullptr && g_joint != nullptr) {
        for (const char* row : {"part", "slide-left", "grip"}) {
            const char* m = move_of(*g.kind, part_of_row(row));
            if (m[0] == 0) continue;
            std::snprintf(buf, sizeof buf, "%s{\"row\":\"%s\",\"move\":\"%s\",\"title\":\"%s\"}", rows.empty() ? "" : ",", row, m, title(*g.kind));
            rows += buf;
        }
    }
    return out + ",\"partmoves\":[" + rows + "]";
}

} // namespace vr8::partmove
