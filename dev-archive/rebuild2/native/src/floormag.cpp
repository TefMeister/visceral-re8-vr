// floormag.cpp -- see floormag.h
#include "floormag.h"

#include "bridge.h"
#include "gun.h"
#include "leftgrip.h"
#include "paths.h"
#include "pool.h"
#include "ready.h"
#include "switches.h"
#include "throwmath.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace vr8::floormag {

namespace {
// floormag.txt in the data folder (read again every 2 s), four numbers: the lift above the floor in cm, how long it
// lies in seconds, laid on its side 1 / as it fell 0, the magazine joint's long axis 0 x / 1 y / 2 z
float g_set[4] = {3.0f, 60.0f, 1.0f, 1.0f};   // 3 cm: at 1.5 it sank into the church's carpet, at 3 it lies on it [seen 2026-12-22, simulator picture]
float g_set_at = -10.0f;
#define LIE_S (g_set[1])
#define LIFT_M (g_set[0] * 0.01f)
constexpr int LYING = 3;                // as many as the pool keeps copies for (one per gun met in the scene)
constexpr int MAX_LINES = 40;

struct Lying {
    MO* gun_object = nullptr;   // compared only, never called
    Vec3 p{};
    Quat q{0, 0, 0, 1};
    int rounds = 0;
    float since = -1.0f;
};
Lying g_lying[LYING];
unsigned g_generation = ~0u;
int g_lines = 0, g_landed = 0;
float g_floor_y = 0.0f;
bool g_floor_ok = false;

float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}

// the floor: the height of the player's own object, which stands on the game's floor. (The play space's floor, the
// bridge's room point 0,0,0, was tried first and lies 9 cm UNDER it in the church save: the magazine lay there unseen
// [measured 2026-12-22, simulator: body -34.331, room floor -34.421].)
Call& tf_position() { static Call c("via.Transform", "get_Position", 0); return c; }
void read_settings() {
    const float now = now_s();
    if (now - g_set_at < 2.0f) return;
    g_set_at = now;
    FILE* f = _wfopen(paths::data(L"floormag.txt").c_str(), L"r");
    if (f == nullptr) return;
    float v[4];
    const int n = std::fscanf(f, "%f %f %f %f", &v[0], &v[1], &v[2], &v[3]);
    std::fclose(f);
    if (n != 4 || std::memcmp(v, g_set, sizeof v) == 0) return;
    std::memcpy(g_set, v, sizeof v);
    LOGI("%s floormag: floormag.txt: %.1f cm above the floor, lies %.0f s, %s, long axis %s", TAG, g_set[0], g_set[1], g_set[2] > 0.5f ? "laid on its side" : "as it fell", g_set[3] < 0.5f ? "x" : g_set[3] < 1.5f ? "y" : "z");
}

bool floor_now() {
    Vec3 w{};
    MO* tf = ready::now().transform;
    g_floor_ok = tf != nullptr && tf_position().value(tf, &w, sizeof w) && std::isfinite(w.y);
    if (g_floor_ok) g_floor_y = w.y;
    return g_floor_ok;
}

// the turn that lays the magazine on its side: its long axis brought level by the shortest way
Quat laid_flat(const Quat& q) {
    if (g_set[2] <= 0.5f) return q;
    const Vec3 a = rotate(q, g_set[3] < 0.5f ? Vec3{1, 0, 0} : g_set[3] < 1.5f ? Vec3{0, 1, 0} : Vec3{0, 0, 1});
    Vec3 h{a.x, 0.0f, a.z};
    const float hl = length(h);
    if (hl < 0.05f) h = Vec3{1, 0, 0};   // it fell standing straight up: any level way
    else h = Vec3{h.x / hl, 0.0f, h.z / hl};
    const Vec3 axis = cross(a, h);
    const float s = length(axis), c = dot(a, h);
    if (s < 1e-5f) return q;
    const float half = 0.5f * std::atan2(s, c);
    const float k = std::sin(half) / s;
    return qnorm(qmul(Quat{axis.x * k, axis.y * k, axis.z * k, std::cos(half)}, q));
}
} // namespace

bool reached(const Vec3& world) {
    if (switches::off("floormag") || !floor_now()) return false;
    return world.y <= g_floor_y + LIFT_M;
}

