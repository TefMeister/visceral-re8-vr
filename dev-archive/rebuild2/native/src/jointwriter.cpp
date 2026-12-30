// jointwriter.cpp -- see jointwriter.h
#include "jointwriter.h"

#include "gunpick.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace vr8::jointwriter {

namespace {
constexpr float REPORT_EVERY_S = 60.0f;      // one line a minute: how many joints were written, how many refused

enum class What : int { LocalRotation, JointWorld, JointLocal, JointScale, Transform, LocalPosition, ItemTurn };
struct Ask {
    Owner owner;
    What what;
    MO* target;
    Vec3 position;
    Quat rotation;
    Vec3 scale;
};
std::vector<Ask> g_asks;
struct HandAsk {
    Owner owner;
    MO* ik;
    Vec3 position;
    Quat rotation;
};
std::vector<HandAsk> g_hand_asks;
struct BoneAsk { Owner owner; MO* joint; Vec3 position; MO* ik; };
std::vector<BoneAsk> g_bone_asks;
std::set<MO*> g_solve_pending;     // arms whose target was moved at once this frame (move_hand_target_now)
unsigned long long g_written = 0, g_refused = 0;
struct Watch { int asks = 0, wrote = 0; Vec3 asked{}, before{}, after{}; } g_watch, g_watch_last;   // the magazine's writes last flush (state_json)
float g_last_report = 0.0f;

Call& set_local_rotation() { static Call c("via.Joint", "set_LocalRotation", 1); return c; }
Call& get_local_rotation() { static Call c("via.Joint", "get_LocalRotation", 0); return c; }
Call& get_joint_by_name() { static Call c("via.Transform", "getJointByName", 1); return c; }
Call& joint_set_position() { static Call c("via.Joint", "set_Position", 1); return c; }
Call& joint_set_rotation() { static Call c("via.Joint", "set_Rotation", 1); return c; }
Call& joint_set_local_position() { static Call c("via.Joint", "set_LocalPosition", 1); return c; }
Call& joint_set_local_scale() { static Call c("via.Joint", "set_LocalScale", 1); return c; }
Call& target_set_position() { static Call c("via.Transform", "set_Position", 1); return c; }
Call& target_set_rotation() { static Call c("via.Transform", "set_Rotation", 1); return c; }
Call& transform_set_local_scale() { static Call c("via.Transform", "set_LocalScale", 1); return c; }
Call& transform_set_local_position() { static Call c("via.Transform", "set_LocalPosition", 1); return c; }
Call& transform_set_local_rotation() { static Call c("via.Transform", "set_LocalRotation", 1); return c; }
MO* g_carried = nullptr;           // the gun carried this frame (carry_gun_now): written again at the end of flush()
Vec3 g_carried_p{};
Quat g_carried_q{0, 0, 0, 1};
Call& ik_calc() { static Call c("app.AnimIK2Bone", "calc", 0); return c; }

bool finite3(const Vec3& v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
bool finite4(const Quat& q) { return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) && std::isfinite(q.w); }

bool write(const Ask& ask) {
    switch (ask.what) {
    case What::LocalRotation: return set_local_rotation().set_value(ask.target, &ask.rotation);
    case What::JointWorld: return joint_set_position().set_value(ask.target, &ask.position) && joint_set_rotation().set_value(ask.target, &ask.rotation);
    case What::JointLocal: return joint_set_local_position().set_value(ask.target, &ask.position) && set_local_rotation().set_value(ask.target, &ask.rotation);
    case What::JointScale: return joint_set_local_scale().set_value(ask.target, &ask.scale);
    case What::LocalPosition: return joint_set_local_position().set_value(ask.target, &ask.position);
    case What::ItemTurn: return transform_set_local_rotation().set_value(ask.target, &ask.rotation);
    case What::Transform:
        return target_set_position().set_value(ask.target, &ask.position) && target_set_rotation().set_value(ask.target, &ask.rotation) &&
               transform_set_local_scale().set_value(ask.target, &ask.scale);
    }
    return false;
}
} // namespace

