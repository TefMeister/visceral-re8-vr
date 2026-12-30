// sparefire.cpp -- see sparefire.h
#include "sparefire.h"

#include "ammo.h"
#include "bridge.h"
#include "dryclick.h"
#include "gate.h"
#include "gun.h"
#include "gunpick.h"
#include "jointwriter.h"
#include "ready.h"
#include "sides.h"
#include "spare.h"
#include "sparerule.h"
#include "switches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace vr8::sparefire {

namespace {
constexpr float TRIGGER_DOWN = 0.5f;
constexpr float CLIP_FPS = 60.0f, CLIP_FRAMES = 42.0f;     // the firing clip, both pistols [measured 2026-12-30, layer 0]
constexpr float GAP_MIN_S = 0.1f, GAP_MAX_S = 1.0f;        // the gun's own time between shots is believed inside these
constexpr float GAP_UNKNOWN_S = 0.3f;
constexpr float MUZZLE_OUT_M = 0.02f;                      // the line starts this far out of the muzzle, as re8_vr.lua's does
constexpr float RUMBLE = 1.0f;
constexpr int MAX_LINES = 60;
constexpr const char* SHOOT = "shoot(via.Ray, System.Boolean, System.Boolean, System.Boolean)";
constexpr const char* REQUEST = "requestMotion(app.WeaponCore.MotionID, System.Single)";

struct alignas(16) Ray { float from[4]; float dir[4]; };    // via.Ray: two via.vec3, 16 bytes each

sparerule::Trigger g_trigger;
unsigned g_generation = ~0u, g_shots = 0, g_dry = 0, g_failed = 0;
MO* g_muzzle = nullptr;
float g_shot_at = -1000.0f;
int g_stays_open = -1;             // the slide as this part asked for it last: 1 = back (empty), 0 = home, -1 = not asked yet
int g_lines = 0;

Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

// one of the game's own names for a gun's clip: an object kept in a static field, as the equip slots are
MO* motion_id(const char* name) {
    auto* td = API::get()->tdb()->find_type("app.WeaponCore.MotionID");
    auto* f = td != nullptr ? td->find_field(name) : nullptr;
    void* data = f != nullptr && f->is_static() ? f->get_data_raw(nullptr) : nullptr;
    MO* id = data != nullptr ? *(MO**)data : nullptr;
    return is_managed(id) ? id : nullptr;
}

// inside a request of the gate only
bool play(MO* core, const char* clip) {
    static API::Method* request = API::get()->tdb()->find_method("app.WeaponCore", REQUEST);
    MO* id = motion_id(clip);
    if (request == nullptr || id == nullptr || !is_managed(core)) {
        static bool told = false;
        if (!told) { told = true; LOGW("%s sparefire: the gun's own clip '%s' cannot be asked for (call %s, its name %s): the slide stands still", TAG, clip, request ? "yes" : "NO", id ? "yes" : "NO"); }
        return false;
    }
    request->call<void>(API::get()->get_vm_context(), core, (void*)id, 0.0f);
    return true;
}

void fire(MO* core, MO* muzzle, unsigned generation) {
    const auto& s = spare::now();
    if (!s.out || s.generation != generation || s.core != core || !is_managed(core)) return;   // gone since the pull
    Vec3 p{};
    Quat q{};
    if (muzzle == nullptr || !joint_position().value(muzzle, &p, sizeof p) || !joint_rotation().value(muzzle, &q, sizeof q) || !std::isfinite(p.x) || !std::isfinite(q.w)) {
        ++g_failed;
        LOGW("%s sparefire: no shot: the muzzle could not be read", TAG);
        return;
    }
    const Vec3 d = rotate(q, Vec3{0, 0, 1});
    Ray ray{{p.x + d.x * MUZZLE_OUT_M, p.y + d.y * MUZZLE_OUT_M, p.z + d.z * MUZZLE_OUT_M, 1.0f}, {d.x, d.y, d.z, 1.0f}};
    const int before = ammo::loaded_in(core);
    MO* bullet = nullptr;
    const bool shot = gunpick::call(core, SHOOT, {(void*)&ray, (void*)0, (void*)0, (void*)0}, &bullet);
    if (!shot) { ++g_failed; LOGW("%s sparefire: the game refused the shot", TAG); return; }
    gunpick::call(core, "shootEnd", {});
    const int after = ammo::loaded_in(core);
    play(core, after > 0 ? "Attack" : "LastShoot");
    g_stays_open = after > 0 ? 0 : 1;
    g_shot_at = now_s();
    ++g_shots;
    bridge::pulse(sides::LEFT.hand, RUMBLE);
    if (g_lines++ < MAX_LINES)
        LOGI("%s sparefire: the %s fires in the left hand (shot %u): %d -> %d rounds%s", TAG, gunpick::name_of_item(s.item), g_shots, before, after, bullet != nullptr ? "" : ", NO BULLET CAME");
}
} // namespace

