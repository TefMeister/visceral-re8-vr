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
Vec3 g_wrote_p{};
Quat g_wrote_q{0, 0, 0, 1};
Vec3 g_base_p{};
Quat g_base_q{0, 0, 0, 1};
bool g_wrote = false, g_in_shot = false;
float g_peak_back = 0.0f;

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
} // namespace

void pose() {
    read_file();
    const auto& player = ready::now();
    const auto& g = gun::now();
    float frame = 0.0f;
    const bool shot = player.transform != nullptr && player.hands_are_players && g.transform != nullptr && fireclip::shot(frame);
    if (!shot) {
        if (g_in_shot) { g_in_shot = false; LOGI("%s kick: the shot is over (the gun went %.1f cm back at its furthest)", TAG, g_peak_back); }
        g_wrote = false;
        return;
    }
    if (!g_in_shot) { g_in_shot = true; g_peak_back = 0.0f; }
    std::string number;
    for (char c : g.id) if (c >= '0' && c <= '9') number += c;       // "ri3046_Inventory" -> "3046"
    const Key k = at(keys_for(number), frame);
    if (k.back == 0.0f && k.up == 0.0f && k.pitch == 0.0f) { g_wrote = false; return; }
    leftgrip::find_hand_iks();
    MO* ik = leftgrip::ik_gun();   // the hand that holds the gun (sides.h)
    MO* target = ik != nullptr ? field_obj(ik, "Target") : nullptr;
    Vec3 p{};
    Quat q{}, gq{};
    if (target == nullptr || !tf_position().value(target, &p, sizeof p) || !tf_rotation().value(target, &q, sizeof q) ||
        !tf_rotation().value(g.transform, &gq, sizeof gq) || !std::isfinite(p.x) || !std::isfinite(gq.w)) return;
    // the target as praydog's layer left it; a target that is still what we wrote last frame is not kicked twice
    const bool ours = g_wrote && length(p - g_wrote_p) < 1e-6f;
    if (!ours) { g_base_p = p; g_base_q = q; }
    const Vec3 fwd = rotate(gq, GUN_FORWARD), up = rotate(gq, GUN_UP), right = rotate(gq, GUN_RIGHT);
    const float b = k.back * 0.01f, u = k.up * 0.01f;
    const Vec3 np{g_base_p.x - fwd.x * b + up.x * u, g_base_p.y - fwd.y * b + up.y * u, g_base_p.z - fwd.z * b + up.z * u};
    const float h = PITCH_SIGN * k.pitch * PI / 360.0f, s = std::sin(h);
    const Quat turn{right.x * s, right.y * s, right.z * s, std::cos(h)};
    Quat nq = qmul(turn, g_base_q);
    const float n = std::sqrt(nq.x * nq.x + nq.y * nq.y + nq.z * nq.z + nq.w * nq.w);
    if (n > 1e-6f) { nq.x /= n; nq.y /= n; nq.z /= n; nq.w /= n; }
    if (jointwriter::move_hand_target_now(ik, np, nq)) { g_wrote = true; g_wrote_p = np; g_wrote_q = nq; }
    if (k.back > g_peak_back) g_peak_back = k.back;
}

} // namespace vr8::kick
