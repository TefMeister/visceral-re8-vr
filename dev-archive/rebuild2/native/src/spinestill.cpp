// spinestill.cpp -- see spinestill.h
#include "spinestill.h"

#include "base.h"
#include "bodyturn.h"
#include "bridge.h"
#include "jointwriter.h"
#include "ready.h"
#include "spinemath.h"
#include "switches.h"

namespace vr8::spinestill {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float SMALL_RAD = 0.003f;         // under this (about 0.2 degrees) nothing is asked

MO* g_lower = nullptr;                      // Spine_0: turned toward the view
MO* g_upper = nullptr;                      // Spine_1: turned back by the same amount
bool g_looked = false, g_missing_told = false;
bool g_script_told = false;                 // the last answer of the bridge's S_SPINE_SCRIPT that was logged
unsigned g_generation = 0;

// 2026-12-31: what each bone held and what we made of it. The motion writes the turns anew every frame, but a frame may be drawn twice, and
// nothing says it writes the upper bone's PLACE: what still stands as we left it is not the motion's, its old value is
struct Kept { posemath::Pose base, out; bool ours = false; };
Kept g_low, g_up;
float g_angle = 0.0f;                       // taken out this frame, radians (the state file)
constexpr float SAME_TURN = 0.9999999f, SAME_PLACE_M = 1.0e-6f;

Call& local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& turn_of() { static Call c("via.Transform", "get_Rotation", 0); return c; }
bool same_turn(const Quat& a, const Quat& b) { return std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) > SAME_TURN; }
bool same_place(const Vec3& a, const Vec3& b) { return std::fabs(a.x - b.x) + std::fabs(a.y - b.y) + std::fabs(a.z - b.z) < SAME_PLACE_M; }

bool read(MO* joint, const Kept& k, posemath::Pose& out) {
    if (!jointwriter::read_local_rotation(joint, out.q) || !local_position().value(joint, &out.p, sizeof out.p) || !posemath::finite(out)) return false;
    if (k.ours && same_turn(out.q, k.out.q)) out.q = k.base.q;
    if (k.ours && same_place(out.p, k.out.p)) out.p = k.base.p;
    return true;
}
// standing down: a place or turn of ours that nobody wrote over goes back once
void give_back() {
    g_angle = 0.0f;
    if (!g_low.ours || g_lower == nullptr || g_upper == nullptr) return;
    posemath::Pose low, up;
    if (read(g_lower, g_low, low) && read(g_upper, g_up, up)) {
        jointwriter::ask_local_rotation(jointwriter::Owner::SpineStill, g_lower, low.q);
        jointwriter::ask_joint_local(jointwriter::Owner::SpineStill, g_upper, up.p, up.q);
    }
    g_low = g_up = Kept{};
}
} // namespace

void pose() {
    const auto& player = ready::now();
    if (player.generation != g_generation) {
        g_generation = player.generation;
        g_lower = g_upper = nullptr;
        g_looked = false;
        g_low = g_up = Kept{};
    }
    if (player.transform == nullptr) return;
    // bodyplace.json "spine": 1 = here; 0 = off; 2 = the script's try of 2026-11-29 (it carried the arms, RE8-101)
    const bool script_has_it = bridge::flag(bridge::S_SPINE_SCRIPT);
    if (script_has_it != g_script_told) {
        g_script_told = script_has_it;
        LOGI("%s spine: %s", TAG, script_has_it ? "stands down (bodyplace.json \"spine\"): the stomach turns with the head"
                                               : "the stomach is held still, the bone above it stays where it is in the world");
    }
    float off = bodyturn::head_off();
    if (bridge::flag(bridge::S_FLY)) {          // the app's fly camera (RE8-108): the game turns the stomach after THAT one; the head's own angle stands still
        Quat cam{}, body{};
        MO* camera = ready::camera_transform();
        off = camera != nullptr && turn_of().value(camera, &cam, sizeof cam) && turn_of().value(player.transform, &body, sizeof body) && std::isfinite(cam.w) && std::isfinite(body.w)
                  ? spinemath::wrap(spinemath::yaw_of(cam, true) - spinemath::yaw_of(body, false)) : 0.0f;
    }
    if (script_has_it || bridge::flag(bridge::S_CUTSCENE) || switches::off("spinestill") || std::fabs(off) < SMALL_RAD) { give_back(); return; }
    if (!g_looked) {
        g_looked = true;
        g_lower = jointwriter::joint_by_name(player.transform, L"Spine_0");
        g_upper = jointwriter::joint_by_name(player.transform, L"Spine_1");
        if ((g_lower == nullptr || g_upper == nullptr) && !g_missing_told) {
            g_missing_told = true;
            LOGW("%s spine: Spine_0 or Spine_1 was not found; the spine is left to the game", TAG);
        }
    }
    if (g_lower == nullptr || g_upper == nullptr) return;
    posemath::Pose low, up;
    if (!read(g_lower, g_low, low) || !read(g_upper, g_up, up)) return;
    g_angle = spinemath::game_share(low.q, off);
    const auto still = spinemath::still(low.q, up, g_angle);
    g_low = {low, {low.p, still.lower}, true};
    g_up = {up, still.upper, true};
    jointwriter::ask_local_rotation(jointwriter::Owner::SpineStill, g_lower, still.lower);
    jointwriter::ask_joint_local(jointwriter::Owner::SpineStill, g_upper, still.upper.p, still.upper.q);
}

std::string state_json() {
    char t[60];
    std::snprintf(t, sizeof t, ",\"spinestill\":{\"deg\":%.2f}", g_angle * 180.0f / 3.14159265f);
    return t;
}

} // namespace vr8::spinestill
