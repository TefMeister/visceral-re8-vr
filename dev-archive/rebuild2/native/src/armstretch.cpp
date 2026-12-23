// armstretch.cpp -- see armstretch.h
#include "armstretch.h"

#include "base.h"
#include "bodyposer.h"
#include "bridge.h"
#include "jointwriter.h"
#include "leftgrip.h"
#include "ready.h"
#include "switches.h"

#include <cmath>

namespace vr8::armstretch {

namespace {
// ---- the named numbers (b178 settings.h, 2026-11-08) ---------------------------------------------------------------
constexpr float FROM = 1.0f;        // the target this many arm lengths from the shoulder starts the stretch
constexpr float MAX = 1.8f;         // the longest an arm may grow (1.8 = 80 % longer); past it the hand falls short again
constexpr float EASE = 0.35f;       // per frame: the stretch eases toward what is needed (in, and back out)
constexpr float MIN_ARM_M = 0.05f;  // an arm shorter than this was not read right: no stretch
constexpr float FAR_IGNORE = 3.0f;  // a target further than this many arm lengths is a jump (a load, a teleport): no stretch
                                    // (seen 2026-12-06 at a save's load: the target 29 m away for one frame)
constexpr float LOG_EVERY_S = 5.0f;
constexpr int MAXJ = 8;             // the joints from the elbow down to the hand (the forearm, its twist joints, the hand)

Call& joint_parent() { static Call c("via.Joint", "get_Parent", 0); return c; }
Call& joint_local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }

struct Arm {
    const wchar_t* upper_name;
    const wchar_t* hand_name;
    bool left;
    MO* upper = nullptr;            // the shoulder end of the arm
    MO* chain[MAXJ] = {};           // the hand and its parents up to (not including) the upper arm
    int n = 0;
    bool looked = false;
    Vec3 rest[MAXJ] = {};           // each joint's own place on its parent's bone, as the game last had it
    Vec3 pre[MAXJ] = {};            // what we asked BEFORE the solve last (the body's own lengths, bodyposer.h)
    Vec3 wrote[MAXJ] = {};          // what we asked last (a game that leaves the joint alone must not make the stretch grow)
    bool have_rest[MAXJ] = {};
    float body[MAXJ] = {1, 1, 1, 1, 1, 1, 1, 1};   // each joint's bone made longer or shorter by the Body tab (1 = the game's)
    float k = 1.0f;                 // the stretch now (1 = the game's own arm)
    float logged_at = -100.0f;
    bool stretching = false;
};
Arm g_arm[2] = {{L"L_UpperArm", L"L_Hand", true}, {L"R_UpperArm", L"R_Hand", false}};
unsigned g_generation = ~0u;

void find_chain(Arm& a, MO* tf) {
    a.looked = true;
    a.n = 0;
    a.upper = jointwriter::joint_by_name(tf, a.upper_name);
    MO* j = jointwriter::joint_by_name(tf, a.hand_name);
    while (j != nullptr && a.upper != nullptr && j != a.upper && a.n < MAXJ) {
        a.chain[a.n] = j;
        a.have_rest[a.n] = false;
        ++a.n;
        j = joint_parent().ptr(j);
    }
    if (j != a.upper || a.n == 0) {
        LOGW("%s armstretch: the %s hand's parents do not reach its upper arm within %d joints: no rubber arm", TAG, a.left ? "left" : "right", MAXJ);
        a.n = 0;
        return;
    }
    LOGI("%s armstretch: the %s arm's %d joints from the elbow to the hand found", TAG, a.left ? "left" : "right", a.n);
}

// how long the arm must be made for its hand's target (1 = it reaches). d: the target from the shoulder, metres
float wanted(const Arm& a, float arm, Vec3& shoulder, float& d) {
    Vec3 target{};
    MO* ik = a.left ? leftgrip::ik_left() : leftgrip::ik_right();
    const bool have_target = ik != nullptr && (jointwriter::asked_hand_target(ik, target) ||
                                               (field_obj(ik, "Target") != nullptr && tf_position().value(field_obj(ik, "Target"), &target, sizeof target)));
    if (arm <= MIN_ARM_M || !have_target || !joint_position().value(a.upper, &shoulder, sizeof shoulder) || !std::isfinite(target.x)) return 1.0f;
    d = length(target - shoulder);
    return d > arm * FROM && d < arm * FAR_IGNORE ? std::fmin(MAX, d / arm) : 1.0f;
}

void ask(Arm& a, float k) {
    for (int i = 0; i < a.n; ++i) {
        if (!a.have_rest[i]) continue;
        const float f = k * a.body[i];
        const Vec3 p{a.rest[i].x * f, a.rest[i].y * f, a.rest[i].z * f};
        jointwriter::ask_local_position(jointwriter::Owner::ArmStretch, a.chain[i], p);
        a.wrote[i] = p;
    }
}

void one(Arm& a, MO* tf, bool allowed, bool body_on) {
    if (!a.looked) find_chain(a, tf);
    if (a.n == 0) return;
    // the rest: what the game has there now, unless it is still what we asked (then the game left it alone: keep ours)
    float arm = 0.0f;
    for (int i = 0; i < a.n; ++i) {
        Vec3 p{};
        if (!joint_local_position().value(a.chain[i], &p, sizeof p) || !std::isfinite(p.x)) return;
        const bool ours = a.have_rest[i] && (length(p - a.wrote[i]) < 1e-5f || length(p - a.pre[i]) < 1e-5f);
        if (!ours) { a.rest[i] = p; a.have_rest[i] = true; }
        // 2026-12-11 (RE8-112): the body's own bone lengths: the joint under the upper arm carries the upper arm's length,
        // every joint below it the forearm's. Written BEFORE the arm is solved (the solve then works with them); the
        // stretch below is on top of them. While the hands are not the player's the game's own lengths stand.
        const float was = a.body[i];
        a.body[i] = body_on ? bodyposer::bone_factor(a.left, i == a.n - 1 ? 0 : 1) : 1.0f;
        if (a.body[i] != 1.0f || was != 1.0f) {
            a.pre[i] = Vec3{a.rest[i].x * a.body[i], a.rest[i].y * a.body[i], a.rest[i].z * a.body[i]};
            jointwriter::ask_bone_place(jointwriter::Owner::ArmStretch, a.chain[i], a.pre[i], a.left ? leftgrip::ik_left() : leftgrip::ik_right());
        }
        arm += length(a.rest[i]) * a.body[i];
    }
    float want = 1.0f;
    if (allowed) {
        Vec3 shoulder{};
        float d = 0.0f;
        want = wanted(a, arm, shoulder, d);
        if (want > 1.0f && now_s() - a.logged_at > LOG_EVERY_S) {   // what it measures, every 5 s while it stretches
            a.logged_at = now_s();
            LOGI("%s armstretch: the %s hand's target is %.3f m from the shoulder, the arm %.3f m: x%.2f (now x%.2f)", TAG,
                 a.left ? "left" : "right", d, arm, want, a.k);
        }
    }
    a.k += (want - a.k) * EASE;
    if (std::fabs(a.k - 1.0f) < 0.002f && want == 1.0f) {
        if (a.k != 1.0f) { a.k = 1.0f; ask(a, 1.0f); }   // the last step back to the game's own length
        a.stretching = false;
        return;
    }
    if (want > 1.0f && !a.stretching) LOGI("%s armstretch: the %s hand is past the arm's reach: the arm stretches (x%.2f)", TAG, a.left ? "left" : "right", want);
    a.stretching = want > 1.0f;
    ask(a, a.k);
}
} // namespace

