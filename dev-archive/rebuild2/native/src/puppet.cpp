// puppet.cpp -- see puppet.h
#define _CRT_SECURE_NO_WARNINGS   // the state and learned files use plain C file calls (as leftgrip.cpp does)
#include "puppet.h"

#include "spinestill.h"
#include "steadylight.h"
#include "accuracy.h"
#include "solids.h"

#include "ammo.h"
#include "boltright.h"
#include "breech.h"
#include "gate.h"
#include "bridge.h"
#include "gun.h"
#include "json_mini.h"
#include "jointwriter.h"
#include "approach.h"
#include "zonenear.h"
#include "fingerwall.h"
#include "gunshapes.h"
#include "shells.h"
#include "trigger.h"
#include "bbutton.h"
#include "poolshow.h"
#include "scopelens.h"
#include "fingers.h"
#include "options.h"
#include "tablets.h"
#include "leftgrip.h"
#include "nodock.h"
#include "magrounds.h"
#include "magtune.h"
#include "paths.h"
#include "ready.h"
#include "reload.h"
#include "switches.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <windows.h>

#include "fireclip.h"
#include "handpose.h"
#include "partmove.h"
#include "floormag.h"
#include "rack.h"
#include "gunpick.h"
#include "holsters.h"

namespace vr8::puppet {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float LOOK_S = 0.05f;            // how often evp.json is looked at
constexpr float STALE_S = 2.0f;            // the app has not rewritten it for this long: it is gone, everything off
constexpr float TRACKS_S = 0.05f;          // tracks.json: read again within a twentieth of a second of a change (was a third, 2026-12-06)
constexpr float STATE_S = 0.25f;           // evp_state.json, four times a second
constexpr float C2T_MAX_M = 0.30f;         // a controller further than this from its hand's target is not believed
constexpr float C2T_SAVE_M = 0.005f;       // the kept offset is written again when it moved by this much
constexpr int DEFAULT_STEPS = 60;

struct Pose { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };
struct Said {                              // evp.json as last read
    bool puppet = false, fly = false, lg = false, have_pose = false, fire = false;   // fire: 2026-12-09 (fireclip.h)
    int fire_seq = 0;
    float fire_frame = 0.0f;
    float fire_slow = 0.0f;       // 2026-12-11: PLAY SLOW, percent (0 = a held shot, not a slow one)
    std::string move, cmd, zone;
    std::string show_hand, show_spot;   // 2026-12-16 (RE8-150): "l" / "r" and the spot whose pose that hand is to show
    Vec3 near_dir{0, 0, 0};             // 2026-12-16 (RE8-153): the side the app's hand comes into a zone from (the gun's axes)
    float step = 0.0f;
    int cmd_seq = -1;
    Pose pose;
};
// RE8-107 step 2b (2026-12-06): a track is KEY FRAMES (plan 2026-12-06b, D5); straight between neighbouring keys.
// Tefa: the magazine "going in through the handle at first"; one straight line could not both come up from the
// hand's side and run straight inside the well.
constexpr int MAX_KEYS = 64;
struct Key { float at = 0.0f; Vec3 pos{0, 0, 0}; Vec3 rot{0, 0, 0}; };   // rot: 2026-12-14, degrees about the gun's x y z (a part move's hand)
constexpr float EDGE_INSIDE = 0.995f;   // HAND APPROACH: frame 0 sits this share of the radius out (2026-12-17, b262)
struct Track { int steps = DEFAULT_STEPS; std::vector<Key> keys; bool ok = false; float finish = -1.0f; float travel = 0.0f; };

Said g_said;
bool g_fresh = false;                      // the file is younger than STALE_S
std::filesystem::file_time_type g_said_time{}, g_tracks_time{};
float g_looked = -1000.0f, g_tracks_looked = -1000.0f, g_state_at = -1000.0f;
json::Value g_tracks;
int g_done_seq = -1;
bool g_seq_known = false;
bool g_on = false, g_fly = false;
Pose g_asked;                              // the target asked for at this frame's pose()
bool g_asked_ok = false;
Vec3 g_c2t{0, 0, 0};                       // the controller in its hand target's frame (measured while puppet is off)
bool g_c2t_ok = false, g_c2t_read = false;
Vec3 g_c2t_saved{1000, 0, 0};
MO* g_hand[4]{};                           // L_Hand, R_Hand, L_Shoulder, Neck_0
unsigned g_player_generation = ~0u;
bool g_no_track_told = false;
// step 2c: the zone the app put the hand on, and the hand's turn in the gun's frame taken when it was picked
std::string g_zone_was;
Quat g_zone_turn{0, 0, 0, 1};
bool g_zone_turn_ok = false, g_zone_take = false;

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
Pose mul(const Pose& a, const Pose& b) { return {a.p + rotate(a.q, b.p), qnorm(qmul(a.q, b.q))}; }
Pose inverse(const Pose& a) { const Quat i = conjugate(a.q); return {scaled(rotate(i, a.p), -1.0f), i}; }
Pose rel(const Pose& parent, const Pose& child) { return mul(inverse(parent), child); }
bool finite(const Pose& a) { return std::isfinite(a.p.x) && std::isfinite(a.p.y) && std::isfinite(a.p.z) && std::isfinite(a.q.w) && std::isfinite(a.q.x); }

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }
Call& joint_position() { static Call c("via.Joint", "get_Position", 0); return c; }
Call& joint_rotation() { static Call c("via.Joint", "get_Rotation", 0); return c; }

