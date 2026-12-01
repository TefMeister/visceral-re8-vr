// leftgrip.cpp -- see leftgrip.h
#define _CRT_SECURE_NO_WARNINGS   // the learned-holds file uses a plain C file call (as rec.cpp does)
#include "leftgrip.h"

#include "bridge.h"
#include "gun.h"
#include "jointwriter.h"
#include "paths.h"
#include "ready.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace vr8::leftgrip {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float FILE_CHECK_S = 2.0f;        // gripdata.txt is read again when it changed (tuning without a relaunch)
constexpr float GRIP_ZONE_M = 0.10f;        // b178's GRIP_ZONE_M: the two-handed grip's zone when the file names none
constexpr size_t ARRAY_DATA_AT = 0x20;      // a managed array's first element (the bridge reads its floats the same way)

struct Zone { float r = 0.0f; Vec3 off{0, 0, 0}; };
struct Hold { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

std::map<std::string, Zone> g_zones;        // "<gun> <part>"
std::map<std::string, Hold> g_holds;        // the same keys
std::filesystem::file_time_type g_main_time{}, g_learned_time{};
float g_checked = -1000.0f;

MO* g_ik[2]{};                              // [0] right, [1] left
unsigned g_ik_generation = ~0u;
Part g_docked = Part::NONE;
Hold g_rel;                                 // the docked hold, in the right hand target's frame
unsigned g_gun_generation = ~0u;
bool g_lg_was = false;

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
float dist(Vec3 a, Vec3 b) { return length(a - b); }

std::string key(const std::string& gun, Part p) { return gun + " " + part_name(p); }

// "zone <gun> <part> <r> <x> <y> <z>" and "hold <gun> <part> <x> <y> <z> <qx> <qy> <qz> <qw>"; # starts a comment
void read_one(const std::wstring& path) {
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string what, gun, part;
        if (!(in >> what >> gun >> part)) continue;
        if (what == "zone") {
            Zone z;
            if (in >> z.r >> z.off.x >> z.off.y >> z.off.z && std::isfinite(z.r)) g_zones[gun + " " + part] = z;
        } else if (what == "hold") {
            Hold h;
            if (in >> h.p.x >> h.p.y >> h.p.z >> h.q.x >> h.q.y >> h.q.z >> h.q.w) { h.q = qnorm(h.q); g_holds[gun + " " + part] = h; }
        }
    }
}

void read_files() {
    const float now = now_s();
    if (now - g_checked < FILE_CHECK_S) return;
    g_checked = now;
    std::error_code e1, e2;
    const auto main = paths::data(L"gripdata.txt"), learned = paths::data(L"gripdata-learned.txt");
    const auto t1 = std::filesystem::last_write_time(main, e1), t2 = std::filesystem::last_write_time(learned, e2);
    if ((e1 ? std::filesystem::file_time_type{} : t1) == g_main_time && (e2 ? std::filesystem::file_time_type{} : t2) == g_learned_time &&
        !g_zones.empty())
        return;
    g_main_time = e1 ? std::filesystem::file_time_type{} : t1;
    g_learned_time = e2 ? std::filesystem::file_time_type{} : t2;
    g_zones.clear();
    g_holds.clear();
    read_one(learned);   // the kept file second: a hold Tefa tuned in gripdata.txt wins over one learned in play
    read_one(main);
    LOGI("%s leftgrip: %zu zones and %zu holds read", TAG, g_zones.size(), g_holds.size());
}

void learn(const std::string& k, const Hold& h) {
    g_holds[k] = h;
    FILE* f = _wfopen(paths::data(L"gripdata-learned.txt").c_str(), L"a");
    if (f == nullptr) return;
    std::fprintf(f, "hold %s %.5f %.5f %.5f %.6f %.6f %.6f %.6f\n", k.c_str(), h.p.x, h.p.y, h.p.z, h.q.x, h.q.y, h.q.z, h.q.w);
    std::fclose(f);
}

MO* array_element(MO* arr, int i) {
    if (!is_managed(arr)) return nullptr;
    MO* e = dyn_ptr(arr, "GetValue(System.Int32)", {(void*)(intptr_t)i});
    if (e == nullptr) {   // a managed array of references: the pointers follow its header
        void* raw = *(void**)((char*)arr + ARRAY_DATA_AT + (size_t)i * sizeof(void*));
        e = is_managed(raw) ? (MO*)raw : nullptr;
    }
    return e;
}

void find_iks(const ready::Snapshot& player) {
    if (player.generation == g_ik_generation && is_managed(g_ik[0]) && is_managed(g_ik[1])) return;
    g_ik_generation = player.generation;
    g_ik[0] = g_ik[1] = nullptr;
    MO* touch = component(player.player, "app.PlayerHandTouch");
    if (touch == nullptr) touch = component(player.player, "app.PlayerHandTouchFPS");
    MO* arr = field_obj(touch, "HandIK");
    g_ik[0] = array_element(arr, 0);
    g_ik[1] = array_element(arr, 1);
    LOGI("%s leftgrip: the hand IKs %s (touch %s, list %s)", TAG, g_ik[0] && g_ik[1] ? "found" : "NOT found",
         touch ? "found" : "none", arr ? "found" : "none");
}

