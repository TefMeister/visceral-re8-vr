// leftgrip.cpp -- see leftgrip.h
#define _CRT_SECURE_NO_WARNINGS   // the learned-holds file uses a plain C file call (as rec.cpp does)
#include "leftgrip.h"
#include "boltright.h"

#include "breech.h"
#include "bridge.h"
#include "fingerwall.h"
#include "gateload.h"
#include "griprules.h"
#include "gun.h"
#include "json_mini.h"
#include "jointwriter.h"
#include "partmove.h"
#include "paths.h"
#include "pool.h"
#include "puppet.h"
#include "ready.h"
#include "reload.h"
#include "sides.h"
#include "spare.h"
#include "switches.h"
#include "zonenear.h"
#include "zoneshape.h"

#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <windows.h>

namespace vr8::leftgrip {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float FRONT_K = 0.40f;            // a long gun with no kept hold: its front grip zone, this far from the part's joint to the muzzle
constexpr float FILE_CHECK_S = 2.0f;        // gripdata.txt is read again when it changed (tuning without a relaunch)
constexpr float ZONES_CHECK_S = 0.05f;      // zones.json (the Grip Zones window and Enhanced VR Presence write it): read again within a
                                            // twentieth of a second (was a third: Tefa 2026-12-06, the zone followed "with quite a bit of lag")
constexpr float STATE_EVERY_S = 0.25f;      // zones_state.json for the Grip Zones window, four times a second (b178's)
// the zones' own sizes when zones.json names none (b178 settings.h): the slide 14 cm, its left side 10 cm (pistols), the
// magazine 12 cm, the two-handed grip 10 cm (long guns only, b178 zones.cpp builtin_on)
constexpr float SLIDE_ZONE_M = 0.14f, SLIDE_LEFT_ZONE_M = 0.10f, MAG_ZONE_M = 0.12f, GRIP_ZONE_M = 0.10f;
constexpr float DRUM_ZONE_M = 0.08f, BARREL_ZONE_M = 0.10f;   // 2026-12-25 (RE8-224): a revolver's drum, the top of the GM 79's barrel
constexpr size_t ARRAY_DATA_AT = 0x20;      // a managed array's first element (the bridge reads its floats the same way)

// 2026-12-18 (RE8-180, Tefa: "can the same stretched spheres logic apply to grip zones and other activation zones?"):
// a zone may be STRETCHED: "len" (metres, 0 = a ball) along one of the gun's own axes ("axis": "x" left-right, "y" up-down,
// "z" along the barrel, the default). The zone is then a tube with round ends, as the finger shapes: the hand is inside
// when its distance to the tube's middle line is within r, and the nearest-centre rule measures to that line.
struct Zone { float r = 0.0f; Vec3 off{0, 0, 0}; bool on = true; bool fitted = true; float len = 0.0f; int axis = 2; zoneshape::Ptr shape; };   // shape: nodes and / or an animation zone (RE8-370, zoneshape.h); null = none
Vec3 axis_vec(int a) { return a == 0 ? Vec3{1, 0, 0} : a == 1 ? Vec3{0, 1, 0} : Vec3{0, 0, 1}; }
// the distance from p to the line a..b (a point when a == b)
float seg_dist(const Vec3& p, const Vec3& a, const Vec3& b) {
    const Vec3 d = b - a, w = p - a;
    const float dd = d.x * d.x + d.y * d.y + d.z * d.z;
    float t = dd > 1e-10f ? (w.x * d.x + w.y * d.y + w.z * d.z) / dd : 0.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    const Vec3 e = p - Vec3{a.x + d.x * t, a.y + d.y * t, a.z + d.z * t};
    return std::sqrt(e.x * e.x + e.y * e.y + e.z * e.z);
}
struct Hold { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

json::Value g_zone_file;                    // zones.json as last read (per gun number over "default")
std::filesystem::file_time_type g_zone_time{};
float g_zone_checked = -1000.0f;
float g_state_at = -1000.0f;
std::map<std::string, Hold> g_holds;        // the same keys
std::filesystem::file_time_type g_main_time{}, g_learned_time{};
float g_checked = -1000.0f;

MO* g_ik[2]{};                              // [0] right, [1] left
MO* gun_ik() { return g_ik[sides::gun_hand().ik]; }     // the hand that holds the gun, the hand that works on it (sides.h)
MO* work_ik() { return g_ik[sides::work_hand().ik]; }
unsigned g_ik_generation = ~0u;
Part g_docked = Part::NONE;
Vec3 g_target_p{};               // the docked hand's IK target as asked at the last pose()
Quat g_target_q{0, 0, 0, 1};
Vec3 g_socket{};                 // ... in the right hand target's frame (steer.h)
bool g_target_ok = false;
Hold g_rel;                                 // the docked hold, in the right hand target's frame
// 2026-12-17 (RE8-153 step E, Tefa's answer 9: "glide"): when LG takes hold, the hand GLIDES from where it was onto its
// hold over GLIDE_S instead of snapping there. g_glide_from is the hand as it came, in the same frame as g_rel.
constexpr float GLIDE_S = 0.10f;
Hold g_glide_from;
float g_glide_at = -1000.0f;
Hold glided(const Hold& to) {
    const float t = (now_s() - g_glide_at) / GLIDE_S;
    if (!(t < 1.0f) || switches::off("glide")) return to;
    const float k = t <= 0.0f ? 0.0f : t * t * (3.0f - 2.0f * t);   // smoothstep: no kick at either end
    {   // 2026-12-17 (b265): the glide's proof: one log line a frame while it runs (about 9 at 90 a second), so the log shows
        // the hand going on in steps, not in one jump: the time in, the share of the way, how far the start was from the hold
        static float logged_at = -1.0f;
        static int lines = 0;
        if (g_glide_at != logged_at) { logged_at = g_glide_at; lines = 0; }
        if (lines++ < 16) {
            const Vec3 d{to.p.x - g_glide_from.p.x, to.p.y - g_glide_from.p.y, to.p.z - g_glide_from.p.z};
            LOGI("%s leftgrip: glide %.3f s in: %.2f of the way (the hand started %.1f mm from its hold)", TAG, now_s() - g_glide_at, k,
                 std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z) * 1000.0f);
        }
    }
    Quat a = g_glide_from.q, b = to.q;
    if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0.0f) b = {-b.x, -b.y, -b.z, -b.w};
    const Quat q{a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k, a.w + (b.w - a.w) * k};
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    const Vec3 d = to.p - g_glide_from.p;
    return {g_glide_from.p + Vec3{d.x * k, d.y * k, d.z * k}, n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : to.q};
}
unsigned g_gun_generation = ~0u;
bool g_lg_was = false;
Part g_hand_in = Part::NONE;                // the zone the real hand is in now (reload.h asks)
bool g_take_now = false;
Part g_dock_on = Part::NONE;                // dock_on(): asked for the next pose()
Vec3 g_dock_at{};
bool g_dock_at_ok = false;
bool g_from_mag = false;                    // dock_on_mag(): the dock asked for starts where the hand carried the magazine in
bool g_masked = false, g_carried_dock = false;   // RE8-353: drawn as the two-handed grip; docked as it carried the magazine (no hold of its own)
bool g_spheres_file = false;                // spheres.txt is in the data folder
std::string g_open_key;                     // the row open in the Grip Zones window (zones_open.json), "" = none
float g_open_fresh_at = -1000.0f;           // when zones_open.json was last rewritten
constexpr float OPEN_STALE_S = 3.0f;        // an open row not said again for this long is closed
std::vector<ZoneNow> g_zones_now;           // every zone of the gun in hand at the last pose() (zones_now())
std::filesystem::file_time_type g_open_time{};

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

