// gunrounds.cpp -- see gunrounds.h
#include "gunrounds.h"

#include "ammo.h"
#include "armstretch.h"
#include "breechmath.h"
#include "breechset.h"
#include "gun.h"
#include "jointwriter.h"
#include "ready.h"

#include <cstdio>
#include <string>

namespace vr8::gunrounds {

using namespace posemath;

namespace {
constexpr float GONE = 0.0005f;          // "no size": a true zero makes a joint nothing can turn (the old build's HIDE_SCALE)
constexpr float FALL_S = 0.6f;           // a case falls this long, then it is gone (the old build's numbers, Tefa wearing them)
constexpr float FALL_G = 9.8f, FALL_SPIN_DEG_S = 540.0f;
constexpr float TIP_K = 0.8f;            // the finger's tip: the last bone carried on (fingermath TIP_K)
constexpr int FRONTS = 3, PARTS_MAX = 64, MAX_LINES = 40;

struct Round {
    MO* joint = nullptr;
    Pose rest{};
    enum class Ask { NONE, AT, SPENT, HIDE } ask = Ask::NONE, was = Ask::NONE;
    Pose at{};
    bool spent = false;
    float fall_t0 = -1.0f;
    Pose fall{};
    Vec3 push{};
    int part = -1;                       // the mesh part the game shows this chamber's round with, when its list has one per chamber
    bool part_on = false;                // switched on by us
};
Round g_round[MAX];
int g_n = 0;
MO* g_front[FRONTS]{};
Pose g_front_rest[FRONTS]{}, g_front_rel[FRONTS]{};
bool g_fronts = false;
unsigned g_gen = ~0u;
int g_cap = -1, g_loaded = -99, g_lines = 0;
std::string g_parts_were;

Call& base_position() { static Call c("via.Joint", "get_BaseLocalPosition", 0); return c; }
Call& base_rotation() { static Call c("via.Joint", "get_BaseLocalRotation", 0); return c; }
Call& local_position() { static Call c("via.Joint", "get_LocalPosition", 0); return c; }
Call& local_scale() { static Call c("via.Joint", "get_LocalScale", 0); return c; }
Call& world_position() { static Call c("via.Joint", "get_Position", 0); return c; }

} // namespace

bool rest_of(MO* j, Pose& out) {   // the skeleton's own rest, else the joint as it stands
    if (j == nullptr) return false;
    if (!base_position().value(j, &out.p, sizeof out.p) && !local_position().value(j, &out.p, sizeof out.p)) return false;
    if (!base_rotation().value(j, &out.q, sizeof out.q) && !jointwriter::read_local_rotation(j, out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}

namespace {
MO* mesh() { return gun::now().object != nullptr ? component(gun::now().object, "via.render.Mesh") : nullptr; }
void set_part(int part, bool on) { if (MO* m = part >= 0 ? mesh() : nullptr) dyn_ptr(m, "setPartsEnable", {(void*)(uintptr_t)part, (void*)(uintptr_t)(on ? 1 : 0)}); }
std::string parts_now() {
    std::string out;
    MO* m = mesh();
    for (int i = 0; m != nullptr && i < PARTS_MAX; ++i) { bool e = false; out += dyn_value(m, "getPartsEnable", &e, sizeof e, {(void*)(uintptr_t)i}) && e ? '1' : '0'; }
    while (!out.empty() && out.back() == '0') out.pop_back();
    return out;
}
std::string sizes_now() {
    std::string out;
    char b[16];
    for (int i = 0; i < g_n; ++i) { Vec3 s{}; std::snprintf(b, sizeof b, "%s%.2f", i ? " " : "", local_scale().value(g_round[i].joint, &s, sizeof s) ? s.x : -1.0f); out += b; }
    return out;
}

void look() {
    for (Round& r : g_round) r = Round{};
    g_n = 0;
    g_fronts = false;
    g_loaded = -99;
    const auto& g = gun::now();
    if (g.transform == nullptr || g.kind == nullptr || g.kind->breech == gun::Breech::NONE) return;
    const bool barrel = g.kind->breech == gun::Breech::BREAK;
    const wchar_t* const sets[] = {barrel ? L"Ammo%02d" : L"Bullet%02d", g_cap > 5 ? L"Seven_Bullet%02d" : L"Five_Bullet%02d"};
    const wchar_t* used = L"";
    for (const wchar_t* set : sets) {
        const int most = barrel ? 1 : g_cap > 5 ? 7 : 5;
        for (int i = 0; i < most; ++i) {
            wchar_t name[32];
            std::swprintf(name, 32, set, barrel ? 1 : i);
            Round r;
            r.joint = jointwriter::joint_by_name(g.transform, name);
            if (!rest_of(r.joint, r.rest)) break;
            r.was = Round::Ask::HIDE;        // put in its place once: the gun may have been put away with this one hidden
            g_round[g_n++] = r;
        }
        if (g_n > 0) { used = set; break; }
    }
    if (barrel && g_n > 0) {
        g_fronts = true;
        for (int i = 0; i < FRONTS; ++i) {
            wchar_t name[16];
            std::swprintf(name, 16, L"Ammo%02d", i + 2);
            g_front[i] = jointwriter::joint_by_name(g.transform, name);
            if (!rest_of(g_front[i], g_front_rest[i])) { g_fronts = false; break; }
            g_front_rel[i] = mul(inverse(g_round[0].rest), g_front_rest[i]);
        }
    }
    // the parts the game says vanish when the gun is empty: one per chamber = which part is which round (a guess, the log checks it)
    int listed = 0;
    if (g.core != nullptr) {
        const auto* on = (const bool*)field_data(g.core, "IsEnableVanishEmptyPartsDisp");
        MO* list = field_obj(g.core, "switchVanishEmptyPartsDisp");
        if (on != nullptr && *on && list != nullptr && dyn_value(list, "get_Count", &listed, sizeof listed) && listed == g_n)
            for (int i = 0; i < g_n; ++i) { int p = -1; if (dyn_value(list, "get_Item", &p, sizeof p, {(void*)(intptr_t)i}) && p >= 0 && p < PARTS_MAX) g_round[i].part = p; }
    }
    LOGI("%s gunrounds: the %s (holds %d): %d round joint(s) %ls%s; %d part(s) vanish when empty%s", TAG, g.kind->name, g_cap, g_n, g_n > 0 ? used : L"NOT FOUND: no round is drawn",
         barrel ? g_fronts ? ", the grenade's fronts ride along" : ", its fronts NOT found" : "", listed, g_n > 0 && g_round[0].part >= 0 ? ", taken as one per chamber" : "");
}

void put(int i, const Pose& w, bool spent) {
    using jointwriter::Owner;
    jointwriter::ask_joint_world(Owner::Breech, g_round[i].joint, w.p, w.q);
    jointwriter::ask_joint_scale(Owner::Breech, g_round[i].joint, {1, 1, 1});
    if (!g_fronts) return;
    for (int f = 0; f < FRONTS; ++f) {
        const Pose at = mul(w, g_front_rel[f]);
        const float s = spent ? GONE : 1.0f;
        jointwriter::ask_joint_world(Owner::Breech, g_front[f], at.p, at.q);
        jointwriter::ask_joint_scale(Owner::Breech, g_front[f], {s, s, s});
    }
}
void in_place(int i, float size, float fronts) {
    using jointwriter::Owner;
    jointwriter::ask_joint_local(Owner::Breech, g_round[i].joint, g_round[i].rest.p, g_round[i].rest.q);
    jointwriter::ask_joint_scale(Owner::Breech, g_round[i].joint, {size, size, size});
    for (int f = 0; g_fronts && f < FRONTS; ++f) {
        jointwriter::ask_joint_local(Owner::Breech, g_front[f], g_front_rest[f].p, g_front_rest[f].q);
        jointwriter::ask_joint_scale(Owner::Breech, g_front[f], {fronts, fronts, fronts});
    }
}
bool mine(int i) { return i >= 0 && i < g_n; }
} // namespace

void frame() {
    const auto& g = gun::now();
    const bool open_gun = g.transform != nullptr && g.kind != nullptr && g.kind->breech != gun::Breech::NONE;
    const int cap = open_gun ? ammo::capacity() : -1;
    if (g.generation != g_gen || (cap > 0 && cap != g_cap)) { g_gen = g.generation; g_cap = cap; look(); }
    if (g_n == 0) return;
    const int loaded = ammo::loaded();
    if (loaded != g_loaded && g_lines < MAX_LINES) {   // how the game shows a chamber that filled or emptied
        ++g_lines;
        const std::string parts = parts_now();
        LOGI("%s gunrounds: loaded %d -> %d: mesh parts %s -> %s; round sizes %s", TAG, g_loaded, loaded, g_parts_were.c_str(), parts.c_str(), sizes_now().c_str());
        g_parts_were = parts;
    }
    g_loaded = loaded;
}

int count() { return g_n; }
bool seat(int i, Pose& on_parent) { if (!mine(i)) return false; on_parent = g_round[i].rest; return true; }
void show_at(int i, const Pose& world, bool spent) {
    if (!mine(i) || !finite(world)) return;
    g_round[i].ask = Round::Ask::AT;
    g_round[i].at = world;
    g_round[i].spent = spent;
    g_round[i].fall_t0 = -1.0f;
}
void show_spent(int i) { if (mine(i) && g_round[i].ask == Round::Ask::NONE) g_round[i].ask = Round::Ask::SPENT; }
void hide(int i) { if (mine(i) && g_round[i].ask == Round::Ask::NONE) g_round[i].ask = Round::Ask::HIDE; }
void drop(int i, const Pose& from, const Vec3& push) { if (mine(i) && finite(from)) { g_round[i].fall = from; g_round[i].push = push; g_round[i].fall_t0 = now_s(); } }
bool falling(int i) { return mine(i) && g_round[i].fall_t0 >= 0.0f; }

bool in_fingers(bool left, const Pose& stands, const Pose& drawn, Pose& out) {
    static MO* tip[2][3][2]{};
    static unsigned gen[2] = {~0u, ~0u};
    const auto& player = ready::now();
    const int s = left ? 0 : 1;
    if (player.transform == nullptr) return false;
    if (gen[s] != player.generation) {
        gen[s] = player.generation;
        const wchar_t* const names[3][2] = {{L"_Thumb2", L"_Thumb3"}, {L"_IndexF2", L"_IndexF3"}, {L"_MiddleF2", L"_MiddleF3"}};
        for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) tip[s][i][k] = jointwriter::joint_by_name(player.transform, (std::wstring(left ? L"L" : L"R") + names[i][k]).c_str());
    }
    Vec3 at[3];
    for (int i = 0; i < 3; ++i) {
        Vec3 a{}, b{};
        if (tip[s][i][0] == nullptr || tip[s][i][1] == nullptr || !world_position().value(tip[s][i][0], &a, sizeof a) || !world_position().value(tip[s][i][1], &b, sizeof b)) return false;
        at[i] = b + scaled(b - a, TIP_K);
    }
    const Vec3 shift = armstretch::shift(left, at[0]);   // the hand as the rubber arm will draw it
    const Vec3 line = scaled(at[1] + at[2], 0.5f) - at[0];
    const float l = length(line);
    if (!(l > 1e-4f)) return false;
    const Vec3 ax = scaled(line, 1.0f / l);
    out.q = 1.0f + ax.z < 1e-5f ? Quat{1, 0, 0, 0} : qnorm({-ax.y, ax.x, 0.0f, 1.0f + ax.z});   // the shortest turn of +z onto that line
    out.p = at[0] + shift;
    out = mul(drawn, mul(inverse(stands), out));
    return finite(out);
}

bool in_palm(bool left, const Pose& stands, const Pose& drawn, int a, int m, Pose& out) {
    static MO* joint[2][3]{};
    static unsigned gen[2] = {~0u, ~0u};
    const auto& player = ready::now();
    const int s = left ? 0 : 1;
    if (player.transform == nullptr) return false;
    if (gen[s] != player.generation) {
        gen[s] = player.generation;
        const wchar_t* const names[3] = {L"_Hand", L"_IndexF1", L"_PinkyF1"};
        for (int i = 0; i < 3; ++i) joint[s][i] = jointwriter::joint_by_name(player.transform, (std::wstring(left ? L"L" : L"R") + names[i]).c_str());
        if (joint[s][0] == nullptr || joint[s][1] == nullptr || joint[s][2] == nullptr) LOGI("%s gunrounds: the %s palm was NOT FOUND: its spare rounds are not drawn", TAG, left ? "left" : "right");
    }
    Vec3 at[3];
    for (int i = 0; i < 3; ++i) if (joint[s][i] == nullptr || !world_position().value(joint[s][i], &at[i], sizeof at[i])) return false;
    const auto cm = [](breechset::Set r) { return breechset::v(r) * 0.01f; };
    if (!breechmath::palm_row(left, at[0], at[1], at[2], {cm(breechset::PALM_ALONG_CM), cm(breechset::PALM_ACROSS_CM), cm(breechset::PALM_OUT_CM) + (left ? cm(breechset::PALM_LEFT_CM) : 0.0f), cm(breechset::PALM_STEP_CM), breechset::v(breechset::PALM_MESS)}, a, m, out)) return false;
    out.p = out.p + armstretch::shift(left, at[0]);
    out = mul(drawn, mul(inverse(stands), out));
    return finite(out);
}

void pose() {
    const float now = now_s();
    for (int i = 0; i < g_n; ++i) {
        Round& r = g_round[i];
        if (r.ask != Round::Ask::AT && r.fall_t0 >= 0.0f) {
            const float t = now - r.fall_t0;
            if (t >= FALL_S) r.fall_t0 = -1.0f;   // gone: from here its owner's word (an empty chamber) stands
            else {
                r.ask = Round::Ask::AT;
                r.at = {r.fall.p + scaled(r.push, t) + Vec3{0, -0.5f * FALL_G * t * t, 0}, qnorm(qmul(r.fall.q, axis_turn({1, 0, 0}, FALL_SPIN_DEG_S * t)))};
                r.spent = true;
            }
        }
        switch (r.ask) {
        case Round::Ask::AT: put(i, r.at, r.spent); break;
        case Round::Ask::SPENT: in_place(i, 1.0f, GONE); break;
        case Round::Ask::HIDE: in_place(i, GONE, GONE); break;
        case Round::Ask::NONE: if (r.was != Round::Ask::NONE) in_place(i, 1.0f, 1.0f); break;   // back in the gun, once
        }
        const bool want_part = r.ask == Round::Ask::AT || r.ask == Round::Ask::SPENT;   // drawn though the game has the chamber empty
        if (r.part >= 0 && want_part != r.part_on) { r.part_on = want_part; set_part(r.part, want_part || i < ammo::loaded()); }
        r.was = r.ask;
        r.ask = Round::Ask::NONE;
    }
}

} // namespace vr8::gunrounds
