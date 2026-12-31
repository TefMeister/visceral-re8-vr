// kick.cpp -- see kick.h
#include "kick.h"

#include "base.h"
#include "fireclip.h"
#include "gun.h"
#include "jointwriter.h"
#include "json_mini.h"
#include "leftgrip.h"
#include "paths.h"
#include "ready.h"
#include "spare.h"
#include "sparefire.h"
#include "sparerule.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace vr8::kick {

namespace {
// ---- the named numbers ------------------------------------------------------------------------------------------
constexpr float FILE_EVERY_S = 0.25f;
constexpr float BACK_MAX_CM = 15.0f, UP_MAX_CM = 10.0f, PITCH_MAX_DEG = 45.0f;
constexpr float PI = 3.14159265358979f;
// AXIS: the gun object's own axes in the world, as the kick uses them (set after the first picture, 2026-12-11)
constexpr Vec3 GUN_FORWARD{0.0f, 0.0f, 1.0f};
constexpr Vec3 GUN_UP{0.0f, 1.0f, 0.0f};
constexpr Vec3 GUN_RIGHT{1.0f, 0.0f, 0.0f};
constexpr float PITCH_SIGN = -1.0f;        // a turn about the gun's right axis by this sign lifts the muzzle

struct Key { float frame, back, up, pitch; };
// the built-in kick for a gun with no keys anywhere: out in two frames, back by frame ten
const std::vector<Key> BUILT_IN = {{0, 0, 0, 0}, {2, 2.5f, 0.6f, 7.0f}, {10, 0, 0, 0}};
std::map<std::string, std::vector<Key>> g_keys;   // "default", "3046", ...
float g_file_at = -100.0f;
std::filesystem::file_time_type g_stamp{};
bool g_file_seen = false;
struct Kicked {                                    // one hand's kick
    Vec3 wrote_p{}, base_p{};
    Quat wrote_q{0, 0, 0, 1}, base_q{0, 0, 0, 1};
    bool wrote = false, in_shot = false;
    float peak_back = 0.0f;
};
Kicked g_right, g_left;                            // the gun in the right hand; the spare in the left one (2026-12-30, RE8-273)

Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
Call& tf_rotation() { static Call c("via.Transform", "get_Rotation", 0); return c; }

void read_file() {
    const float now = now_s();
    if (now - g_file_at < FILE_EVERY_S) return;
    g_file_at = now;
    const std::wstring path = paths::data(L"kick.json");
    std::error_code ec;
    const auto stamp = std::filesystem::last_write_time(path, ec);
    if (ec) { if (g_file_seen) { g_file_seen = false; g_keys.clear(); } return; }
    if (g_file_seen && stamp == g_stamp) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // half written: the last good keys stand
    g_stamp = stamp;
    g_file_seen = true;
    std::map<std::string, std::vector<Key>> fresh;
    for (const auto& [name, entry] : v.obj) {
        const json::Value* keys = entry.get("keys");
        if (keys == nullptr || keys->kind != json::Value::ARR) continue;
        std::vector<Key> list;
        for (const auto& k : keys->arr) {
            if (k.kind != json::Value::ARR || k.arr.size() < 4) continue;
            Key key{(float)k.arr[0].n, (float)k.arr[1].n, (float)k.arr[2].n, (float)k.arr[3].n};
            if (!std::isfinite(key.frame) || !std::isfinite(key.back) || !std::isfinite(key.up) || !std::isfinite(key.pitch)) continue;
            key.back = std::clamp(key.back, -BACK_MAX_CM, BACK_MAX_CM);
            key.up = std::clamp(key.up, -UP_MAX_CM, UP_MAX_CM);
            key.pitch = std::clamp(key.pitch, -PITCH_MAX_DEG, PITCH_MAX_DEG);
            list.push_back(key);
        }
        std::sort(list.begin(), list.end(), [](const Key& a, const Key& b) { return a.frame < b.frame; });
        if (!list.empty()) fresh[name] = list;
    }
    g_keys = fresh;
    LOGI("%s kick: kick.json read: keys for %d gun(s)", TAG, (int)g_keys.size());
}

const std::vector<Key>& keys_for(const std::string& gun_number) {
    if (auto it = g_keys.find(gun_number); it != g_keys.end()) return it->second;
    if (auto it = g_keys.find("default"); it != g_keys.end()) return it->second;
    return BUILT_IN;
}

Key at(const std::vector<Key>& keys, float frame) {
    if (keys.empty() || frame <= keys.front().frame) return keys.empty() ? Key{} : Key{frame, 0, 0, 0};
    for (size_t i = 1; i < keys.size(); ++i) {
        if (frame > keys[i].frame) continue;
        const Key& a = keys[i - 1];
        const Key& b = keys[i];
        const float t = b.frame > a.frame ? (frame - a.frame) / (b.frame - a.frame) : 1.0f;
        return {frame, a.back + (b.back - a.back) * t, a.up + (b.up - a.up) * t, a.pitch + (b.pitch - a.pitch) * t};
    }
    return Key{frame, 0, 0, 0};                    // past the last key: the gun is back
}

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

// `shot`: a shot of the gun with that body is on, its clip on `frame`; ik: the IK of the hand that holds it
void kick_hand(Kicked& h, bool shot, float frame, MO* gun_transform, const std::string& number, MO* (*hand_ik)()) {
    if (!shot) {
        if (h.in_shot) { h.in_shot = false; LOGI("%s kick: the shot is over (the gun went %.1f cm back at its furthest%s)", TAG, h.peak_back, &h == &g_left ? ", the spare" : ""); }
        h.wrote = false;
        return;
    }
    if (!h.in_shot) { h.in_shot = true; h.peak_back = 0.0f; }
    const Key k = at(keys_for(number), frame);
    if (k.back == 0.0f && k.up == 0.0f && k.pitch == 0.0f) { h.wrote = false; return; }
    leftgrip::find_hand_iks();
    MO* ik = hand_ik();
    MO* target = ik != nullptr ? field_obj(ik, "Target") : nullptr;
    Vec3 p{};
    Quat q{}, gq{};
    if (target == nullptr || !tf_position().value(target, &p, sizeof p) || !tf_rotation().value(target, &q, sizeof q) ||
        !tf_rotation().value(gun_transform, &gq, sizeof gq) || !std::isfinite(p.x) || !std::isfinite(gq.w)) return;
    // the target as praydog's layer left it; a target that is still what we wrote last frame is not kicked twice
    const bool ours = h.wrote && length(p - h.wrote_p) < 1e-6f;
    if (!ours) { h.base_p = p; h.base_q = q; }
    const Vec3 fwd = rotate(gq, GUN_FORWARD), up = rotate(gq, GUN_UP), right = rotate(gq, GUN_RIGHT);
    const float b = k.back * 0.01f, u = k.up * 0.01f;
    const Vec3 np{h.base_p.x - fwd.x * b + up.x * u, h.base_p.y - fwd.y * b + up.y * u, h.base_p.z - fwd.z * b + up.z * u};
    const float half = PITCH_SIGN * k.pitch * PI / 360.0f, s = std::sin(half);
    const Quat turn{right.x * s, right.y * s, right.z * s, std::cos(half)};
    Quat nq = qmul(turn, h.base_q);
    const float n = std::sqrt(nq.x * nq.x + nq.y * nq.y + nq.z * nq.z + nq.w * nq.w);
    if (n > 1e-6f) { nq.x /= n; nq.y /= n; nq.z /= n; nq.w /= n; }
    if (jointwriter::move_hand_target_now(ik, np, nq)) { h.wrote = true; h.wrote_p = np; h.wrote_q = nq; }
    if (k.back > h.peak_back) h.peak_back = k.back;
}

std::string digits(const std::string& id) {        // "ri3046_Inventory" -> "3046"
    std::string number;
    for (char c : id) if (c >= '0' && c <= '9') number += c;
    return number;
}
} // namespace

void pose() {
    read_file();
    const auto& player = ready::now();
    const auto& g = gun::now();
    const auto& s = spare::now();
    const bool in_play = player.transform != nullptr && player.hands_are_players;
    float frame = 0.0f;
    const bool right = in_play && gun::in_right() && fireclip::shot(frame);
    kick_hand(g_right, right, frame, g.transform, digits(g.id), g.left ? leftgrip::ik_left : leftgrip::ik_right);   // (left: RE8-274)
    const int i = sparerule::index_of(s.item);
    const bool left = in_play && s.out && i >= 0 && sparefire::shot(frame);
    kick_hand(g_left, left, frame, s.transform, i >= 0 ? digits(sparerule::PISTOLS[i].number) : std::string(), leftgrip::ik_left);
}

} // namespace vr8::kick