void frame() {
    const auto& s = spare::now();
    const bool on = s.out && !switches::off("sparefire");
    if (s.generation != g_generation) {
        g_generation = s.generation;
        g_muzzle = s.out ? jointwriter::joint_by_name(s.transform, L"Muzzle") : nullptr;
        if (s.out && g_muzzle == nullptr) g_muzzle = field_obj(s.core, "MuzzleJoint");
        g_stays_open = -1;
        g_shot_at = -1000.0f;
    }
    const auto& player = ready::now();
    const bool worked = sides::flipped();   // the right hand is empty: what holds a shot back there holds it back here
    const bool can = on && player.hands_are_players && !player.screen_open && bridge::live() && !bridge::flag(bridge::S_CUTSCENE) && !bridge::flag(bridge::S_LEFT_ASLEEP) &&
                     !(worked && bridge::flag(bridge::S_BLOCK_FIRE));
    const bool held = bridge::read(sides::LEFT.trigger) > TRIGGER_DOWN;
    const int rounds = on ? ammo::loaded_in(s.core) : 0;
    float gap = GAP_UNKNOWN_S;
    if (on) {
        if (const auto* own = (const float*)field_data(s.core, "ShootableTime"); own != nullptr && std::isfinite(*own) && *own > 0.0f) gap = std::clamp(*own, GAP_MIN_S, GAP_MAX_S);
    }
    const auto says = g_trigger.step(held, can, rounds, now_s(), gap);
    MO* core = s.core;
    if (says == sparerule::Trigger::Says::SHOT) {
        MO* muzzle = g_muzzle;
        const unsigned generation = s.generation;
        gate::ask(gate::Kind::SpareShot, [core, muzzle, generation]() { fire(core, muzzle, generation); });
        return;
    }
    if (says == sparerule::Trigger::Says::EMPTY) {
        ++g_dry;
        if (!worked) dryclick::click_for_spare();   // (worked on: dryclick.cpp hears this pull itself)
    }
    // the slide of a gun with no rounds stays back; it comes home with the first ones. Not over the clip of a shot
    float f = 0.0f;
    if (on && rounds >= 0 && !shot(f) && g_stays_open != (rounds == 0 ? 1 : 0)) {
        const bool open = rounds == 0;
        g_stays_open = open ? 1 : 0;
        gate::ask(gate::Kind::SpareShot, [core, open]() { if (spare::now().out && spare::now().core == core) play(core, open ? "EmptyIdle" : "Idle"); });
    }
}

bool shot(float& frame) {
    const float f = (now_s() - g_shot_at) * CLIP_FPS;
    if (!spare::now().out || f < 0.0f || f > CLIP_FRAMES) return false;
    frame = f;
    return true;
}

std::string state_json() {
    char t[160];
    std::snprintf(t, sizeof t, ",\"sparefire\":{\"shots\":%u,\"dry\":%u,\"failed\":%u,\"open\":%d,\"rounds\":%d}", g_shots, g_dry, g_failed, g_stays_open,
                  spare::now().out ? ammo::loaded_in(spare::now().core) : -1);
    return t;
}

} // namespace vr8::sparefire
