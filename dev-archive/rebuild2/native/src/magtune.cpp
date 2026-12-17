// magtune.cpp -- see magtune.h
#include "magtune.h"

#include "handpose.h"
#include "json_mini.h"
#include "paths.h"
#include "switches.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace vr8::magtune {

namespace {
constexpr float FILE_EVERY_S = 0.5f;
constexpr float MAX_M = 0.30f;             // a shift past this is a file gone wrong: not used

json::Value g_file;
std::filesystem::file_time_type g_time{};
float g_looked = -1000.0f, g_fade = 1.0f;
bool g_have = false;
Place g_last_hold, g_last_spare;           // the shifts last used (for the state file)
std::string g_last_gun;
// 2026-12-17 (the app's step C, the reader's three asks): the turns as the file gave them (degrees) and a count of the
// file's reads, so the app can prove the game took the very file it wrote
float g_last_hold_rot[3] = {}, g_last_spare_rot[3] = {};
int g_reads = 0;

Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
Place mul(const Place& a, const Place& b) { return {a.p + rotate(a.q, b.p), qnorm(qmul(a.q, b.q))}; }

void look() {
    const float now = now_s();
    if (now - g_looked < FILE_EVERY_S) return;
    g_looked = now;
    std::error_code ec;
    const auto path = paths::data(L"magtune.json");
    const auto t = std::filesystem::last_write_time(path, ec);
    if (ec) { if (g_have) { g_have = false; LOGI("%s magtune: magtune.json is gone: no shift", TAG); } return; }
    if (g_have && t == g_time) return;
    json::Value v;
    if (!json::load_file(path, v) || v.kind != json::Value::OBJ) return;   // half written: the next look
    g_time = t;
    g_file = std::move(v);
    g_have = true;
    ++g_reads;
    LOGI("%s magtune: magtune.json read (%zu entr%s)", TAG, g_file.obj.size(), g_file.obj.size() == 1 ? "y" : "ies");
}

bool three(const json::Value* v, float* out) {
    if (v == nullptr || v->kind != json::Value::ARR || v->arr.size() < 3) return false;
    for (int i = 0; i < 3; ++i) {
        if (v->arr[i].kind != json::Value::NUM || !std::isfinite(v->arr[i].n)) return false;
        out[i] = (float)v->arr[i].n;
    }
    return true;
}

// "ri3046_Inventory" -> "3046" (the app's key for a gun)
std::string number_of(const std::string& id) {
    std::string n;
    for (char c : id) { if (c >= '0' && c <= '9') n += c; else if (!n.empty()) break; }
    return n;
}

// the shift named `what` for this gun: its own, else "default"'s, else none
Place shift(const std::string& gun_id, const char* what, float rot_out[3]) {
    Place out;
    rot_out[0] = rot_out[1] = rot_out[2] = 0.0f;
    if (switches::off("magtune")) return out;
    look();
    if (!g_have) return out;
    const json::Value* e = nullptr;
    if (const json::Value* own = g_file.get(number_of(gun_id)); own != nullptr) e = own->get(what);
    if (e == nullptr) if (const json::Value* d = g_file.get("default"); d != nullptr) e = d->get(what);
    if (e == nullptr) return out;
    float p[3], r[3];
    if (three(e->get("pos"), p) && std::fabs(p[0]) <= MAX_M && std::fabs(p[1]) <= MAX_M && std::fabs(p[2]) <= MAX_M) out.p = {p[0], p[1], p[2]};
    if (three(e->get("rot"), r)) { out.q = handpose::euler_deg_to_quat(r[0], r[1], r[2]); rot_out[0] = r[0]; rot_out[1] = r[1]; rot_out[2] = r[2]; }
    return out;
}

// k of a shift: its place scaled, its turn the same part of the way from no turn
Place part_of(const Place& s, float k) {
    if (k >= 0.999f) return s;
    Quat q = s.q;
    if (q.w < 0.0f) q = {-q.x, -q.y, -q.z, -q.w};
    return {{s.p.x * k, s.p.y * k, s.p.z * k}, qnorm({q.x * k, q.y * k, q.z * k, 1.0f + (q.w - 1.0f) * k})};
}
} // namespace

void fade(float k) { g_fade = std::isfinite(k) ? std::clamp(k, 0.0f, 1.0f) : 1.0f; }

Place held(const std::string& gun_id, const Place& measured) {
    g_last_gun = number_of(gun_id);
    g_last_hold = shift(gun_id, "hold", g_last_hold_rot);
    return mul(measured, part_of(g_last_hold, g_fade));
}

Place spare(const std::string& gun_id, const Place& built_in) {
    g_last_gun = number_of(gun_id);   // 2026-12-17: also here, so a spare alone names its gun
    g_last_spare = shift(gun_id, "spare", g_last_spare_rot);
    return mul(built_in, g_last_spare);
}

std::string state_json() {
    char text[480];
    std::snprintf(text, sizeof text, ",\"magtune\":{\"gun\":\"%s\",\"file\":%s,\"reads\":%d,\"fade\":%.2f,\"hold\":[%.4f,%.4f,%.4f],\"spare\":[%.4f,%.4f,%.4f],"
                  "\"hold_rot\":[%.1f,%.1f,%.1f],\"spare_rot\":[%.1f,%.1f,%.1f]}",
                  g_last_gun.c_str(), g_have ? "true" : "false", g_reads, g_fade, g_last_hold.p.x, g_last_hold.p.y, g_last_hold.p.z,
                  g_last_spare.p.x, g_last_spare.p.y, g_last_spare.p.z, g_last_hold_rot[0], g_last_hold_rot[1], g_last_hold_rot[2],
                  g_last_spare_rot[0], g_last_spare_rot[1], g_last_spare_rot[2]);
    return text;
}

} // namespace vr8::magtune