const char* owner_name(Owner owner) {
    switch (owner) {
    case Owner::FingersRest: return "fingers-rest";
    case Owner::HandPose: return "hand-pose";
    case Owner::CarryArms: return "carry-arms";
    case Owner::SleepHands: return "sleep-hands";
    case Owner::SpineStill: return "spine-still";
    case Owner::DoorLeaf: return "door-leaf";
    case Owner::PartMove: return "part-move";
    case Owner::BoltRight: return "bolt-right";
    case Owner::Breech: return "breech";
    case Owner::Reload: return "reload";
    case Owner::LeftGrip: return "left-grip";
    case Owner::Puppet: return "puppet";
    case Owner::Wall: return "wall";
    case Owner::Pool: return "pool";
    case Owner::HeldItem: return "held-item";
    case Owner::Kick: return "kick";
    case Owner::BodyPoser: return "body-poser";
    case Owner::ArmStretch: return "arm-stretch";
    default: return "?";
    }
}

namespace {
struct ExtraKept { Quat base, out; };
std::map<MO*, Quat> g_extra;               // this frame's extra turns
std::map<MO*, ExtraKept> g_extra_kept;     // joints nobody else asked for: what they held, what we wrote
Quat qmul_(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
bool same_turn(Quat a, Quat b) { return std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) > 0.999999f; }
} // namespace

void ask_extra_turn(MO* joint, const Quat& extra) {
    if (joint == nullptr || !finite4(extra)) return;
    g_extra.emplace(joint, extra);
}

void ask_local_rotation(Owner owner, MO* joint, const Quat& rotation) {
    if (joint == nullptr || !finite4(rotation)) return;
    g_asks.push_back({owner, What::LocalRotation, joint, {}, rotation, {}});
}

void ask_joint_world(Owner owner, MO* joint, const Vec3& position, const Quat& rotation) {
    if (joint == nullptr || !finite3(position) || !finite4(rotation)) return;
    g_asks.push_back({owner, What::JointWorld, joint, position, rotation, {}});
}

void ask_joint_local(Owner owner, MO* joint, const Vec3& position, const Quat& rotation) {
    if (joint == nullptr || !finite3(position) || !finite4(rotation)) return;
    g_asks.push_back({owner, What::JointLocal, joint, position, rotation, {}});
}

void ask_joint_scale(Owner owner, MO* joint, const Vec3& scale) {
    if (joint == nullptr || !finite3(scale)) return;
    g_asks.push_back({owner, What::JointScale, joint, {}, {0, 0, 0, 1}, scale});
}

void ask_local_position(Owner owner, MO* joint, const Vec3& position) {
    if (joint == nullptr || !finite3(position)) return;
    g_asks.push_back({owner, What::LocalPosition, joint, position, {0, 0, 0, 1}, {}});
}

void ask_bone_place(Owner owner, MO* joint, const Vec3& local_position, MO* ik) {
    if (joint == nullptr || !finite3(local_position)) return;
    g_bone_asks.push_back({owner, joint, local_position, ik});
}

bool move_hand_target_now(MO* ik, const Vec3& position, const Quat& rotation) {
    if (ik == nullptr || !is_managed(ik) || !finite3(position) || !finite4(rotation)) return false;
    MO* target = field_obj(ik, "Target");
    if (target == nullptr) return false;
    if (!target_set_position().set_value(target, &position) || !target_set_rotation().set_value(target, &rotation)) return false;
    g_solve_pending.insert(ik);
    ++g_written;
    return true;
}

bool joint_local_now(MO* joint, const Vec3& position, const Quat& rotation) {
    if (joint == nullptr || !is_managed(joint) || !finite3(position) || !finite4(rotation)) return false;
    if (!joint_set_local_position().set_value(joint, &position) || !set_local_rotation().set_value(joint, &rotation)) return false;
    ++g_written;
    return true;
}

bool asked_hand_target(MO* ik, Vec3& position) {
    const HandAsk* first = nullptr;
    for (const auto& a : g_hand_asks)
        if (a.ik == ik && (first == nullptr || (int)a.owner < (int)first->owner)) first = &a;
    if (first == nullptr) return false;
    position = first->position;
    return true;
}

void ask_transform(Owner owner, MO* transform, const Vec3& position, const Quat& rotation, const Vec3& scale) {
    if (transform == nullptr || !finite3(position) || !finite4(rotation) || !finite3(scale)) return;
    g_asks.push_back({owner, What::Transform, transform, position, rotation, scale});
}

void ask_item_turn(Owner owner, MO* transform, const Quat& local_rotation) {
    if (transform == nullptr || !finite4(local_rotation)) return;
    g_asks.push_back({owner, What::ItemTurn, transform, {}, local_rotation, {}});
}