// the sphere colour of a zone by its part's group (pool.h, RE8-115): every slide, bolt and pump the same colour
pool::Colour colour_of(Part p) {
    switch (p) {
    case Part::SLIDE: if (const auto* k = gun::now().kind; k != nullptr && k->breech == gun::Breech::CYLINDER) return pool::Colour::DRUM; return pool::Colour::MOVING;
    case Part::SLIDE_LEFT: return pool::Colour::MOVING;
    case Part::MAG: case Part::MAG_HC: return pool::Colour::MAG;
    case Part::GRIP: return pool::Colour::FRONT_GRIP;
    default: return pool::Colour::MOVING;
    }
}

std::string key(const std::string& gun, Part p) { return gun + " " + part_name(p); }
// the kept holds are for a gun in the right hand; for one in the left they are read (and learned) mirrored (sides.h)
Hold fitted(const Hold& h) { return {sides::fit(h.p), sides::fit(h.q)}; }

// "zone <gun> <part> <r> <x> <y> <z>" and "hold <gun> <part> <x> <y> <z> <qx> <qy> <qz> <qw>"; # starts a comment
void read_one(const std::wstring& path) {
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        std::string what, gun, part;
        if (!(in >> what >> gun >> part)) continue;
        if (what == "hold") {
            Hold h;
            if (in >> h.p.x >> h.p.y >> h.p.z >> h.q.x >> h.q.y >> h.q.z >> h.q.w) { h.q = qnorm(h.q); g_holds[gun + " " + part] = h; }
        }
    }
}

void read_files() {
    const float now = now_s();
    if (now - g_checked < FILE_CHECK_S) return;
    g_checked = now;
    std::error_code e0;
    g_spheres_file = std::filesystem::exists(paths::data(L"spheres.txt"), e0);
    std::error_code e1, e2;
    const auto main = paths::data(L"gripdata.txt"), learned = paths::data(L"gripdata-learned.txt");
    const auto t1 = std::filesystem::last_write_time(main, e1), t2 = std::filesystem::last_write_time(learned, e2);
    if ((e1 ? std::filesystem::file_time_type{} : t1) == g_main_time && (e2 ? std::filesystem::file_time_type{} : t2) == g_learned_time &&
        !g_holds.empty())
        return;
    g_main_time = e1 ? std::filesystem::file_time_type{} : t1;
    g_learned_time = e2 ? std::filesystem::file_time_type{} : t2;
    g_holds.clear();
    read_one(learned);   // the kept file second: a hold Tefa tuned in gripdata.txt wins over one learned in play
    read_one(main);
    LOGI("%s leftgrip: %zu holds read", TAG, g_holds.size());
}

void learn(const std::string& k, const Hold& as_held) {
    const Hold h = fitted(as_held);
    g_holds[k] = h;
    FILE* f = _wfopen(paths::data(L"gripdata-learned.txt").c_str(), L"a");
    if (f == nullptr) return;
    std::fprintf(f, "hold %s %.5f %.5f %.5f %.6f %.6f %.6f %.6f\n", k.c_str(), h.p.x, h.p.y, h.p.z, h.q.x, h.q.y, h.q.z, h.q.w);
    std::fclose(f);
}