void land(const Vec3& world, const Quat& turn, int rounds) {
    const gun::Now& g = gun::now();
    if (g.object == nullptr || !floor_now() || !std::isfinite(world.x) || !std::isfinite(turn.w)) return;
    Lying* l = nullptr;
    for (Lying& k : g_lying) if (k.gun_object == g.object) l = &k;                       // this gun's own place
    for (Lying& k : g_lying) if (l == nullptr && k.since < 0.0f) l = &k;                 // else a free one
    if (l == nullptr) { l = &g_lying[0]; for (Lying& k : g_lying) if (k.since < l->since) l = &k; }   // else the oldest
    l->gun_object = g.object;
    l->p = Vec3{world.x, g_floor_y + LIFT_M, world.z};
    l->q = laid_flat(qnorm(turn));
    l->rounds = rounds;
    l->since = now_s();
    ++g_landed;
    if (g_lines++ < MAX_LINES)
        LOGI("%s floormag: the %s's magazine lies on the floor at %.2f %.2f %.2f (the floor is at %.2f; #%d; it stays %.0f s; the second copy is %s)", TAG,
             g.kind != nullptr ? g.kind->name : "gun", l->p.x, l->p.y, l->p.z, g_floor_y, g_landed, LIE_S, pool::mag_copy_ready(1) ? "ready" : "NOT made yet: nothing is drawn");
}

// RE8-293 (2026-12-26): the left controller's way through the game world, for a magazine thrown away (throwmath.h)
throwmath::Swing g_swing;
int g_throws = 0;
Vec3 g_last_throw{};

Vec3 throw_speed() {
    if (switches::off("floormag") || switches::off("magthrow")) return Vec3{0, 0, 0};
    const throwmath::V v = g_swing.speed();
    g_last_throw = Vec3{v.x, v.y, v.z};
    if (v.x != 0.0f || v.y != 0.0f || v.z != 0.0f) {
        ++g_throws;
        if (g_lines++ < MAX_LINES) LOGI("%s floormag: the magazine is thrown: it leaves the hand at %.1f m/s (%.1f %.1f %.1f)", TAG, length(g_last_throw), v.x, v.y, v.z);
    }
    return g_last_throw;
}

void pose() {
    if (switches::off("floormag")) return;
    {   // the hand's place every picture (the controller itself, never the app's hand); asleep or not known = forgotten
        Vec3 hand{};
        if (!bridge::flag(bridge::S_LEFT_ASLEEP) && leftgrip::controller_left(hand)) g_swing.add({hand.x, hand.y, hand.z}, now_s());
        else g_swing.forget();
    }
    read_settings();
    const auto& player = ready::now();
    if (player.generation != g_generation) {   // another scene: what lay there is gone with it
        g_generation = player.generation;
        for (Lying& k : g_lying) k = Lying{};
    }
    const gun::Now& g = gun::now();
    if (g.kind != nullptr && g.kind->reload == gun::Reload::MAG && g.magazine != nullptr) pool::want_mag_copy(1);
    const float now = now_s();
    for (Lying& k : g_lying) {
        if (k.since < 0.0f) continue;
        if (now - k.since > LIE_S) { k = Lying{}; continue; }
        pool::mag_copy(k.p, k.q, k.rounds, 1, k.gun_object);
    }
}

std::string state_json() {
    int n = 0;
    const Lying* last = nullptr;
    for (const Lying& k : g_lying) if (k.since >= 0.0f) { ++n; if (last == nullptr || k.since > last->since) last = &k; }
    char text[320];
    std::snprintf(text, sizeof text, ",\"floormag\":{\"n\":%d,\"landed\":%d,\"copy\":%s,\"floor_y\":%.3f,\"at\":[%.3f,%.3f,%.3f],\"throws\":%d,\"throw_v\":[%.2f,%.2f,%.2f]}", n, g_landed,
                  pool::mag_copy_ready(1) ? "true" : "false", g_floor_ok ? g_floor_y : 0.0f, last ? last->p.x : 0.0f, last ? last->p.y : 0.0f, last ? last->p.z : 0.0f,
                  g_throws, g_last_throw.x, g_last_throw.y, g_last_throw.z);
    return text;
}

} // namespace vr8::floormag