bool place_own_object_now(MO* transform, const Vec3& position, const Quat& rotation, const Vec3& scale) {
    if (transform == nullptr || !is_managed(transform) || !finite3(position) || !finite4(rotation) || !finite3(scale)) return false;
    if (!write(Ask{Owner::Pool, What::Transform, transform, position, rotation, scale})) return false;
    ++g_written;
    return true;
}

bool carry_gun_now(MO* gun_transform, const Vec3& position, const Quat& rotation) {
    if (gun_transform == nullptr || !is_managed(gun_transform) || !finite3(position) || !finite4(rotation)) return false;
    if (!target_set_position().set_value(gun_transform, &position) || !target_set_rotation().set_value(gun_transform, &rotation)) return false;
    g_carried = gun_transform;
    g_carried_p = position;
    g_carried_q = rotation;
    ++g_written;
    return true;
}
bool put_gun_back_now(MO* gun_transform, const Vec3& local_position, const Quat& local_rotation) {
    g_carried = nullptr;
    return mount_item_now(gun_transform, local_position, local_rotation);
}
bool mount_item_now(MO* transform, const Vec3& local_position, const Quat& local_rotation) {
    if (transform == nullptr || !is_managed(transform) || !finite3(local_position) || !finite4(local_rotation)) return false;
    return transform_set_local_position().set_value(transform, &local_position) && transform_set_local_rotation().set_value(transform, &local_rotation);
}
bool read_local_rotation(MO* joint, Quat& out) {
    if (!get_local_rotation().value(joint, &out, sizeof out)) return false;
    return std::isfinite(out.x) && std::isfinite(out.y) && std::isfinite(out.z) && std::isfinite(out.w);
}

MO* joint_by_name(MO* transform, const wchar_t* name) {
    auto* text = managed_string(name);
    if (transform == nullptr || text == nullptr) return nullptr;
    return get_joint_by_name().ptr(transform, {(void*)text});
}

void ask_hand_target(Owner owner, MO* ik, const Vec3& position, const Quat& rotation) {
    if (ik == nullptr || !std::isfinite(position.x) || !std::isfinite(rotation.w)) return;
    g_hand_asks.push_back({owner, ik, position, rotation});
}