bool target_pose(MO* ik, Vec3& p, Quat& q) {
    MO* tf = field_obj(ik, "Target");
    if (tf == nullptr || !tf_position().value(tf, &p, sizeof p) || !tf_rotation().value(tf, &q, sizeof q)) return false;
    q = qnorm(q);
    return std::isfinite(p.x) && std::isfinite(q.w);
}

bool joint_at(MO* joint, Vec3& p) { return joint != nullptr && joint_position().value(joint, &p, sizeof p) && std::isfinite(p.x); }

// the nearest zone the point is in, measured in each zone's own radii (b178 whichpart); NONE when it is in none
Part nearest(const std::string& gun, const Vec3& lp, const Vec3& rp, const Quat& rq) {
    const auto& g = gun::now();
    Quat gq{0, 0, 0, 1};
    if (!tf_rotation().value(g.transform, &gq, sizeof gq)) return Part::NONE;
    gq = qnorm(gq);
    Part best = Part::NONE;
    float best_n = 1.0f;
    auto consider = [&](Part p, bool have_anchor, Vec3 anchor) {
        if (!have_anchor) return;
        auto it = g_zones.find(key(gun, p));
        Zone z = it != g_zones.end() ? it->second : Zone{};
        if (p == Part::GRIP && it == g_zones.end()) z.r = GRIP_ZONE_M;
        if (z.r <= 0.0f) return;
        const float n = dist(anchor + rotate(gq, z.off), lp) / z.r;
        if (n <= best_n) { best_n = n; best = p; }
    };
    Vec3 a{};
    consider(Part::SLIDE, joint_at(g.slide, a), a);
    consider(Part::SLIDE_LEFT, joint_at(g.slide, a), a);
    consider(Part::MAG, joint_at(g.magazine, a), a);
    if (auto h = g_holds.find(key(gun, Part::GRIP)); h != g_holds.end()) consider(Part::GRIP, true, rp + rotate(rq, h->second.p));
    return best;
}

void undock(const char* why) {
    if (g_docked == Part::NONE) return;
    LOGI("%s leftgrip: the left hand let go of the %s (%s)", TAG, part_name(g_docked), why);
    g_docked = Part::NONE;
}
} // namespace

const char* part_name(Part p) {
    switch (p) {
    case Part::GRIP: return "grip";
    case Part::SLIDE: return "slide";
    case Part::SLIDE_LEFT: return "slide-left";
    case Part::MAG: return "mag";
    default: return "nothing";
    }
}

void pose() {
    const auto& player = ready::now();
    const auto& g = gun::now();
    const bool lg = bridge::flag(bridge::S_L_GRIP);
    const bool lg_pressed = lg && !g_lg_was;
    g_lg_was = lg;
    if (!player.hands_are_players || g.transform == nullptr || g.kind == nullptr) { undock("no gun, or the hands are not the player's"); return; }
    if (g.generation != g_gun_generation) { g_gun_generation = g.generation; undock("the gun changed"); }
    find_iks(player);
    if (g_ik[0] == nullptr || g_ik[1] == nullptr) return;
    read_files();
    Vec3 rp{}, lp{};
    Quat rq{}, lq{};
    if (!target_pose(g_ik[0], rp, rq) || !target_pose(g_ik[1], lp, lq)) return;
    const std::string gun = g.kind->id;
    if (!lg) { undock("LG let go"); return; }
    if (lg_pressed && g_docked == Part::NONE) {
        const Part p = nearest(gun, lp, rp, rq);
        if (p != Part::NONE) {
            const std::string k = key(gun, p);
            const char* how = "the kept hold";
            if (auto it = g_holds.find(k); it != g_holds.end()) {
                g_rel = it->second;
            } else {   // no hold yet for this gun + part: the hand as it came, kept from now on
                const Quat inv = conjugate(rq);
                g_rel = Hold{rotate(inv, lp - rp), qnorm(qmul(inv, lq))};
                learn(k, g_rel);
                how = "NEW: the hand as it came, kept";
            }
            g_docked = p;
            LOGI("%s leftgrip: LG took the %s of the %s (%s)", TAG, part_name(p), g.kind->name, how);
        }
    }
    if (g_docked == Part::NONE) return;
    jointwriter::ask_hand_target(jointwriter::Owner::LeftGrip, g_ik[1], rp + rotate(rq, g_rel.p), qnorm(qmul(rq, g_rel.q)));
}

Part docked() { return g_docked; }
MO* ik_left() { return g_ik[1]; }
MO* ik_right() { return g_ik[0]; }

} // namespace vr8::leftgrip
