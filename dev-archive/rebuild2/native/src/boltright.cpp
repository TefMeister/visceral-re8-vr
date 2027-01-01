// boltright.cpp -- see boltright.h
#include "boltright.h"

#include "bridge.h"
#include "gun.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "partmove.h"
#include "paths.h"
#include "puppet.h"
#include "spare.h"
#include "ready.h"
#include "reload.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr8::boltright {

namespace {
// ---- the named numbers (the old build's settings.h, Tefa's passes of 2026-11-01) ---------------------------------
constexpr float GLIDE_S = 0.15f;       // the right hand's way from the grip onto the bolt, and back
constexpr float FOLLOW_S = 0.40f;      // the carried rifle covers 63 % of the way to the left controller in this long
constexpr float HANDOVER_S = 0.30f;    // the rifle and the hand back onto the right controller
constexpr float DROP_S = 0.12f;        // ... when LG was let go in the middle
constexpr float BUZZ = 0.25f;          // the right hand feels the take
constexpr float NO_RACK_P = 0.02f;     // the bolt this near home: no rack under way (LT let go ends it)
constexpr float SAME_M = 1e-6f;        // a hand target this near what was asked last frame was not written by the VR layer since
constexpr int MAX_LINES = 200;
// boltright.txt: the hand's nudge on the bolt x y z (cm, the gun's axes), palm on the bolt 1 / the wrist 0, turns with the lift 1 / 0
float g_set[5] = {-4.0f, 0.0f, 0.0f, 1.0f, 1.0f};   // -4 cm: toward the F2's handle [seen 2026-12-22, simulator pictures at 0, +5, -7]
float g_set_at = -10.0f;

enum class Phase { OFF, ON, BACK, HANDOVER };
struct Pose { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

Phase g_phase = Phase::OFF;
float g_k = 0.0f;                 // the glide: 0 = the hand on the grip, 1 = on the bolt
Pose g_gun{};                     // the rifle as carried now
Pose g_gun_in_left{}, g_right_in_gun{}, g_gun_in_right{};
Vec3 g_bolt_rest{}, g_travel{}, g_axis{0, 0, 1};   // the bolt's joint at rest, its whole travel, its own z: the gun's frame
Vec3 g_palm{};                    // the wrist to the palm's middle, the hand's own frame
Vec3 g_local_p{};
Quat g_local_q{0, 0, 0, 1};
bool g_parented = false;
MO* g_tf = nullptr;
unsigned g_generation = 0;
float g_ho_t0 = 0.0f, g_ho_len = HANDOVER_S;
bool g_rg_was = false;
float g_last = -1.0f;
Pose g_vr_right{}, g_asked{};     // the right hand's target as the VR layer left it; as this file asked it last
bool g_asked_ok = false;
float g_taken_back = 0.0f, g_taken_back_max = 0.0f;   // how far from where it was carried the gun stood at the next frame's start
int g_lines = 0, g_frames = 0;
// THE ROOM (b300): the rifle trails the left controller IN THE ROOM, and the bolt's pull is measured there. In the world
// both controllers jump when the player's own place moves (a step with the stick; the game's aim pulls the view 8 cm
// forward [measured 2026-12-22, simulator]) and the trailing rifle was left behind: the bolt pulled itself.
Pose g_gun_room{}, g_ho_from_room{};
Pose g_room{};                    // the room in the world this frame (from the left controller in both)
float g_pull_max = 0.0f;

float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Pose mul(const Pose& a, const Pose& b) { return {a.p + rotate(a.q, b.p), qnorm(qmul(a.q, b.q))}; }
Pose inverse(const Pose& a) {
    const Quat i = conjugate(a.q);
    return {rotate(i, scaled(a.p, -1.0f)), i};
}
Pose blend(const Pose& a, const Pose& b, float k) {
    k = std::clamp(k, 0.0f, 1.0f);
    const float s = a.q.x * b.q.x + a.q.y * b.q.y + a.q.z * b.q.z + a.q.w * b.q.w < 0.0f ? -1.0f : 1.0f;   // the short way round
    return {a.p + scaled(b.p - a.p, k),
            qnorm({a.q.x + (s * b.q.x - a.q.x) * k, a.q.y + (s * b.q.y - a.q.y) * k, a.q.z + (s * b.q.z - a.q.z) * k, a.q.w + (s * b.q.w - a.q.w) * k})};
}
float smooth(float k) { k = std::clamp(k, 0.0f, 1.0f); return k * k * (3.0f - 2.0f * k); }

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& tf_local_position() { static Call c("via.Transform", "get_LocalPosition", 0); return c; }
Call& tf_local_rotation() { static Call c("via.Transform", "get_LocalRotation", 0); return c; }
Call& tf_parent() { static Call c("via.Transform", "get_Parent", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

bool tf_pose(MO* tf, Pose& out) {
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return std::isfinite(out.p.x) && std::isfinite(out.q.w);
}

void say(const char* fmt, float a = 0.0f, float b = 0.0f, float c = 0.0f) {
    if (g_lines++ >= MAX_LINES) return;
    char text[360];
    std::snprintf(text, sizeof text, fmt, a, b, c);
    LOGI("%s boltright: %s", TAG, text);
}

void read_file() {
    const float now = now_s();
    if (now - g_set_at < 2.0f) return;
    g_set_at = now;
    FILE* f = _wfopen(paths::data(L"boltright.txt").c_str(), L"r");
    if (f == nullptr) return;
    float v[5];
    const int n = std::fscanf(f, "%f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4]);
    std::fclose(f);
    if (n != 5 || std::memcmp(v, g_set, sizeof v) == 0) return;
    std::memcpy(g_set, v, sizeof v);
    LOGI("%s boltright: boltright.txt: the hand's nudge on the bolt %.1f %.1f %.1f cm, %s on the bolt, %s", TAG, g_set[0], g_set[1], g_set[2],
         g_set[3] > 0.5f ? "the palm" : "the wrist", g_set[4] > 0.5f ? "the hand turns with the lift" : "the hand does not turn with the lift");
}

// the room in the world now, and the left controller in the room: both from the left controller's two readings
bool room_now(Pose& room, Pose& left_room) {
    Pose left_world{};
    if (!leftgrip::controller_world(false, left_world.p, left_world.q) || !leftgrip::controller_room(false, left_room.p, left_room.q)) return false;
    room = mul(left_world, inverse(left_room));
    return true;
}

// the rifle goes back to the right hand NOW: its own place on its parent put back, nothing carried from here on
void finish(const char* why, bool gun_still_ours) {
    if (gun_still_ours && g_parented) jointwriter::put_gun_back_now(g_tf, g_local_p, g_local_q);
    if (g_lines++ < MAX_LINES)
        LOGI("%s boltright: the rifle is the right hand's again (%s)%s; carried %d frames, the bolt pulled up to %.0f %%; at a frame's start the gun stood up to %.1f cm from where it was carried", TAG,
             why, gun_still_ours && g_parented ? ", its own place on its parent put back" : "", g_frames, g_pull_max * 100.0f, g_taken_back_max * 100.0f);
    g_phase = Phase::OFF;
    g_k = 0.0f;
    g_tf = nullptr;
    g_asked_ok = false;
}

void start_handover(float seconds, const char* why) {
    g_phase = Phase::HANDOVER;
    g_ho_from_room = g_gun_room;
    g_ho_t0 = now_s();
    g_ho_len = seconds;
    g_k = 0.0f;   // (a drop: the hand is taken to the grip at once; it is eased with the rifle)
    // (b303: this line went through say() with a text where a number was expected and threw in every handover's first
    // frame; REFramework caught it and the rest of that frame's joint work was lost [seen in the log, 2026-12-22])
    if (g_lines++ < MAX_LINES) LOGI("%s boltright: %s: the rifle eases back onto the right controller over %.2f s", TAG, why, seconds);
}

bool take(const gun::Now& g, const ready::Snapshot& player, const Pose& right_target) {
    Pose left{}, left_room{}, g0{};
    Vec3 rest_w{}, travel_w{}, axis_w{};
    if (!leftgrip::controller_world(false, left.p, left.q) || !room_now(g_room, left_room) || !tf_pose(g.transform, g0) || !partmove::part_frame(rest_w, travel_w, axis_w)) {
        say("RG with LG + LT on the front, but the left controller, the gun or the bolt's joint could not be read: not taken");
        return false;
    }
    const Pose ig = inverse(g0);
    g_gun_in_left = mul(inverse(left), g0);
    g_right_in_gun = mul(ig, right_target);
    g_gun_in_right = mul(inverse(right_target), g0);
    g_bolt_rest = rotate(ig.q, rest_w - g0.p);
    g_travel = rotate(ig.q, travel_w);
    g_axis = rotate(ig.q, axis_w);
    g_gun = g0;                       // it starts where it is drawn: no jump at the take
    g_gun_room = mul(inverse(g_room), g0);
    g_palm = {0, 0, 0};
    {   // the palm's middle: half way from the wrist to the middle finger's knuckle (fingerwall.cpp's palm)
        MO* wrist = jointwriter::joint_by_name(player.transform, L"R_Hand");
        MO* knuckle = jointwriter::joint_by_name(player.transform, L"R_MiddleF1");
        Vec3 wp{}, kp{};
        Quat wq{};
        if (wrist != nullptr && knuckle != nullptr && joint_position().value(wrist, &wp, sizeof wp) && joint_position().value(knuckle, &kp, sizeof kp) &&
            joint_rotation().value(wrist, &wq, sizeof wq) && std::isfinite(wp.x) && std::isfinite(kp.x) && std::isfinite(wq.w))
            g_palm = rotate(conjugate(qnorm(wq)), scaled(kp - wp, 0.5f));
    }
    g_tf = g.transform;
    g_generation = g.generation;
    g_parented = tf_parent().ptr(g.transform) != nullptr && tf_local_position().value(g.transform, &g_local_p, sizeof g_local_p) &&
                 tf_local_rotation().value(g.transform, &g_local_q, sizeof g_local_q) && std::isfinite(g_local_p.x) && std::isfinite(g_local_q.w);
    g_phase = Phase::ON;
    g_k = 0.0f;
    g_frames = 0;
    g_pull_max = g_taken_back = g_taken_back_max = 0.0f;
    g_asked_ok = false;
    bridge::pulse(1, BUZZ);
    if (g_lines++ < MAX_LINES)
        LOGI("%s boltright: RG with LG + LT on the front of the %s: the rifle is carried by the left hand, the right hand goes to the bolt (the gun %s; the bolt %.1f cm from the right hand's target, its travel %.1f cm; the palm %.1f cm from the wrist)", TAG,
             g.kind->name, g_parented ? "has a parent: its own place on it is kept" : "has NO parent: the game places it",
             length(rest_w - right_target.p) * 100.0f, length(travel_w) * 100.0f, length(g_palm) * 100.0f);
    return true;
}

// the right hand's target on the bolt: the palm on the joint (plus the nudge), the hand's turn as it held the grip,
// both riding the bolt's travel and its lift
Pose bolt_hand() {
    const Vec3 bolt = g_gun.p + rotate(g_gun.q, g_bolt_rest + scaled(g_travel, partmove::pulled()));
    const Quat hand0 = qnorm(qmul(g_gun.q, g_right_in_gun.q));
    Quat turn{0, 0, 0, 1};
    if (g_set[4] > 0.5f) {
        const float h = partmove::lift_deg() * 3.14159265f / 360.0f, s = std::sin(h);
        const Vec3 axis = rotate(g_gun.q, g_axis);
        turn = qnorm({axis.x * s, axis.y * s, axis.z * s, std::cos(h)});
    }
    Vec3 offs = rotate(g_gun.q, Vec3{g_set[0] * 0.01f, g_set[1] * 0.01f, g_set[2] * 0.01f});
    if (g_set[3] > 0.5f) offs = offs - rotate(hand0, g_palm);
    return {bolt + rotate(turn, offs), qnorm(qmul(turn, hand0))};
}
} // namespace

bool active() { return g_phase != Phase::OFF; }

bool gun(Vec3& p, Quat& q) {
    if (g_phase == Phase::OFF) return false;
    p = g_gun.p;
    q = g_gun.q;
    return true;
}

bool gun_hand(Vec3& p, Quat& q) {
    if (g_phase == Phase::OFF) return false;
    const Pose grip = mul(g_gun, g_right_in_gun);
    p = grip.p;
    q = grip.q;
    return true;
}

bool pull_u(float& u) {
    if (g_phase != Phase::ON || g_k < 1.0f) return false;
    Pose right{};
    const float len = length(g_travel);
    if (len < 1e-6f || !leftgrip::controller_room(true, right.p, right.q)) return false;
    u = dot(right.p - g_gun_room.p, rotate(g_gun_room.q, scaled(g_travel, 1.0f / len)));
    return std::isfinite(u);
}

void carry() {
    read_file();
    const auto& g = gun::now();
    const auto& player = ready::now();
    const float now = now_s();
    static Step frame_step; const float frame_gap = frame_step.gap();   // RE8-320: the step in whole precision
    const float dt = g_last < 0.0f ? 0.0f : std::clamp(frame_gap, 0.0f, 0.1f);
    g_last = now;
    const bool rg = bridge::flag(bridge::S_R_GRIP), lt = !spare::beside() && bridge::flag(bridge::S_L_TRIGGER);
    const bool pressed = rg && !g_rg_was;
    g_rg_was = rg;
    leftgrip::find_hand_iks();
    MO* ik = leftgrip::ik_right();
    MO* target = ik != nullptr && is_managed(ik) ? field_obj(ik, "Target") : nullptr;
    // RG is the game's AIM (the VR layer hands it over as the left trigger; on the F2 the scope comes up and the view
    // moves forward). While RG is the bolt's (LG on the front + LT on a bolt gun, or the hand already off the grip) the
    // script does not hand it over: the bridge's S_BLOCK_AIM, read by re8_vr.lua one frame later.
    const bool armed = g.kind != nullptr && g.kind->bolt && g.transform != nullptr && !puppet::on() && lt && leftgrip::docked() == leftgrip::Part::GRIP;
    bridge::write(bridge::S_BLOCK_AIM, armed || g_phase != Phase::OFF ? 1.0f : 0.0f);

    if (g_phase != Phase::OFF) {
        const bool same_gun = g.transform != nullptr && g.transform == g_tf && g.generation == g_generation;
        if (!same_gun) { finish("the gun changed or went away", false); return; }
        if (!player.hands_are_players || target == nullptr || puppet::on()) { finish("the hands are not the player's", true); return; }
    }
    // the right hand's target as the VR layer left it (a target still holding what this file asked last frame was not
    // written since: the last one known stands)
    Pose vr{};
    const bool have_vr = tf_pose(target, vr);
    if (have_vr && !(g_asked_ok && length(vr.p - g_asked.p) < SAME_M)) g_vr_right = vr;

    if (g_phase == Phase::OFF) {
        if (!pressed || g.kind == nullptr || !g.kind->bolt || g.transform == nullptr) return;
        const bool front = leftgrip::docked() == leftgrip::Part::GRIP;
        if (!player.hands_are_players || puppet::on() || !have_vr || !front || !lt || !reload::mag_seated() || partmove::by_someone()) {
            say(!front ? "RG pressed, but the left hand does not hold the front (LG): nothing" : !lt ? "RG pressed with LG on the front, but LT is not held: nothing"
                : "RG pressed, but the hands are not free for it (the magazine is out, the bolt is held, or the hands are not the player's): nothing");
            return;
        }
        if (!take(g, player, g_vr_right)) return;
    }
    ++g_frames;
    {   // the proof's number: where the gun stands now against where it was carried last frame
        Pose stands{};
        if (g_frames > 1 && tf_pose(g.transform, stands)) { g_taken_back = length(stands.p - g_gun.p); g_taken_back_max = std::max(g_taken_back_max, g_taken_back); }
    }
    g_pull_max = std::max(g_pull_max, partmove::pulled());
    const bool front = leftgrip::docked() == leftgrip::Part::GRIP;
    if (g_phase == Phase::ON || g_phase == Phase::BACK) {
        {
            Pose left_room{};
            if (room_now(g_room, left_room)) g_gun_room = blend(g_gun_room, mul(left_room, g_gun_in_left), 1.0f - std::exp(-dt / FOLLOW_S));
            g_gun = mul(g_room, g_gun_room);
        }
        if (g_phase == Phase::ON) {
            g_k = std::min(1.0f, g_k + dt / GLIDE_S);
            if (!front) start_handover(DROP_S, "LG let go");
            else if (!rg) { g_phase = Phase::BACK; say("RG let go: the right hand goes back to the grip"); }
            else if (!lt && g_k >= 1.0f && partmove::pulled() < NO_RACK_P) { g_phase = Phase::BACK; say("LT let go with the bolt at home: the right hand goes back to the grip"); }
        } else {
            g_k = std::max(0.0f, g_k - dt / GLIDE_S);
            if (!front) start_handover(DROP_S, "LG let go");
            else if (g_k <= 0.0f) start_handover(HANDOVER_S, "the hand is on the grip");
        }
    } else {   // HANDOVER
        const float t = (now - g_ho_t0) / std::max(g_ho_len, 1e-3f);
        if (t >= 1.0f) { finish("handed over", true); return; }
        Pose left_room{};
        room_now(g_room, left_room);   // (not read: the room of the last frame stands)
        g_gun = blend(mul(g_room, g_ho_from_room), mul(g_vr_right, g_gun_in_right), smooth(t));
    }
    if (!jointwriter::carry_gun_now(g.transform, g_gun.p, g_gun.q)) finish("the gun's transform could not be written", false);
}

void hand() {
    if (g_phase == Phase::OFF) return;
    MO* ik = leftgrip::ik_right();
    if (ik == nullptr) return;
    const Pose out = blend(mul(g_gun, g_right_in_gun), bolt_hand(), smooth(g_k));
    jointwriter::ask_hand_target(jointwriter::Owner::BoltRight, ik, out.p, out.q);
    g_asked = out;
    g_asked_ok = true;
}

std::string state_json() {
    char text[200];
    const char* phase = g_phase == Phase::OFF ? "off" : g_phase == Phase::ON ? "on" : g_phase == Phase::BACK ? "back" : "handover";
    Pose stands{};
    float off = -1.0f;   // after the flush: the gun as it stands against where it was carried (what is drawn)
    if (g_phase != Phase::OFF && tf_pose(g_tf, stands)) off = length(stands.p - g_gun.p);
    std::snprintf(text, sizeof text, ",\"boltright\":{\"phase\":\"%s\",\"k\":%.2f,\"drawn_off\":%.4f,\"taken_back\":%.4f,\"gun\":[%.4f,%.4f,%.4f]}",
                  phase, g_k, off, g_taken_back, g_gun.p.x, g_gun.p.y, g_gun.p.z);
    return text;
}

} // namespace vr8::boltright