// ---- zones.json, the Grip Zones window's file (2026-12-01, Tefa: "start doing things with grip zones active in window
// view"): { "default": { "<zone>": {x, y, z, r, on} }, "3046": { ... } }: per gun number over "default"; a missing
// number keeps the built-in one. Seeded with Tefa's tuned b178 file. Read again within a third of a second of a change.
void read_zones() {
    const float now = now_s();
    if (now - g_zone_checked < ZONES_CHECK_S) return;
    g_zone_checked = now;
    {   // the row open in the Grip Zones window: its sphere shows
        std::error_code eo;
        const auto open_path = paths::data(L"zones_open.json");
        const auto to = std::filesystem::last_write_time(open_path, eo);
        json::Value o;
        if (!eo && to != g_open_time && json::load_file(open_path, o) && o.kind == json::Value::OBJ) {
            g_open_time = to;
            g_open_fresh_at = now;
            const json::Value* k = o.get("key");
            const std::string key = k != nullptr && k->kind == json::Value::STR ? k->s : std::string();
            if (key != g_open_key) LOGI("%s leftgrip: the row open in the Grip Zones window: %s", TAG, key.empty() ? "none" : key.c_str());
            g_open_key = key;
        }
        // 2026-12-09: the windows rewrite the file once a second while a row is open; one that was closed or died without
        // saying "none" must not leave its sphere in the game (b178's script had the same 3 s rule)
        if (!g_open_key.empty() && now - g_open_fresh_at > OPEN_STALE_S) {
            LOGI("%s leftgrip: the open row (%s) was not said again for %.0f s: none", TAG, g_open_key.c_str(), OPEN_STALE_S);
            g_open_key.clear();
        }
    }
    std::error_code ec;
    const auto path = paths::data(L"zones.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec || t == g_zone_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // caught mid-write: the next look gets it
    g_zone_time = t;
    g_zone_file = std::move(v);
    zoneshape::forget();   // the rows' shapes are read anew from the new file
    LOGI("%s leftgrip: zones.json read (%zu entries)", TAG, g_zone_file.obj.size());
}

int gun_number(const std::string& id) {   // "ri3046_Inventory" -> 3046
    return id.size() > 2 && id[0] == 'r' && id[1] == 'i' ? std::atoi(id.c_str() + 2) : 0;
}

// the layers of zones.json that count for this gun, the later over the earlier. 2026-12-25 (RE8-224): "default" is tuned for guns
// with a slide and a magazine (a 14 cm slide, a 16 cm well): it does not count for the guns that open to load
std::vector<const char*> layers(const gun::Kind& kind, const char* number) {
    if (kind.breech != gun::Breech::NONE) return {number};
    return {"default", number};
}
// where a round or a magazine goes in on the gun in hand, how big that zone is, the hand's distance from it (-1 = not known)
bool well_now(Vec3& centre, float& r, float& d) {
    if (breech::ours()) { d = breech::well_dist(); return breech::well(centre, r); }
    d = reload::well_dist();
    return reload::well(centre, r);
}

Zone zone_of(const gun::Kind& kind, Part p) {
    Zone z;
    switch (p) {
    case Part::SLIDE: z.r = kind.rack ? SLIDE_ZONE_M : !breech::ours() ? 0.0f : kind.breech == gun::Breech::BREAK ? BARREL_ZONE_M : DRUM_ZONE_M; break;
    case Part::SLIDE_LEFT: z.r = kind.shape == gun::Shape::PISTOL && kind.rack ? SLIDE_LEFT_ZONE_M : 0.0f; break;
    case Part::MAG:
    case Part::MAG_HC: z.r = kind.reload == gun::Reload::MAG ? MAG_ZONE_M : 0.0f; break;
    case Part::GRIP:
        z.r = kind.shape == gun::Shape::LONG ? GRIP_ZONE_M : switches::off("griprules") ? 0.0f : griprules::PISTOL_GRIP_ZONE_M;   // RE8-285: a pistol's, only with its magazine out (nearest())
        if (kind.shape == gun::Shape::PISTOL && kind.reload == gun::Reload::MAG) {   // F-726: tall, from the held palm down under the magazine
            z.len = griprules::PISTOL_GRIP_LEN_M;
            z.axis = 1;
            z.off = {griprules::PISTOL_GRIP_OFF_M[0], griprules::PISTOL_GRIP_OFF_M[1], griprules::PISTOL_GRIP_OFF_M[2]};
        }
        break;
    default: break;
    }
    const bool builtin = z.r > 0.0f;
    char num[16];
    std::snprintf(num, sizeof num, "%d", gun_number(kind.id));
    // the high-capacity magazine starts from the magazine's numbers, its own over them (2026-12-01)
    std::vector<const char*> names;
    if (p == Part::MAG_HC) names.push_back(part_name(Part::MAG));
    names.push_back(part_name(p));
    for (const char* name : names)
    for (const char* layer : layers(kind, num)) {   // the gun's own over "default"
        const json::Value* zv = g_zone_file.get(layer);
        zv = zv != nullptr ? zv->get(name) : nullptr;
        if (zv == nullptr || zv->kind != json::Value::OBJ) continue;
        auto num_of = [&](const char* n, float& out) { if (const auto* x = zv->get(n); x != nullptr && x->kind == json::Value::NUM) out = (float)x->n; };
        num_of("x", z.off.x); num_of("y", z.off.y); num_of("z", z.off.z); num_of("r", z.r); num_of("len", z.len);
        if (const auto* on = zv->get("on"); on != nullptr && on->kind == json::Value::BOOL) z.on = on->b;
        if (const auto* ax = zv->get("axis"); ax != nullptr && ax->kind == json::Value::STR && ax->s.size() == 1 && ax->s[0] >= 'x' && ax->s[0] <= 'z') z.axis = ax->s[0] - 'x';
    }
    if (!(z.len > 0.0f) || !std::isfinite(z.len)) z.len = 0.0f;
    if (z.len > 1.0f) z.len = 1.0f;
    z.shape = zoneshape::of(g_zone_file, layers(kind, num), names);   // RE8-370 / RE8-369: its nodes, its animation zone (null for a row with neither)
    // a zone this gun does not have stays off unless the file switches it on by name for this gun
    if (!builtin) {
        const json::Value* own = g_zone_file.get(num);
        const json::Value* zv = own != nullptr ? own->get(part_name(p)) : nullptr;
        const json::Value* on = zv != nullptr ? zv->get("on") : nullptr;
        if (on == nullptr || on->kind != json::Value::BOOL || !on->b) z.on = false;
    }
    if (z.r <= 0.0f) z.on = false;
    // which of the two magazines is in the gun decides which of the two zones is live (both are listed)
    if (p == Part::MAG) z.fitted = !gun::now().custom_mag;
    if (p == Part::MAG_HC) z.fitted = gun::now().custom_mag;
    return z;
}

// the REAL work hand (its controller) in the game world, as b178 measured every grab (2026-11-04, Tefa: "real hand
// please"; the drawn hand sits about 7 cm from it, measured 2026-12-01): the camera is the headset placed in the world
bool room_point(const Vec3& room, Vec3& out) {
    static Call cam_pos("via.Transform", "get_Position", 0), cam_rot("via.Transform", "get_Rotation", 0);
    MO* cam = ready::camera_transform();
    Vec3 cp{};
    Quat cq{};
    if (cam == nullptr || !cam_pos.value(cam, &cp, sizeof cp) || !cam_rot.value(cam, &cq, sizeof cq)) return false;
    const Vec3 hmd{bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1), bridge::read_at(bridge::S_HMD_AT, 2)};
    const Quat hq = qnorm({bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1),
                           bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)});
    out = cp + rotate(qmul(qnorm(cq), conjugate(hq)), room - hmd);
    return std::isfinite(out.x);
}
bool room_turn(const Quat& room, Quat& out) {
    static Call cam_rot("via.Transform", "get_Rotation", 0);
    MO* cam = ready::camera_transform();
    Quat cq{};
    if (cam == nullptr || !cam_rot.value(cam, &cq, sizeof cq)) return false;
    const Quat hq = qnorm({bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1),
                           bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3)});
    out = qnorm(qmul(qmul(qnorm(cq), conjugate(hq)), qnorm(room)));
    return std::isfinite(out.w);
}
bool controller_of(const sides::Side& s, Vec3& out) {
    if (bridge::flag(s.asleep)) return false;
    return room_point({bridge::read_at(s.at, 0), bridge::read_at(s.at, 1), bridge::read_at(s.at, 2)}, out);
}
bool real_work(Vec3& out) {
    if (app_has_hand()) return puppet::left_controller(out);   // 2026-12-05: the app's hand is the hand (puppet.h)
    return controller_of(sides::work_hand(), out);
}

