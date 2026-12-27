// accuracymath.h -- rebuild 2 (2026-12-26, RE8-230, the port of b114-b178's accuracy.cpp): HANDGUN ACCURACY FROM THE HOLD AND
// THE PLAYER'S SPEED: the sums. No game in this file: native/tests/accuracytest.cpp runs the shipped sums.
//
// Tefa, 2026-11-11: "one handed running is 30%, walking is 50%, standing still is 75%, extra mag in hand, running is 40%,
// walking is 65%, standing still is 85%, both hands on the gun - LG docked on the mag, running is 50%, walking 80%, standing
// still 100%"; the same day: "gripping the gun with an empty hand has 100% no bullet spread accuracy".
//
//      hold \ movement                               running   walking   standing still
//      one hand                                         30        50          75
//      the left hand on the gun, a magazine in it       40        65          85
//      both hands on the gun                            50        80         100
//
// A bullet leaves inside a cone around the clean aim: cone = (1 - percent / 100) * CONE_DEG, a point picked evenly inside it.
// 100 % is dead straight. The game's own scatter is thrown away for these guns (accuracy.cpp says which and how).
#pragma once
#include <cmath>

namespace vr8::accuracymath {

struct V { float x, y, z; };
struct Q { float x, y, z, w; };

enum Hold : int { ONE = 0, MAG = 1, BOTH = 2 };
enum Move : int { RUN = 0, WALK = 1, STILL = 2 };

struct Settings {
    float pct[3][3] = {{30, 50, 75}, {40, 65, 85}, {50, 80, 100}};   // [hold][move]
    float cone_deg = 5.0f;      // the cone's half angle at 0 % (b178's first guess, never worn)
    float walk_mps = 0.30f;     // slower = standing still
    float run_mps = 2.60f;      // from here = running (the game's own: walking 1.66, running 3.43; hurt 1.40 / 2.30: a hurt run is a walk)
    float smooth_s = 0.20f;     // the speed is eased over about this long
};

inline Move move_class(float speed_mps, const Settings& s) { return speed_mps >= s.run_mps ? RUN : speed_mps >= s.walk_mps ? WALK : STILL; }
// on_gun: the left hand holds a part of the gun (docked, LG held); mag_in_hand: a spare or the old magazine is in that hand
inline Hold hold_class(bool on_gun, bool mag_in_hand) { return !on_gun ? ONE : mag_in_hand ? MAG : BOTH; }
// WHICH GUNS (Tefa 2026-12-27, asked "should revolvers get the accuracy rule too?": "yes"): a handgun fed by a magazine, or a revolver
inline bool ruled(bool pistol_shape, bool magazine_fed, bool revolver) { return pistol_shape && (magazine_fed || revolver); }
// does the left hand's hold steady the gun? (Tefa 2026-12-27, asked "does a hand on the slide count as both hands?": "no")
inline bool steadies(bool docked, bool on_slide, bool grip_held) { return docked && !on_slide && grip_held; }
inline float percent(Hold h, Move m, const Settings& s) {
    float p = s.pct[h][m];
    return !(p >= 0.0f) ? 0.0f : p > 100.0f ? 100.0f : p;
}
inline float cone_rad(float percent, const Settings& s) { return (1.0f - percent / 100.0f) * s.cone_deg * 3.14159265f / 180.0f; }

// the speed eased (dt seconds since the last value); a step outside 0.001..0.25 s is not taken
inline float eased_speed(float was, float now_mps, float dt, const Settings& s) {
    if (!(dt > 0.001f) || dt >= 0.25f || !std::isfinite(now_mps)) return dt >= 0.25f ? 0.0f : was;
    float k = dt / (s.smooth_s > 0.001f ? s.smooth_s : 0.001f);
    if (k > 1.0f) k = 1.0f;
    return was + (now_mps - was) * k;
}

inline Q qmul(Q a, Q b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline V rotate(Q q, V v) {
    const float tx = 2 * (q.y * v.z - q.z * v.y), ty = 2 * (q.z * v.x - q.x * v.z), tz = 2 * (q.x * v.y - q.y * v.x);
    return {v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz), v.z + q.w * tz + (q.x * ty - q.y * tx)};
}

// the clean aim: the shortest turn taking +Z onto the (unit) direction d. false = d points straight along -Z (no shortest turn)
inline bool clean_aim(V d, Q& out) {
    const float w = 1.0f + d.z;
    if (!(w > 1e-4f)) return false;
    const float n = std::sqrt(d.y * d.y + d.x * d.x + w * w);
    out = {-d.y / n, d.x / n, 0.0f, w / n};
    return true;
}
// a bullet's turn: the clean aim, then a point picked evenly inside the cone (u1, u2 in 0..1: two random numbers)
inline Q scattered(Q clean, float cone, float u1, float u2) {
    const float theta = cone * std::sqrt(u1 < 0 ? 0 : u1 > 1 ? 1 : u1), phi = u2 * 6.2831853f;
    const float s = std::sin(theta * 0.5f);
    return qmul(clean, Q{std::cos(phi) * s, std::sin(phi) * s, 0.0f, std::cos(theta * 0.5f)});
}
// the angle between a turn's own forward (+Z) and the direction d, radians
inline float off_aim(Q q, V d) {
    const V f = rotate(q, V{0, 0, 1});
    float c = f.x * d.x + f.y * d.y + f.z * d.z;
    c = c > 1 ? 1 : c < -1 ? -1 : c;
    return std::acos(c);
}

} // namespace vr8::accuracymath