bool tf_world(MO* tf, Pose& out) {
    if (tf == nullptr || !tf_position().value(tf, &out.p, sizeof out.p) || !tf_rotation().value(tf, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool joint_world(MO* j, Pose& out) {
    if (j == nullptr || !joint_position().value(j, &out.p, sizeof out.p) || !joint_rotation().value(j, &out.q, sizeof out.q)) return false;
    out.q = qnorm(out.q);
    return finite(out);
}
bool gun_world(Pose& out) { return tf_world(gun::now().transform, out); }

float num(const json::Value* v, float dflt) { return v != nullptr && v->kind == json::Value::NUM && std::isfinite(v->n) ? (float)v->n : dflt; }
bool truth(const json::Value* v) { return v != nullptr && ((v->kind == json::Value::BOOL && v->b) || (v->kind == json::Value::NUM && v->n > 0.5)); }
std::string text(const json::Value* v) { return v != nullptr && v->kind == json::Value::STR ? v->s : std::string(); }
bool floats(const json::Value* v, float* out, size_t n) {
    if (v == nullptr || v->kind != json::Value::ARR || v->arr.size() < n) return false;
    for (size_t i = 0; i < n; ++i) {
        if (v->arr[i].kind != json::Value::NUM || !std::isfinite(v->arr[i].n)) return false;
        out[i] = (float)v->arr[i].n;
    }
    return true;
}

// evp.json: read when it changed; its AGE decides whether the app is there at all
void read_said(float now) {
    if (now - g_looked < LOOK_S) return;
    g_looked = now;
    std::error_code ec;
    const auto path = paths::data(L"evp.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { g_fresh = false; return; }
    const float age = std::chrono::duration<float>(std::filesystem::file_time_type::clock::now() - t).count();
    g_fresh = age < STALE_S && age > -60.0f;
    if (t == g_said_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // caught mid-write: the next look gets it
    g_said_time = t;
    Said s;
    s.puppet = truth(v.get("puppet"));
    s.fly = truth(v.get("fly"));
    s.lg = truth(v.get("lg"));
    s.move = text(v.get("move"));
    s.zone = text(v.get("zone"));
    s.cmd = text(v.get("cmd"));
    s.step = num(v.get("step"), 0.0f);
    s.cmd_seq = (int)num(v.get("cmd_seq"), -1.0f);
    s.fire = truth(v.get("fire"));
    s.fire_seq = (int)num(v.get("fire_seq"), 0.0f);
    s.fire_frame = num(v.get("fire_frame"), 0.0f);
    s.fire_slow = num(v.get("fire_slow"), 0.0f);
    if (const json::Value* sh = v.get("show_spot"); sh != nullptr) { s.show_hand = text(sh->get("hand")); s.show_spot = text(sh->get("spot")); }
    float nd[3];
    if (floats(v.get("near_dir"), nd, 3)) s.near_dir = {nd[0], nd[1], nd[2]};
    float f[7];
    if (floats(v.get("pose"), f, 7)) { s.pose = {{f[0], f[1], f[2]}, qnorm({f[3], f[4], f[5], f[6]})}; s.have_pose = true; }
    g_said = s;
}

int gun_number() {
    const auto& g = gun::now();
    if (g.kind == nullptr) return 0;
    const std::string id = g.kind->id;
    return id.size() > 2 && id[0] == 'r' && id[1] == 'i' ? std::atoi(id.c_str() + 2) : 0;
}

// tracks.json: { "3046": { "mag-insert": { "steps": 60, "keys": [ {"at": 0, "pos": [x, y, z]}, {"at": 20, ...},
// {"at": 60, "pos": [0, 0, 0]} ] } } }: where the carried part is on each key frame, metres from its seat in the gun's
// own axes. Written by the app. The file of step 1 ("start" / "end", no "keys") is read as keys at 0 and at "steps".
// Keys are sorted by "at"; a key outside 0..steps or with bad numbers is left out; fewer than two keys = no track.
bool read_track(const json::Value* m, Track& tr) {
    tr = Track{};
    if (m == nullptr || m->kind != json::Value::OBJ) return false;
    tr.steps = std::clamp((int)num(m->get("steps"), (float)DEFAULT_STEPS), 1, 600);
    const json::Value* keys = m->get("keys");
    float a[3], b[3];
    if (keys != nullptr && keys->kind == json::Value::ARR) {
        for (const auto& k : keys->arr) {
            if (tr.keys.size() >= (size_t)MAX_KEYS) break;
            Key key;
            key.at = num(k.get("at"), -1.0f);
            if (key.at < 0.0f || key.at > (float)tr.steps || !floats(k.get("pos"), a, 3)) continue;
            key.pos = {a[0], a[1], a[2]};
            if (floats(k.get("rot"), b, 3)) key.rot = {b[0], b[1], b[2]};
            tr.keys.push_back(key);
        }
        std::sort(tr.keys.begin(), tr.keys.end(), [](const Key& x, const Key& y) { return x.at < y.at; });
    } else if (floats(m->get("start"), a, 3) && floats(m->get("end"), b, 3)) {
        tr.keys.push_back({0.0f, {a[0], a[1], a[2]}});
        tr.keys.push_back({(float)tr.steps, {b[0], b[1], b[2]}});
    }
    tr.ok = tr.keys.size() >= 2;
    const float fin = num(m->get("finish"), -1.0f);           // FINISH FROM HERE (2026-12-06): inside the move only
    tr.finish = fin > 0.0f && fin < (float)tr.steps ? fin : -1.0f;
    tr.travel = std::clamp(num(m->get("travel"), 0.0f), 0.0f, 0.5f);
    return tr.ok;
}

// where the part is at a step: straight between the two keys either side; before the first key / after the last
// it stays on that key
Vec3 track_at(const Track& tr, float step) {
    if (step <= tr.keys.front().at) return tr.keys.front().pos;
    for (size_t i = 1; i < tr.keys.size(); ++i) {
        const Key& a = tr.keys[i - 1];
        const Key& b = tr.keys[i];
        if (step <= b.at) {
            const float span = b.at - a.at;
            const float k = span > 1e-4f ? (step - a.at) / span : 1.0f;
            return a.pos + scaled(b.pos - a.pos, k);
        }
    }
    return tr.keys.back().pos;
}

// one log line per move when tracks.json is read: which keys the mod now goes by
void log_tracks() {
    for (const auto& [gun, moves] : g_tracks.obj) {
        if (moves.kind != json::Value::OBJ) continue;
        for (const auto& [name, m] : moves.obj) {
            Track tr;
            if (!read_track(&m, tr)) { LOGW("%s puppet: gun %s move \"%s\": no usable keys (fewer than two)", TAG, gun.c_str(), name.c_str()); continue; }
            std::string at;
            char one[64];
            for (const auto& k : tr.keys) {
                std::snprintf(one, sizeof one, "%s%.0f (%.0f %.0f %.0f mm)", at.empty() ? "" : ", ", k.at, k.pos.x * 1000.0f, k.pos.y * 1000.0f, k.pos.z * 1000.0f);
                at += one;
            }
            LOGI("%s puppet: gun %s move \"%s\": %zu keys of %d steps: %s%s; %s", TAG, gun.c_str(), name.c_str(), tr.keys.size(), tr.steps, at.c_str(),
                 m.get("keys") != nullptr ? "" : " (read from start / end)", tr.finish > 0.0f ? "the game finishes it from its finish mark" : "no finish mark");
            if (tr.finish > 0.0f) LOGI("%s puppet: gun %s move \"%s\": finish mark at step %.0f", TAG, gun.c_str(), name.c_str(), tr.finish);
        }
    }
}

Track track_of(const std::string& move) {
    const float now = now_s();
    if (now - g_tracks_looked >= TRACKS_S) {
        g_tracks_looked = now;
        std::error_code ec;
        const auto path = paths::data(L"tracks.json");
        const auto t = std::filesystem::last_write_time(path, ec);
        json::Value v;
        if (!ec && t != g_tracks_time && json::load_file(path, v) && v.kind == json::Value::OBJ) {
            g_tracks_time = t;
            g_tracks = std::move(v);
            g_no_track_told = false;
            LOGI("%s puppet: tracks.json read (%zu gun(s))", TAG, g_tracks.obj.size());
            log_tracks();
        }
    }
    Track tr;
    char n[16];
    std::snprintf(n, sizeof n, "%d", gun_number());
    const json::Value* gun = g_tracks.get(n);
    read_track(gun != nullptr ? gun->get(move) : nullptr, tr);
    return tr;
}

// the left hand IK's target in the world for what the app says now
bool target_now(Pose& out) {
    if (!g_on) return false;
    Pose gun{};
    if (!gun_world(gun)) return false;
    if (g_said.have_pose) { out = mul(gun, g_said.pose); return finite(out); }
    if (!g_said.zone.empty()) {   // step 2c: the controller point at the zone's middle
        Vec3 c{};
        float r = 0.0f;
        if (!leftgrip::zone_place(g_said.zone, c, r)) return false;
        out.q = g_zone_turn_ok ? qnorm(qmul(gun.q, g_zone_turn)) : gun.q;
        out.p = c - rotate(out.q, g_c2t_ok ? g_c2t : Vec3{0, 0, 0});
        Vec3 dp{};
        Quat dq{0, 0, 0, 1};
        if (approach::row_of_move(g_said.move) == g_said.zone) {
            // 2026-12-16 (RE8-153, approach.h): HAND APPROACH: the hand on the line from the zone's edge (frame 0) to its
            // middle (the last frame), coming from "near_dir" (the gun's axes; none said: from the gun's left), and
            // shifted by the move's keys at that frame as a real hand that deep in the zone is
            const Track tr = track_of(g_said.move);
            const float steps = (float)std::max(1, tr.steps), step = std::clamp(g_said.step, 0.0f, steps);
            Vec3 dir = length(g_said.near_dir) > 0.01f ? g_said.near_dir : Vec3{1, 0, 0};
            dir = scaled(dir, 1.0f / length(dir));
            // 2026-12-17 (b262): a hair inside the edge at frame 0, so leftgrip's "in the zone" (distance / radius <= 1)
            // never reads it as outside by rounding: the fingers then stay "ready at <zone>" all the way (the reader's catch)
            // 2027-01-01 (RE8-369 / RE8-370, zonenear.h): a row with a grip animation zone (or nodes): from THAT shape's edge to its middle
            Vec3 mid = c;
            float edge = r;
            if (zonenear::app_edge(g_said.zone, dir, mid, edge)) out.p = out.p + (mid - c);
            out.p = out.p + rotate(gun.q, scaled(dir, edge * (1.0f - step / steps) * EDGE_INSIDE));
            Vec3 key_pos{};
            Quat key_rot{0, 0, 0, 1};
            if (tr.ok && track_hand(g_said.move.c_str(), step, key_pos, key_rot)) {
                out.p = out.p + rotate(gun.q, key_pos);
                out.q = qnorm(qmul(qnorm(qmul(qmul(gun.q, key_rot), conjugate(gun.q))), out.q));
            }
            return finite(out);
        }
        // 2026-12-14 (RE8-140): a part with no kept hold: the keys' place on the part (the zone itself rides the part's joint)
        if (partmove::hand_shift_row(g_said.zone, dp, dq, false)) { out.p = out.p + dp; out.q = qnorm(qmul(dq, out.q)); }
        return finite(out);
    }
    if (g_said.move.empty()) return false;
    const Track tr = track_of(g_said.move);
    if (!tr.ok) {
        if (!g_no_track_told) { g_no_track_told = true; LOGW("%s puppet: tracks.json has no move \"%s\" for gun %d: the hand stays the controller's", TAG, g_said.move.c_str(), gun_number()); }
        return false;
    }
    const Vec3 off = track_at(tr, std::clamp(g_said.step, 0.0f, (float)tr.steps));
    return reload::mag_hand_target(off, out.p, out.q) && finite(out);
}

// the controller against its own hand's target, kept from when puppet is off: a puppet hand's "controller" is the
// target moved by this (the zones go by the controller, 7 cm from the drawn hand, measured 2026-12-01)
void read_c2t() {
    if (g_c2t_read) return;
    g_c2t_read = true;
    std::ifstream f(paths::data(L"puppet-learned.txt"));
    std::string what;
    Vec3 v{};
    if (f >> what >> v.x >> v.y >> v.z && what == "c2t" && std::isfinite(v.x) && length(v) < C2T_MAX_M) { g_c2t = v; g_c2t_ok = true; g_c2t_saved = v; }
}
void measure_c2t() {
    if (bridge::flag(bridge::S_LEFT_ASLEEP) || !ready::now().hands_are_players) return;
    Pose t{};
    Vec3 c{};
    if (!leftgrip::ik_target_left(t.p, t.q) || !leftgrip::controller_left(c)) return;
    const Vec3 v = rotate(conjugate(t.q), c - t.p);
    if (!std::isfinite(v.x) || length(v) > C2T_MAX_M) return;
    if (!g_c2t_ok) LOGI("%s puppet: the left controller sits %.3f %.3f %.3f from its hand's target (in the target's own axes)", TAG, v.x, v.y, v.z);
    g_c2t = v;
    g_c2t_ok = true;
    if (length(v - g_c2t_saved) > C2T_SAVE_M) {
        g_c2t_saved = v;
        FILE* f = _wfopen(paths::data(L"puppet-learned.txt").c_str(), L"w");
        if (f != nullptr) { std::fprintf(f, "c2t %.5f %.5f %.5f\n", v.x, v.y, v.z); std::fclose(f); }
    }
}

void write_state() {
    const float now = now_s();
    if (now - g_state_at < STATE_S) return;
    g_state_at = now;
    const auto& player = ready::now();
    if (player.generation != g_player_generation) { g_player_generation = player.generation; g_hand[0] = g_hand[1] = g_hand[2] = g_hand[3] = nullptr; }
    if (player.transform != nullptr) {
        if (g_hand[0] == nullptr) g_hand[0] = jointwriter::joint_by_name(player.transform, L"L_Hand");
        if (g_hand[1] == nullptr) g_hand[1] = jointwriter::joint_by_name(player.transform, L"R_Hand");
        if (g_hand[2] == nullptr) g_hand[2] = jointwriter::joint_by_name(player.transform, L"L_Shoulder");
        if (g_hand[3] == nullptr) g_hand[3] = jointwriter::joint_by_name(player.transform, L"Neck_0");
    }
    std::string out;
    char buf[320];
    auto add_pose = [&](const char* key, bool ok, const Pose& p) {
        if (ok) std::snprintf(buf, sizeof buf, ",\"%s\":[%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f]", key, p.p.x, p.p.y, p.p.z, p.q.x, p.q.y, p.q.z, p.q.w);
        else std::snprintf(buf, sizeof buf, ",\"%s\":null", key);
        out += buf;
    };
    const Track tr = g_said.move.empty() ? Track{} : track_of(g_said.move);
    std::snprintf(buf, sizeof buf, "{\"gun\":%d,\"puppet\":%s,\"fly\":%s,\"app\":%s,\"hands\":%s,\"move\":\"%s\",\"step\":%.2f,\"steps\":%d,\"mag\":%d,\"dock\":%d,\"lg\":%s",
                  gun_number(), g_on ? "true" : "false", g_fly ? "true" : "false", g_fresh ? "true" : "false",
                  player.hands_are_players ? "true" : "false", g_on ? g_said.move.c_str() : "", g_said.step, tr.ok ? tr.steps : 0,
                  reload::state_code(), (int)leftgrip::docked(), leftgrip::grip_held() ? "true" : "false");
    out += buf;
    Pose gun{}, lh{}, rh{}, body{}, cam{}, mag{}, lt{};
    const bool have_gun = gun_world(gun);
    const bool have_lt = leftgrip::ik_target_left(lt.p, lt.q);     // as it stands after the joint writer: what was drawn
    add_pose("gun_w", have_gun, gun);
    add_pose("lhand_w", joint_world(g_hand[0], lh), lh);
    add_pose("rhand_w", joint_world(g_hand[1], rh), rh);
    add_pose("mag_w", joint_world(gun::now().magazine, mag), mag);
    Pose sh{}, neck{};
    add_pose("lshoulder_w", joint_world(g_hand[2], sh), sh);
    add_pose("neck_w", joint_world(g_hand[3], neck), neck);
    std::snprintf(buf, sizeof buf, ",\"hmd_room\":[%.4f,%.4f,%.4f,%.6f,%.6f,%.6f,%.6f]", bridge::read_at(bridge::S_HMD_AT, 0), bridge::read_at(bridge::S_HMD_AT, 1),
                  bridge::read_at(bridge::S_HMD_AT, 2), bridge::read_at(bridge::S_HMD_TURN, 0), bridge::read_at(bridge::S_HMD_TURN, 1),
                  bridge::read_at(bridge::S_HMD_TURN, 2), bridge::read_at(bridge::S_HMD_TURN, 3));
    out += buf;
    add_pose("body_w", tf_world(player.transform, body), body);
    add_pose("cam_w", tf_world(ready::camera_transform(), cam), cam);
    add_pose("ltarget_w", have_lt, lt);
    add_pose("ltarget_gun", have_gun && have_lt, have_gun && have_lt ? rel(gun, lt) : Pose{});
    std::string zl;
    for (const auto& z : leftgrip::zones_now()) {
        char one[200];
        std::snprintf(one, sizeof one, "%s{\"id\":\"%s\",\"w\":[%.5f,%.5f,%.5f],\"r\":%.4f,\"fitted\":%s", zl.empty() ? "" : ",", z.key.c_str(),
                      z.centre.x, z.centre.y, z.centre.z, z.r, z.fitted ? "true" : "false");
        zl += one + zonenear::row_json(z) + "}";   // 2027-01-01: its nodes, its animation zone, where it stands on its part (zonenear.h)
    }
    out += ",\"zone\":\"" + (g_on ? g_said.zone : std::string()) + "\",\"zones\":[" + zl + "]";
    // 2026-12-09: the hand poses (handpose.h: where each hand is, the pose file in use) and FIRE (fireclip.h)
    {   // 2026-12-17 (the app's spot list): the real spots under a shown one, and the show as the mod took it
        std::string sl, sr;
        const bool hl = show_spot(0, sl), hr = show_spot(1, sr);
        out += ",\"lspot_at\":\"" + handpose::spot_at(0) + "\",\"rspot_at\":\"" + handpose::spot_at(1) + "\",\"show\":\"" +
               (hl ? "l:" + sl : hr ? "r:" + sr : std::string()) + "\"";
    }
    out += ",\"lspot\":\"" + handpose::spot(0) + "\",\"rspot\":\"" + handpose::spot(1) + "\",\"lpose\":\"" + handpose::pose_file(0) +
           "\",\"rpose\":\"" + handpose::pose_file(1) + "\"" + fireclip::state_json();
    // 2026-12-11 (the Hand poses tab): the gun's plain name (the pose files are named by it) and the fingers as drawn
    out += ",\"gunname\":\"" + (gun::now().kind != nullptr ? std::string(gun::now().kind->name) : gun::now().id) +
           "\",\"lj\":" + handpose::live_json(0) + ",\"rj\":" + handpose::live_json(1);
    out += shells::state_json() + trigger::state_json() + bbutton::state_json() + tablets::state_json() + options::state_json() + poolshow::state_json();   // 2026-12-19 (RE8-207 / RE8-209)
    out += gunshapes::state_json();    // 2026-12-19 (RE8-198): the gun's own shapes, the picked one, every finger's gap to them
    out += solids::state_json();       // 2026-12-22 (RE8-219 F / RE8-238): the body's and the world's shapes
    out += fingerwall::state_json();   // 2026-12-16 (RE8-164 stage 1): every finger's gap to the other arm
    out += approach::state_json();   // 2026-12-16 (RE8-153): how deep the free left hand is in a zone, the move it is on
    out += magtune::state_json();    // 2026-12-16 (RE8-151 / RE8-152): the magazine-in-hand and spare shifts in use
    out += floormag::state_json();   // 2026-12-22 (RE8-222): the magazine lying on the floor
    out += magrounds::state_json();  // 2026-12-25 (RE8-225): the magazine's rounds: whose look it is, shown or not
    out += boltright::state_json();  // 2026-12-22 (RE8-223): the right hand on the bolt
    out += breech::state_json();     // 2026-12-25 (RE8-224): the drum, the barrel, the cover, the rounds in the hand
    out += rack::state_json();       // 2026-12-22 (RE8-223): a rack due, the rounds kept for it
    out += partmove::state_json();   // 2026-12-14 (RE8-140): the moving part, how far it is pulled, which rows have a move
    out += gunpick::state_json();    // 2026-12-17 (RE8-174): the known guns the case holds (looked at once a second)
    out += std::string(",\"magdraw\":\"") + reload::draw_word() + "\"" + jointwriter::state_json();   // 2026-12-29
    out += fingers::state_json();       // 2026-12-29 (RE8-228)
    out += scopelens::state_json();     // 2026-12-29 (RE8-345)
    out += steadylight::state_json();   // 2026-12-29 (RE8-236)
    out += spinestill::state_json();    // 2026-12-31 (RE8-108)
    out += accuracy::state_json();   // 2026-12-26 (RE8-230): the hold, the speed class, the last shot's angle
    out += holsters::state_json();   // 2026-12-17 (RE8-160): the holster spot the right hand is in
    std::snprintf(buf, sizeof buf, ",\"c2t\":[%.5f,%.5f,%.5f],\"c2t_ok\":%s,\"t\":%.2f}\n", g_c2t.x, g_c2t.y, g_c2t.z, g_c2t_ok ? "true" : "false", now);
    out += buf;
    const std::wstring path = paths::data(L"evp_state.json"), side = path + L".new";
    FILE* f = _wfopen(side.c_str(), L"wb");
    if (f == nullptr) return;
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
    MoveFileExW(side.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}
} // namespace

bool on() { return g_on; }

TrackView track_view(const char* move) {
    const Track tr = track_of(move);
    TrackView v;
    v.ok = tr.ok;
    v.steps = tr.steps;
    v.finish = tr.finish;
    v.travel = tr.travel;
    return v;
}
Vec3 track_point(const char* move, float step) {
    const Track tr = track_of(move);
    return tr.ok ? track_at(tr, std::clamp(step, 0.0f, (float)tr.steps)) : Vec3{0, 0, 0};
}
bool track_hand(const char* move, float step, Vec3& pos, Quat& rot) {
    pos = {0, 0, 0};
    rot = {0, 0, 0, 1};
    const Track tr = track_of(move);
    if (!tr.ok) return false;
    step = std::clamp(step, 0.0f, (float)tr.steps);
    pos = track_at(tr, step);
    auto turn = [](const Key& k) { return handpose::euler_deg_to_quat(k.rot.x, k.rot.y, k.rot.z); };
    if (step <= tr.keys.front().at) { rot = turn(tr.keys.front()); return true; }
    for (size_t i = 1; i < tr.keys.size(); ++i) {
        const Key& a = tr.keys[i - 1];
        const Key& b = tr.keys[i];
        if (step > b.at) continue;
        const float span = b.at - a.at, k = span > 1e-4f ? (step - a.at) / span : 1.0f;
        const Quat qa = turn(a);
        Quat qb = turn(b);
        if (qa.x * qb.x + qa.y * qb.y + qa.z * qb.z + qa.w * qb.w < 0.0f) qb = {-qb.x, -qb.y, -qb.z, -qb.w};
        rot = qnorm({qa.x + (qb.x - qa.x) * k, qa.y + (qb.y - qa.y) * k, qa.z + (qb.z - qa.z) * k, qa.w + (qb.w - qa.w) * k});
        return true;
    }
    rot = turn(tr.keys.back());
    return true;
}
void track_keys(const char* move, std::vector<int>& frames) {
    frames.clear();
    const Track tr = track_of(move);
    if (!tr.ok) return;
    for (const auto& k : tr.keys) frames.push_back((int)std::lround(k.at));
}
bool part_step(std::string& zone, std::string& move, float& step) {
    if (!g_on || g_said.have_pose || g_said.zone.empty() || g_said.move.empty()) return false;
    zone = g_said.zone;
    move = g_said.move;
    step = g_said.step;
    return true;
}
bool move_step(std::string& move, float& step) {
    if (!g_on || g_said.have_pose || !g_said.zone.empty() || g_said.move.empty()) return false;
    move = g_said.move;
    step = g_said.step;
    return true;
}
float track_nearest(const char* move, const Vec3& off, float& dist_m) {
    const Track tr = track_of(move);
    dist_m = 1e9f;
    if (!tr.ok) return 0.0f;
    float best = 0.0f;
    for (size_t i = 1; i < tr.keys.size(); ++i) {   // each straight piece between two keys: the nearest point on it
        const Vec3 a = tr.keys[i - 1].pos, ab = tr.keys[i].pos - a;
        const float len2 = ab.x * ab.x + ab.y * ab.y + ab.z * ab.z;
        const Vec3 ao = off - a;
        float t = len2 > 1e-10f ? (ao.x * ab.x + ao.y * ab.y + ao.z * ab.z) / len2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        const float d = length(off - (a + scaled(ab, t)));
        if (d < dist_m) { dist_m = d; best = tr.keys[i - 1].at + t * (tr.keys[i].at - tr.keys[i - 1].at); }
    }
    return best;
}
// on a zone, the grip is held only where the part has a kept hold: a held grip on a part with none would make the dock
// LEARN the puppet's hand as that part's hold (leftgrip.cpp "the hand as it came, kept")
bool lg() { return g_on && g_said.lg && (g_said.zone.empty() || leftgrip::has_hold(g_said.zone)); }
bool fly() { return g_fly; }
bool show_spot(int side, std::string& spot) {   // side: 0 = left, 1 = right (handpose.h's Hand)
    if (!g_fresh || g_said.show_spot.empty() || g_said.show_hand != (side == 0 ? "l" : "r")) return false;
    spot = g_said.show_spot;
    return true;
}
bool fire_on() { return g_fresh && g_said.fire; }
int fire_seq() { return g_said.fire_seq; }
float fire_frame() { return g_said.fire_frame; }
float fire_slow() { return g_said.fire_slow; }

bool left_target(Vec3& p, Quat& q) {
    Pose t{};
    if (!target_now(t)) return false;
    p = t.p;
    q = t.q;
    return true;
}

bool left_controller(Vec3& world) {
    Pose t{};
    if (!target_now(t)) return false;
    world = t.p + rotate(t.q, g_c2t);
    return std::isfinite(world.x);
}

void frame() {
    const float now = now_s();
    read_c2t();
    read_said(now);
    const auto& g = gun::now();
    const bool was = g_on;
    // on: the app is there and says so, a gun the reload knows is in hand, the hands are the player's, and there is
    // a pose to put the hand on
    g_on = g_fresh && g_said.puppet && g.transform != nullptr && g.kind != nullptr && ready::now().hands_are_players &&
           (g_said.have_pose || !g_said.move.empty() || !g_said.zone.empty());
    g_fly = g_fresh && g_said.fly;
    bridge::write(bridge::S_FLY, g_fly ? 1.0f : 0.0f);
    if (g_on != was) {
        if (g_on) LOGI("%s puppet: ON: the left hand is the app's (%s%s)", TAG, g_said.have_pose ? "a given pose" : !g_said.zone.empty() ? "on the zone " : "the move ",
                       g_said.have_pose ? "" : !g_said.zone.empty() ? g_said.zone.c_str() : g_said.move.c_str());
        else {
            LOGI("%s puppet: off: the left hand is the controller's again (%s)", TAG, !g_fresh ? "the app is gone" : !g_said.puppet ? "the app said so" : "no gun, or the hands are not the player's");
            reload::puppet_seat("the puppet hand is gone");
        }
    }
    if (g_said.zone != g_zone_was) {   // step 2c: another zone picked (or none)
        if (!g_said.zone.empty()) LOGI("%s puppet: the hand onto the zone \"%s\"%s", TAG, g_said.zone.c_str(), leftgrip::has_hold(g_said.zone) ? " (its kept hold)" : " (no kept hold: the hand at its middle)");
        g_zone_was = g_said.zone;
        g_zone_turn_ok = false;
        g_zone_take = !g_said.zone.empty();
    }
    static bool fly_was = false;
    if (g_fly != fly_was) { fly_was = g_fly; LOGI("%s puppet: the fly switch is %s", TAG, g_fly ? "ON: the head does not move the body" : "off"); }
    // the app's commands: once per new number, never one left in a file from before this look
    if (!g_fresh) { g_seq_known = false; return; }
    if (!g_seq_known) { g_seq_known = true; g_done_seq = g_said.cmd_seq; }   // the app just appeared: what its file already holds is old
    if (g_said.cmd_seq != g_done_seq && !g_said.cmd.empty()) {
        g_done_seq = g_said.cmd_seq;
        // 2026-12-17 (RE8-174, Tefa: "under weapons tab i can choose what weapon to have in my hand"): "gun:<item id>" asks
        // the game's weapon change for that gun (gunpick.h); it needs no puppet hand, so it comes before the puppet check
        if (g_said.cmd.rfind("gun:", 0) == 0) gunpick::pick(g_said.cmd.substr(4));
        // 2026-12-25 (RE8-224), for the robot tests only (no button of the app writes it): "rounds:<n>" gives n rounds of the kind the
        // gun in hand takes (a test save has no grenades)
        else if (g_said.cmd.rfind("rounds:", 0) == 0) {
            const int n = std::min(200, std::atoi(g_said.cmd.c_str() + 7));
            if (n > 0) gate::ask(gate::Kind::Reload, [n]() {
                const uint32_t kind = ammo::bullet();
                const int before = ammo::carried();
                const auto got = ammo::add_rounds(kind, n);
                LOGI("%s puppet: rounds: %d of kind %u asked for: %s; carried %d -> %d", TAG, n, kind, got == ammo::Added::OK ? "given" : got == ammo::Added::REFUSED ? "the case REFUSED them" : "NOT MADE", before, ammo::carried());
            });
        }
        // 2026-12-25 (F-592), for the robot tests only: "reloadarm:0" = the left arm during a shotgun's own reload as before the cure
        else if (g_said.cmd.rfind("reloadarm:", 0) == 0) {
            const bool follow = g_said.cmd != "reloadarm:0";
            nodock::follow_reload(follow);
            LOGI("%s puppet: during the game's own reload the left hand %s", TAG, follow ? "follows the reload motion" : "is left as before the cure (test only)");
        }
        else if (!g_on) LOGI("%s puppet: the app asked \"%s\" but puppet is not on: nothing done", TAG, g_said.cmd.c_str());
        else if (g_said.cmd == "take") reload::puppet_take();
        else if (g_said.cmd == "letgo") reload::puppet_seat("the app let go");
    }
}

void pose() {
    g_asked_ok = false;
    if (!g_on) { measure_c2t(); return; }
    if (!g_said.zone.empty() && !g_zone_turn_ok) {   // the hand keeps the turn it has now, in the gun's frame
        Pose gun{}, lt{};
        if (gun_world(gun) && leftgrip::ik_target_left(lt.p, lt.q)) { g_zone_turn = rel(gun, lt).q; g_zone_turn_ok = true; }
    }
    Pose t{};
    if (!target_now(t)) return;
    if (g_zone_take) {   // once per picked zone: let go of what was held, and dock on the new one when it has a kept hold
        g_zone_take = false;
        leftgrip::release("the app picked another zone");
        if (g_said.lg && leftgrip::has_hold(g_said.zone)) leftgrip::take_now();
    }
    g_asked = t;
    g_asked_ok = true;
    leftgrip::find_hand_iks();
    jointwriter::ask_hand_target(jointwriter::Owner::Puppet, leftgrip::ik_left(), t.p, t.q);
}

void after_flush() { write_state(); }

Vec3 near_dir() { return g_on ? g_said.near_dir : Vec3{0, 0, 0}; }   // 2026-12-17: the side in use, for the state file

} // namespace vr8::puppet