// 2026-12-21 (F-504, Tefa: "i can't put my hand into a grip zone for the magazine"; the robot on the simulator: the drawn
// hand 4.5 cm from the magazine zone's middle was NOT in it, while one 9.5 cm away was): the grip zones were measured from
// the CONTROLLER's point, which sits several cm off the hand as drawn, and the small magazine zone (4.6 cm) missed it.
// Now they are measured from the PALM AS DRAWN (the finger wall's palm: the wrist to the middle finger's knuckle, its
// middle), where Tefa sees the hand; the controller only when the finger wall has no arms. The reload's well and the
// moves keep the controller's point (real_work_hand), as tuned.
bool zone_hand(Vec3& out) {
    // 2026-12-22 (found by maground.py): the APP's hand is put on a named zone by its point, not by its palm; measured
    // from the palm, a hand the app put on "mag" read as in "slide" and the magazine could not be taken. So: its point.
    if (app_has_hand()) return real_work(out);
    if (!switches::off("fingerwall")) {
        if (const fingermath::Arm* arms = fingerwall::arms()) {
            const fingermath::Tube& palm = arms[sides::work_hand().hand].shape[fingermath::PALM];   // arm 0 = the left
            const Vec3 p{(palm.a.x + palm.b.x) * 0.5f, (palm.a.y + palm.b.y) * 0.5f, (palm.a.z + palm.b.z) * 0.5f};
            if (std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) && (p.x != 0.0f || p.y != 0.0f || p.z != 0.0f)) { out = p; return true; }
        }
    }
    return real_work(out);
}