void flush() {
    // the bones' lengths before anything is solved (2026-12-11, ask_bone_place)
    std::set<MO*> solve_again = g_solve_pending;
    g_solve_pending.clear();
    {
        std::stable_sort(g_bone_asks.begin(), g_bone_asks.end(),
                         [](const BoneAsk& a, const BoneAsk& b) { return (int)a.owner < (int)b.owner; });
        std::set<MO*> placed;
        for (const auto& ask : g_bone_asks) {
            if (!placed.insert(ask.joint).second) { ++g_refused; continue; }
            if (!joint_set_local_position().set_value(ask.joint, &ask.position)) continue;
            ++g_written;
            if (ask.ik != nullptr && is_managed(ask.ik)) solve_again.insert(ask.ik);
        }
        g_bone_asks.clear();
    }
    // the hand IKs first (2026-12-01): target moved, the arm solved again
    {
        std::stable_sort(g_hand_asks.begin(), g_hand_asks.end(),
                         [](const HandAsk& a, const HandAsk& b) { return (int)a.owner < (int)b.owner; });
        std::set<MO*> done;
        for (const auto& ask : g_hand_asks) {
            if (!done.insert(ask.ik).second) { ++g_refused; continue; }
            if (!is_managed(ask.ik)) continue;
            MO* target = field_obj(ask.ik, "Target");
            if (target == nullptr) continue;
            if (target_set_position().set_value(target, &ask.position) && target_set_rotation().set_value(target, &ask.rotation)) {
                ik_calc().ptr(ask.ik);
                ++g_written;
                solve_again.erase(ask.ik);
            }
        }
        g_hand_asks.clear();
        for (MO* ik : solve_again) ik_calc().ptr(ik);   // an arm whose bones changed and whose target nobody moved
    }
    // 2026-12-22 (carry_gun_now): the arms are solved: the carried gun put where it was asked again, BEFORE its own joints
    // (the bolt) are written on it
    if (g_carried != nullptr && is_managed(g_carried)) {
        target_set_position().set_value(g_carried, &g_carried_p);
        target_set_rotation().set_value(g_carried, &g_carried_q);
    }
    g_carried = nullptr;
    std::stable_sort(g_asks.begin(), g_asks.end(),
                     [](const Ask& a, const Ask& b) { return (int)a.owner < (int)b.owner; });
    // one writer per joint: its turn / place is one thing, its scale another (the same owner asks both for a magazine), and
    // its place on the bone alone a third (armstretch, 2026-12-06)
    std::map<std::pair<MO*, int>, Owner> taken;
    static std::set<std::pair<int, int>> told;   // (first owner, refused owner): one log line per pair, ever
    for (const auto& ask : g_asks) {
        const int slot = ask.what == What::JointScale ? 1 : ask.what == What::LocalPosition ? 2 : 0;
        auto [it, fresh] = taken.emplace(std::make_pair(ask.target, slot), ask.owner);
        if (!fresh) {
            ++g_refused;
            if (told.insert({(int)it->second, (int)ask.owner}).second)
                LOGW("%s joint writer: %s asked for a joint %s already has this frame; refused", TAG,
                     owner_name(ask.owner), owner_name(it->second));
            continue;
        }
        if (ask.what == What::LocalRotation) {   // 2026-12-16: an extra turn rides on the one write (ask_extra_turn)
            if (auto ex = g_extra.find(ask.target); ex != g_extra.end()) {
                Ask with = ask;
                with.rotation = qmul_(ask.rotation, ex->second);
                if (write(with)) ++g_written;
                g_extra.erase(ex);
                g_extra_kept.erase(ask.target);
                continue;
            }
        }
        const bool watched = ask.owner == Owner::Reload && ask.what == What::JointWorld;
        static Call at("via.Joint", "get_Position", 0);
        if (watched) { ++g_watch.asks; g_watch.asked = ask.position; at.value(ask.target, &g_watch.before, sizeof(Vec3)); }
        const bool ok = write(ask);
        if (ok) ++g_written;
        if (watched) { g_watch.wrote += ok ? 1 : 0; at.value(ask.target, &g_watch.after, sizeof(Vec3)); }
    }
    g_watch_last = g_watch;
    g_watch = Watch{};
    g_asks.clear();
    // extra turns on joints nobody asked for: what the joint holds now x extra (not twice on a frame drawn twice)
    for (const auto& [joint, extra] : g_extra) {
        Quat held{};
        if (!read_local_rotation(joint, held)) continue;
        auto kept = g_extra_kept.find(joint);
        const Quat base = kept != g_extra_kept.end() && same_turn(held, kept->second.out) ? kept->second.base : held;
        const Quat out = qmul_(base, extra);
        if (set_local_rotation().set_value(joint, &out)) { ++g_written; g_extra_kept[joint] = {base, out}; }
    }
    // the extra stopped: a joint still holding what we wrote is put back once
    for (auto it = g_extra_kept.begin(); it != g_extra_kept.end();) {
        if (g_extra.count(it->first) != 0) { ++it; continue; }
        Quat held{};
        if (read_local_rotation(it->first, held) && same_turn(held, it->second.out)) set_local_rotation().set_value(it->first, &it->second.base);
        it = g_extra_kept.erase(it);
    }
    g_extra.clear();

    const float now = now_s();
    if (now - g_last_report >= REPORT_EVERY_S) {
        if (g_written != 0 || g_refused != 0)
            LOGI("%s joint writer: %llu written, %llu refused in the last minute", TAG, g_written, g_refused);
        g_written = g_refused = 0;
        g_last_report = now;
    }
}

std::string state_json() {
    const auto& w = g_watch_last;
    char b[260];
    std::snprintf(b, sizeof b, ",\"magwrite\":{\"asks\":%d,\"wrote\":%d,\"asked\":[%.3f,%.3f,%.3f],\"before\":[%.3f,%.3f,%.3f],\"after\":[%.3f,%.3f,%.3f]}", w.asks, w.wrote, w.asked.x, w.asked.y,
                  w.asked.z, w.before.x, w.before.y, w.before.z, w.after.x, w.after.y, w.after.z);
    return b;
}

bool place_gui_now(MO* gui_element, float x, float y) {
    float v[4] = {x, y, 0.0f, 0.0f};          // a via.vec3 by pointer
    return is_managed(gui_element) && gunpick::call(gui_element, "set_Position", {(void*)v});
}

} // namespace vr8::jointwriter