Vec3 shift(bool left, const Vec3& hand) {
    Arm& a = g_arm[left ? 0 : 1];
    const auto& player = ready::now();
    if (switches::off("armstretch") || player.generation != g_generation || !player.hands_are_players || a.n == 0 ||
        bridge::flag(left ? bridge::S_LEFT_ASLEEP : bridge::S_RIGHT_ASLEEP)) return {};
    float arm = 0.0f;
    for (int i = 0; i < a.n; ++i) { if (!a.have_rest[i]) return {}; arm += length(a.rest[i]) * a.body[i]; }
    Vec3 shoulder{}, elbow{};
    float d = 0.0f;
    const float want = wanted(a, arm, shoulder, d);
    const float k = a.k + (want - a.k) * EASE;   // as one() will make it at the end of this frame
    if ((k < 1.002f && a.k == 1.0f) || !joint_position().value(a.upper, &shoulder, sizeof shoulder)) return {};
    // the length the arm has as it is read now: the game's own, or still last frame's stretch if the game left it alone
    const float bone = length(a.rest[a.n - 1]) * a.body[a.n - 1];
    if (!joint_local_position().value(a.chain[a.n - 1], &elbow, sizeof elbow) || !(length(elbow) > 0.01f) || !(bone > 0.01f)) return {};
    const float f = k * bone / length(elbow) - 1.0f;
    const Vec3 v = hand - shoulder;
    return std::isfinite(f) && std::fabs(f) < MAX ? Vec3{v.x * f, v.y * f, v.z * f} : Vec3{};
}

void pose() {
    const auto& player = ready::now();
    if (player.generation != g_generation) {   // a new player object: everything from nothing (rule 7)
        g_generation = player.generation;
        for (auto& a : g_arm) { a.looked = false; a.n = 0; a.k = 1.0f; a.stretching = false; }
    }
    if (player.transform == nullptr) return;
    leftgrip::find_hand_iks();
    one(g_arm[0], player.transform, player.hands_are_players && !bridge::flag(bridge::S_LEFT_ASLEEP), player.hands_are_players);
    one(g_arm[1], player.transform, player.hands_are_players && !bridge::flag(bridge::S_RIGHT_ASLEEP), player.hands_are_players);
}

} // namespace vr8::armstretch