// zones.json "_visual": { "see_through": false } turns the lit-when-inside look off
bool see_through() {
    const json::Value* v = g_zone_file.get("_visual");
    const json::Value* st = v != nullptr ? v->get("see_through") : nullptr;
    return !(st != nullptr && st->kind == json::Value::BOOL && !st->b);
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
    // 2026-12-22 (Gold Digger: 15,000 of a run's 19,900 log lines): while they are not there yet (menus, a load) this is
    // tried again every frame; the line is written only when what was found CHANGES
    static int said = -1;
    const int what = (g_ik[0] && g_ik[1] ? 4 : 0) | (touch ? 2 : 0) | (arr ? 1 : 0);
    if (what == said) return;
    said = what;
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

struct Seen;
extern std::vector<Seen> g_seen;   // F-691: the zones of the last pose(), for zone_gap()
struct Seen { Part part; Zone zone; float hand_m; Vec3 centre{}; bool placed = false; Vec3 a{}, b{}; Vec3 anchor{}; Quat gq{0, 0, 0, 1}; bool inside = false; float draw_r = 0.0f;
    const evph::Shape* nodes() const { return zone.shape != nullptr && zone.shape->shaped ? &zone.shape->grip : nullptr; } };   // nodes(): the grip zone's shape when zones.json gave it one (RE8-370)
// a, b: the zone's line (a == b == centre for a ball); a zone of the gun in hand, for the window and the spheres

std::vector<Seen> g_seen;

// the nearest zone the point is in, measured in each zone's own radii (b178 whichpart); NONE when it is in none.
// `seen` gets every zone of this gun with the hand's distance from its middle (-1 = not known).
Part nearest(const gun::Kind& kind, const Vec3* hand, const Vec3& rp, const Quat& rq, std::vector<Seen>& seen) {
    seen.clear();
    const auto& g = gun::now();
    Quat gq{0, 0, 0, 1};
    if (!tf_rotation().value(g.transform, &gq, sizeof gq)) return Part::NONE;
    gq = qnorm(gq);
    Part best = Part::NONE;
    // 2026-12-17 (b264, Tefa: "can it just be that the one that is closest to the center of any activation zone wins?"):
    // the hand must be inside a zone (distance <= its radius), and of the zones it is inside, the one whose CENTRE is
    // nearest wins. Before: the zone it was relatively deepest in (distance / radius), which on the LEMI handed a hand
    // half way into the big right-slide zone to the small left-slide zone it overlaps.
    float best_d = 1e9f;
    auto consider = [&](Part p, bool have_anchor, Vec3 anchor) {
        const Zone z = zone_of(kind, p);
        if (!z.on) return;
        if (!have_anchor) { seen.push_back({p, z, -1.0f}); return; }
        const Vec3 centre = anchor + rotate(gq, sides::fit(z.off));
        const Vec3 ax = rotate(gq, axis_vec(z.axis)), half{ax.x * z.len * 0.5f, ax.y * z.len * 0.5f, ax.z * z.len * 0.5f};   // RE8-180: the stretched zone's line
        Vec3 a = centre - half, b = centre + half;
        float d = hand != nullptr ? seg_dist(*hand, a, b) : -1.0f, draw_r = z.r;
        bool holds = d <= z.r;
        if (z.shape != nullptr && z.shape->shaped) {   // RE8-370: a zone with nodes: inside = the shape holds the hand; nearest = nearest to its spine
            evph::Vec3 la, lb;
            double lr = 0;
            zoneshape::drawn(z.shape->grip, la, lb, lr);
            a = zonenear::world_of(la, centre, gq); b = zonenear::world_of(lb, centre, gq); draw_r = (float)lr;
            if (hand != nullptr) { const evph::Vec3 l = zonenear::local_of(*hand, centre, gq); d = (float)zoneshape::spine(z.shape->grip, l); holds = z.shape->grip.Holds(l); }
        }
        seen.push_back({p, z, d, centre, true, a, b, anchor, gq, hand != nullptr && holds, draw_r});
        if (hand == nullptr || !z.fitted) return;
        if (holds && d < best_d) { best_d = d; best = p; }
    };
    // 2026-12-01 23:4x: each anchor read FIRST into its own variable. b199/b200 wrote consider(p, joint_at(j, a), a):
    // the arguments are evaluated right to left here, so each zone was measured around the PREVIOUS anchor (the
    // slide's around the world's origin, 99 m away: why the top of the slide never won; the magazine's around the slide).
    Vec3 slide_at{}, mag_at{};
    bool have_slide = joint_at(g.slide, slide_at);
    if (have_slide) slide_at = slide_at + partmove::joint_lag(g.slide);   // 2026-12-14 (RE8-140): the slide as it will be drawn
    if (breech::ours()) have_slide = breech::anchor(slide_at);   // 2026-12-25 (RE8-224): the drum / the barrel's top, as it will be drawn
    const bool have_mag = joint_at(g.magazine, mag_at);
    consider(Part::SLIDE, have_slide, slide_at);
    consider(Part::SLIDE_LEFT, have_slide, slide_at);
    consider(Part::MAG, have_mag, mag_at);
    consider(Part::MAG_HC, have_mag, mag_at);
    auto h = g_holds.find(key(kind.id, Part::GRIP));
    // 2026-12-14 (RE8-140): a pump gun with no kept hold yet: the front grip zone sits on the pump's own joint (rebuild 2
    // has holds for the LEMI only; with no anchor the zone was never there, so the first hold could never be taken)
    // 2026-12-26 (RE8-285 + RE8-287, Tefa: "if the old two handed grip can be used ONLY when no mag is in the gun, please use that"):
    // on a pistol the two-handed zone is there only with the magazine out (or while it is still held): with the magazine in it is
    // not even measured, so it can never be "nearer" than the magazine's bottom, which the hand takes then
    const bool grip_there = kind.shape != gun::Shape::PISTOL || g_docked == Part::GRIP || griprules::may_start({true, reload::mag_seated()});
    if (h != g_holds.end() && grip_there) {
        // F-726 (2026-12-29): on a pistol the zone hangs from the held hand's PALM, which is what the hand is measured by; the long guns'
        // front grips keep the wrist's place, as tuned and worn
        const Vec3 palm = kind.shape == gun::Shape::PISTOL && kind.reload == gun::Reload::MAG ? rotate(h->second.q, Vec3{griprules::PALM_FROM_WRIST_M, 0.0f, 0.0f}) : Vec3{0, 0, 0};
        Vec3 at = rp + rotate(rq, sides::fit(h->second.p + palm));
        Quat turn{0, 0, 0, 1};
        breech::carry_hand(Part::GRIP, at, turn);   // the GM 79's front grip swings with its barrel
        consider(Part::GRIP, true, at);
    }
    else if (kind.pump) consider(Part::GRIP, have_slide, slide_at);
    else {
        // 2026-12-22 (RE8-223, the right hand works the bolt needs LG on the front): a LONG gun with no kept hold yet had
        // no front grip zone at all (no anchor). Now it sits on the gun: FRONT_K of the way from the part's joint to the
        // muzzle; the first LG there keeps "the hand as it came" as that gun's hold, as on a pump gun.
        static unsigned gen = ~0u;
        static MO* muzzle = nullptr;
        if (gen != g.generation) { gen = g.generation; muzzle = jointwriter::joint_by_name(g.transform, L"vfx_muzzle"); if (muzzle == nullptr) muzzle = jointwriter::joint_by_name(g.transform, L"vfx_muzzle1"); }
        Vec3 muzzle_at{};
        const bool have_front = kind.shape == gun::Shape::LONG && have_slide && joint_at(muzzle, muzzle_at);
        const Vec3 d = muzzle_at - slide_at;
        consider(Part::GRIP, have_front, slide_at + Vec3{d.x * FRONT_K, d.y * FRONT_K, d.z * FRONT_K});
    }
    return best;
}

// zones_state.json for the Grip Zones window (its ZoneFile.cs reads it): the gun's number, ONLY the zones this gun has
// (the window shows no other box), each zone's size and how far the real hand is from its middle. Written whole to a
// side file and swapped in, so the window never reads half a file.
void write_state(int gun, const std::vector<Seen>& seen) {
    const float now = now_s();
    if (now - g_state_at < STATE_EVERY_S) return;
    g_state_at = now;
    std::string only, zones;
    for (const auto& z : seen) {
        char buf[160];
        std::snprintf(buf, sizeof buf, "%s{\"key\":\"%s\",\"on\":%s,\"r_cm\":%.1f,\"hand_cm\":%.1f}", zones.empty() ? "" : ",",
                      part_name(z.part), z.zone.fitted ? "true" : "false", z.zone.r * 100.0f, z.hand_m < 0.0f ? -1.0f : z.hand_m * 100.0f);
        zones += buf;
        // the window's own row names (grip-zones-vr ZonesUi.cs): the slide / pump / bolt row is "part"
        only += std::string(only.empty() ? "" : ",") + "\"" + (z.part == Part::SLIDE ? "part" : part_name(z.part)) + "\"";
    }
    // the well (reload.h): where a magazine goes in; its row in the window, the hand's distance from its middle
    Vec3 well_c{}, hand{};
    float well_r = 0.0f, well_d = -1.0f;
    if (gun != 0 && well_now(well_c, well_r, well_d)) {
        char buf[160];
        std::snprintf(buf, sizeof buf, "%s{\"key\":\"well\",\"on\":true,\"r_cm\":%.1f,\"hand_cm\":%.1f}", zones.empty() ? "" : ",",
                      well_r * 100.0f, well_d >= 0.0f ? well_d * 100.0f : real_work(hand) ? dist(hand, well_c) * 100.0f : -1.0f);
        zones += buf;
        only += std::string(only.empty() ? "" : ",") + "\"well\"";
    }
    const std::wstring path = paths::data(L"zones_state.json"), side = path + L".new";
    FILE* f = _wfopen(side.c_str(), L"wb");
    if (f == nullptr) return;
    std::fprintf(f, "{\"gun\":%d,\"only\":[%s],\"spot\":%d,\"zones\":[%s]}\n", gun, only.c_str(), (int)g_docked, zones.c_str());
    std::fclose(f);
    MoveFileExW(side.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

void undock(const char* why) {
    if (g_docked == Part::NONE) return;
    LOGI("%s leftgrip: the %s hand let go of the %s (%s)", TAG, sides::work_hand().word, part_name(g_docked), why);
    g_docked = Part::NONE;
}
} // namespace

const char* part_name(Part p) {
    switch (p) {
    case Part::GRIP: return "grip";
    case Part::SLIDE: return "slide";
    case Part::SLIDE_LEFT: return "slide-left";
    case Part::MAG: return "mag";
    case Part::MAG_HC: return "mag-hc";
    default: return "nothing";
    }
}

void pose() {
    g_target_ok = false;
    g_seen.clear();
    const auto& player = ready::now();
    const auto& g = gun::now();
    const bool lg = grip_held();
    const bool lg_pressed = lg && !g_lg_was;
    g_lg_was = lg;
    if (!player.hands_are_players || g.transform == nullptr || g.kind == nullptr) {
        g_zones_now.clear();
        undock("no gun, or the hands are not the player's");
        write_state(0, {});
        return;
    }
    if (g.generation != g_gun_generation) { g_gun_generation = g.generation; undock("the gun changed"); }
    find_iks(player);
    if (g_ik[0] == nullptr || g_ik[1] == nullptr) return;
    read_files();
    read_zones();
    Vec3 rp{}, lp{};
    Quat rq{}, lq{};
    if (!target_pose(gun_ik(), rp, rq) || !target_pose(work_ik(), lp, lq)) return;   // rp, rq: the gun hand; lp, lq: the work hand
    boltright::gun_hand(rp, rq);   // 2026-12-22 (RE8-223): the rifle is carried by the left hand: the grip's frame is the carried gun's
    gateload::gun_hand(rp, rq);    // 2026-12-25 (RE8-224): ... and the Wolfsbane while the right hand loads it
    if (app_has_hand()) puppet::left_target(lp, lq);   // 2026-12-05: while puppet is on, the hand "as it came" is the app's (puppet.h)
    const std::string gun = g.kind->id;
    Vec3 real{};
    const bool have_real = zone_hand(real);   // F-504: the palm as drawn
    std::vector<Seen> seen;
    Part near_part = nearest(*g.kind, have_real ? &real : nullptr, rp, rq, seen);
    // 2026-12-02 (reload.h): a magazine that is not in the gun cannot be held there
    const bool mag_there = reload::mag_seated();
    if (!mag_there && (near_part == Part::MAG || near_part == Part::MAG_HC)) near_part = Part::NONE;
    if (!mag_there && (g_docked == Part::MAG || g_docked == Part::MAG_HC)) undock("the magazine is not in the gun");
    if (spare::beside() && !app_has_hand()) { near_part = Part::NONE; undock("the spare is in that hand"); }   // 2026-12-30 (RE8-273)
    {   // 2026-12-26 (RE8-285 + RE8-287, griprules.h): one line when a pistol's two-handed grip comes or goes with its magazine
        static int was = -1;
        const int there = g.kind->shape == gun::Shape::PISTOL && !switches::off("griprules") ? (mag_there ? 0 : 1) : -1;
        if (there != was && there >= 0 && was >= 0) LOGI("%s leftgrip: the %s's magazine is %s: the left hand's hold is %s", TAG, g.kind->name, mag_there ? "in" : "out", mag_there ? "the magazine's bottom" : "the two-handed grip");
        was = there;
    }
    g_hand_in = near_part;
    g_seen = seen;
    write_state(gun_number(gun), seen);
    {   // the zones by the window's row names, for Enhanced VR Presence (zones_now())
        g_zones_now.clear();
        for (const auto& z : seen)
            if (z.placed) g_zones_now.push_back({z.part == Part::SLIDE ? "part" : part_name(z.part), z.centre, z.zone.r, z.zone.fitted, z.anchor, z.gq, z.zone.off, z.part != Part::GRIP, z.zone.len, z.zone.shape});
        Vec3 wc{};
        float wr = 0.0f, wd = -1.0f;
        if (well_now(wc, wr, wd)) g_zones_now.push_back({"well", wc, wr, true});
    }
    // THE SPHERES (Tefa 2026-12-01: "spheres please for Grip zone and holster zones"): each live zone of this gun as a
    // sphere riding the gun, from the pool (rule 4), while spheres_on()
    {
        int n = 0;
        for (const auto& z : seen) {
            if (!z.placed || !z.zone.fitted || n >= pool::ZONE_COUNT) continue;
            if (sphere_wanted(z.part == Part::SLIDE ? "part" : part_name(z.part))) {
                const bool shaped = z.nodes() != nullptr;   // RE8-370: drawn as its first link (a tube) or its first node (a sphere)
                const int slot = pool::ball_slot(pool::ZONE_FIRST + n, have_real && (shaped ? z.inside : seg_dist(real, z.a, z.b) < z.zone.r) && see_through());
                if (shaped ? dist(z.a, z.b) > 1e-4f : z.zone.len > 0.0f) pool::tube(slot, z.a, z.b, z.draw_r, colour_of(z.part));   // RE8-180: stretched
                else pool::ball(slot, shaped ? z.a : z.centre, z.draw_r, colour_of(z.part));
            }
            ++n;                                  // a zone keeps its own sphere whichever rows are open
        }
    }
    const bool take = g_take_now && lg;
    const Part asked = g_dock_on;
    const bool from_mag = g_from_mag && asked != Part::NONE;
    g_take_now = false;
    g_from_mag = false;
    g_dock_on = Part::NONE;
    if (!lg) { undock("LG let go"); return; }
    if (asked != Part::NONE && asked != g_docked) undock("it goes to another part");
    // 2026-12-25 (RE8-224): a hand with a case or a round in it takes hold of nothing by its own press (rounds dock when breech.cpp says)
    if (((lg_pressed && !breech::round_in_hand()) || take || asked != Part::NONE) && !breech::hand_busy() && g_docked == Part::NONE) {
        // 2026-12-01 (Tefa: "hand on the high capacity mag too"; then "i would rather just have Grip zones have the
        // different gun parts listed"): the high-capacity magazine is its own zone and hold, live only while fitted
        const Part p = asked != Part::NONE ? asked : near_part;
        if (p != Part::NONE) {
            const std::string k = key(gun, p);
            breech::carry_hand(p, lp, lq, true);   // an open drum or barrel: the hand as it would be with the gun shut, what a hold is kept as
            const char* how = "the kept hold";
            // RE8-353: the magazine under the look of the two-handed grip; and a hand that has just carried the magazine in starts there
            const bool on_mag = p == Part::MAG || p == Part::MAG_HC;
            const auto grip = g_holds.find(key(gun, Part::GRIP));
            g_masked = on_mag && !switches::off("magfollow") && griprules::masked(g.kind->shape == gun::Shape::PISTOL, grip != g_holds.end(), reload::state_code() >= 10);
            const bool carried = from_mag && reload::mag_hand_target(Vec3{0, 0, 0}, lp, lq);
            g_carried_dock = false;
            if (g_masked) {
                g_rel = fitted(grip->second);
                how = "drawn in the two-handed grip";
            } else if (auto it = g_holds.find(k); it != g_holds.end()) {
                g_rel = fitted(it->second);
            } else if (carried) {   // no hold of its own yet: it stays as it carried the magazine in, and that is not kept as one
                const Quat inv = conjugate(rq);
                g_rel = Hold{rotate(inv, lp - rp), qnorm(qmul(inv, lq))};
                g_carried_dock = true;
                how = "as it carried the magazine in";
            } else {   // no hold yet for this gun + part: the hand as it came, kept from now on
                const Quat inv = conjugate(rq);
                g_rel = Hold{asked != Part::NONE && g_dock_at_ok ? g_dock_at : rotate(inv, lp - rp), qnorm(qmul(inv, lq))};
                learn(k, g_rel);
                how = "NEW: the hand as it came, kept";
            }
            g_docked = p;
            {   // the glide's start: the hand as it came, in the right hand target's frame (as g_rel)
                const Quat inv = conjugate(rq);
                g_glide_from = Hold{rotate(inv, lp - rp), qnorm(qmul(inv, lq))};
                g_glide_at = now_s();
            }
            bridge::pulse(sides::work_hand().hand, 0.5f);   // RE8-221: the hand feels it take hold
            LOGI("%s leftgrip: %s took the %s of the %s (%s; glides on over %.2f s)", TAG, sides::work_hand().right() ? "RG" : "LG", part_name(p), g.kind->name, how, GLIDE_S);
        }
    }
    if (g_docked == Part::NONE) return;
    const Hold rel = glided(g_rel);
    g_target_p = rp + rotate(rq, rel.p);
    g_target_q = qnorm(qmul(rq, rel.q));
    {   // 2026-12-14 (RE8-140, partmove.h): on a part with a move the hand rides the part, placed by the move's keys
        Vec3 dp{};
        Quat dq{0, 0, 0, 1};
        if (partmove::hand_shift(g_docked, dp, dq)) { g_target_p = g_target_p + dp; g_target_q = qnorm(qmul(dq, g_target_q)); }
    }
    breech::carry_hand(g_docked, g_target_p, g_target_q);   // 2026-12-25 (RE8-224): the hand rides the drum or the barrel as far as it is open
    g_socket = rotate(conjugate(rq), g_target_p - rp);
    g_target_ok = true;
    jointwriter::ask_hand_target(jointwriter::Owner::LeftGrip, work_ik(), g_target_p, g_target_q);
}

// where the dock asked the hand's IK target to be at this pose() (false = not docked this frame)
bool dock_target(Vec3& p, Quat& q) {
    if (!g_target_ok || g_docked == Part::NONE) return false;
    p = g_target_p; q = g_target_q;
    return true;
}

bool dock_socket(Vec3& s) {
    if (!g_target_ok || g_docked == Part::NONE) return false;
    s = g_socket;
    return true;
}

Part docked() { return g_docked; }
Part hand_in() { return g_hand_in; }
void take_now() { g_take_now = true; }
void dock_on(Part part, const Vec3* at) {
    g_dock_on = part;
    g_dock_at_ok = at != nullptr;
    if (at != nullptr) g_dock_at = *at;
}
void dock_on_mag() { dock_on(gun::now().custom_mag ? Part::MAG_HC : Part::MAG, nullptr); g_from_mag = true; }
bool masked() { return g_masked && (g_docked == Part::MAG || g_docked == Part::MAG_HC); }
bool mag_hold_counts() { return (g_docked == Part::MAG || g_docked == Part::MAG_HC) && !g_masked && !g_carried_dock; }
void release(const char* why) { undock(why); }
void find_hand_iks() { find_iks(ready::now()); }
bool real_work_hand(Vec3& world) { return real_work(world); }
bool controller_work(Vec3& world) { return controller_of(sides::work_hand(), world); }
bool controller_left(Vec3& world) { return controller_of(sides::LEFT, world); }
bool ik_target_work(Vec3& p, Quat& q) { MO* ik = work_ik(); return ik != nullptr && is_managed(ik) && target_pose(ik, p, q); }
bool ik_target_left(Vec3& p, Quat& q) { return g_ik[1] != nullptr && is_managed(g_ik[1]) && target_pose(g_ik[1], p, q); }
bool app_has_hand() { return puppet::on() && !sides::work_hand().right(); }
bool grip_held() { return app_has_hand() ? puppet::lg() : !spare::beside() && bridge::flag(sides::work_hand().grip); }   // (beside: spare.h)
bool room_to_world(const Vec3& room, Vec3& world) { return room_point(room, world); }
bool zone_numbers(const char* key, Vec3& offset, float& radius_m) {
    const auto& g = gun::now();
    if (g.kind == nullptr) return false;
    char num[16];
    std::snprintf(num, sizeof num, "%d", gun_number(g.kind->id));
    bool any = false;
    for (const char* layer : layers(*g.kind, num)) {
        const json::Value* zv = g_zone_file.get(layer);
        zv = zv != nullptr ? zv->get(key) : nullptr;
        if (zv == nullptr || zv->kind != json::Value::OBJ) continue;
        auto num_of = [&](const char* n, float& out) { if (const auto* x = zv->get(n); x != nullptr && x->kind == json::Value::NUM) { out = (float)x->n; any = true; } };
        num_of("x", offset.x); num_of("y", offset.y); num_of("z", offset.z); num_of("r", radius_m);
    }
    return any && radius_m > 0.0f;
}
bool hand_inside(const Vec3& centre, float radius_m) { return hand_inside_line(centre, centre, radius_m); }
bool hand_inside_line(const Vec3& a, const Vec3& b, float radius_m) {
    if (!see_through()) return false;
    Vec3 hand{};
    return real_work(hand) && seg_dist(hand, a, b) < radius_m;
}
bool sphere_wanted(const char* window_key) { return spheres_on() || (!g_open_key.empty() && g_open_key == window_key); }
bool spheres_on() {
    if (g_spheres_file) return true;
    const json::Value* v = g_zone_file.get("_visual");
    const json::Value* show = v != nullptr ? v->get("show") : nullptr;
    return show != nullptr && show->kind == json::Value::BOOL && show->b;
}
bool controller_room(bool right, Vec3& p, Quat& q) {
    if (bridge::flag(right ? bridge::S_RIGHT_ASLEEP : bridge::S_LEFT_ASLEEP)) return false;
    const bridge::Slot at = right ? bridge::S_RIGHT_AT : bridge::S_LEFT_AT, turn = right ? bridge::S_RIGHT_TURN : bridge::S_LEFT_TURN;
    q = {bridge::read_at(turn, 0), bridge::read_at(turn, 1), bridge::read_at(turn, 2), bridge::read_at(turn, 3)};
    if (q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w < 0.5f) return false;
    q = qnorm(q);
    p = {bridge::read_at(at, 0), bridge::read_at(at, 1), bridge::read_at(at, 2)};
    return std::isfinite(p.x);
}
bool controller_world(bool right, Vec3& p, Quat& q) {
    if (bridge::flag(right ? bridge::S_RIGHT_ASLEEP : bridge::S_LEFT_ASLEEP)) return false;
    const bridge::Slot at = right ? bridge::S_RIGHT_AT : bridge::S_LEFT_AT, turn = right ? bridge::S_RIGHT_TURN : bridge::S_LEFT_TURN;
    const Quat rq{bridge::read_at(turn, 0), bridge::read_at(turn, 1), bridge::read_at(turn, 2), bridge::read_at(turn, 3)};
    if (rq.x * rq.x + rq.y * rq.y + rq.z * rq.z + rq.w * rq.w < 0.5f) return false;   // the bridge has no turn for it
    return room_point({bridge::read_at(at, 0), bridge::read_at(at, 1), bridge::read_at(at, 2)}, p) && room_turn(rq, q);
}
MO* ik_gun() { return gun_ik(); }
MO* ik_work() { return work_ik(); }
MO* ik_left() { return g_ik[1]; }
MO* ik_right() { return g_ik[0]; }
const std::vector<ZoneNow>& zones_now() { return g_zones_now; }
bool zone_gap(const Vec3& back, float& gap_m) {
    Vec3 palm{};
    if (g_seen.empty() || !zone_hand(palm)) return false;
    palm = palm - back;
    const bool mag_there = reload::mag_seated();
    bool any = false;
    for (const auto& z : g_seen) {
        if (!z.placed || !z.zone.fitted || (!mag_there && (z.part == Part::MAG || z.part == Part::MAG_HC))) continue;
        const float gap = z.nodes() != nullptr ? (float)z.nodes()->Distance(zonenear::local_of(palm, z.centre, z.gq)) : seg_dist(palm, z.a, z.b) - z.zone.r;
        if (!any || gap < gap_m) gap_m = gap;
        any = true;
    }
    return any;
}
bool zone_place(const std::string& window_key, Vec3& centre, float& r) {
    for (const auto& z : g_zones_now)
        if (z.key == window_key) { centre = z.centre; r = z.r; return true; }
    return false;
}
bool has_hold(const std::string& window_key) {
    const auto& g = gun::now();
    if (g.kind == nullptr) return false;
    const std::string part = window_key == "part" ? part_name(Part::SLIDE) : window_key;
    return g_holds.count(std::string(g.kind->id) + " " + part) > 0;
}

} // namespace vr8::leftgrip
