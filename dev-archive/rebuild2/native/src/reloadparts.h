// reloadparts.h -- part of reload.cpp, split off unchanged on 2026-12-06 (move only; reload.cpp had reached 794 of
// the 800 lines the build allows). The named numbers, the states, Pose and the small maths.
// 2026-12-29: in the NAMED namespace "own", never an anonymous one. reload.cpp was split in three that day while the types here still sat in an
// anonymous namespace: a shared "inline St g_st" then has a type private to each file, so each file got ITS OWN copy: the frame knew the magazine
// was in the hand, the drawing step read "seated" for ever and the magazine stayed drawn on the gun. It compiled and every self-test passed.
// tools/build.sh refuses a header with an anonymous namespace since.
#pragma once
#include "switches.h"   // for reload.cpp, which stands at the size limit (its split is a board row)
#include "base.h"

#include <cmath>

namespace vr8::reload::own {
// ---- the named numbers -----------------------------------------------------------------------------------------
constexpr float WELL_CM = 7.0f;            // a magazine in the hand this near its seat goes in (reload.txt, 1st number), used only
                                           // when zones.json names no "well" for the gun. With one (Tefa's tuned b178 numbers: the
                                           // LEMI's is 9 cm big, 12.5 cm under the seat: the bottom of the grip) the well is that
                                           // zone, moved and sized in the Grip Zones window.
constexpr float PULL_OUT_CM = 8.0f;        // a released magazine pulled this far from its seat is out (2nd number)
constexpr float POUCH_CM[4] = {-20.0f, -62.0f, 2.0f, 15.0f};   // the pouch from the headset: right, up, forward; its size
                                           // (b178's left hip spot, RE2's numbers; reload.txt, 3rd to 6th number)
constexpr float POUCH_LEAVE_K = 1.45f;     // inside until this many sizes away (no flicker at the edge)
constexpr float ARM_EXTRA_M = 0.03f;       // a magazine that came out must leave the well by this much before the well takes it again
constexpr float INSERT_S = 0.25f;          // a magazine's way up into the gun
constexpr float DWELL_S = 0.20f;           // after the spare went in by itself the hand stays under it this long
constexpr float FALL_S = 1.6f;             // a dropped magazine is drawn falling this long, then it is gone (0.8 until 2026-12-26: a throw upward needs 0.9 s to land, RE8-293)
constexpr float GRAVITY = 9.8f;
constexpr float GONE_SCALE = 0.001f;       // a magazine that is out of the gun and not in a hand: drawn at no size
constexpr int RESTORE_FRAMES = 3;          // a seated magazine's own pose is written this many frames, then left to the game
constexpr float FILE_EVERY_S = 0.5f;          // 2.0 until 2026-12-11: the Holsters tab tunes the pouch live
constexpr float SPARE_OFF_M[3] = {0.03f, 0.0f, 0.0f};   // the second place in the palm, in the magazine's own axes (b178 mag2.json)
// a magazine in the left hand before this gun's own hold is known: b178's MAG_HOLD (offset m; yaw, pitch, roll deg)
constexpr float DEFAULT_HOLD[6] = {0.104f, -0.039f, 0.053f, 100.5f, -11.5f, 131.5f};
constexpr int MAX_LINES = 600;

enum class St { SEATED, PULLED, IN_HAND, FALLING, NOMAG, INSERT, GUIDED, FINISH };
enum class Extra { NONE, SPARE, OLD };
struct Pose { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

// ---- small maths -----------------------------------------------------------------------------------------------
inline Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
inline float dist(Vec3 a, Vec3 b) { return length(a - b); }
inline Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
inline Pose mul(const Pose& a, const Pose& b) { return {a.p + rotate(a.q, b.p), qnorm(qmul(a.q, b.q))}; }   // b seen from a's parent
inline Pose inverse(const Pose& a) { const Quat i = conjugate(a.q); return {scaled(rotate(i, a.p), -1.0f), i}; }
inline Pose rel(const Pose& parent, const Pose& child) { return mul(inverse(parent), child); }                // child in parent's frame
inline Pose mix(const Pose& a, const Pose& b, float k) {
    Quat bq = b.q;
    if (a.q.x * bq.x + a.q.y * bq.y + a.q.z * bq.z + a.q.w * bq.w < 0.0f) bq = {-bq.x, -bq.y, -bq.z, -bq.w};
    return {a.p + scaled(b.p - a.p, k),
            qnorm({a.q.x + (bq.x - a.q.x) * k, a.q.y + (bq.y - a.q.y) * k, a.q.z + (bq.z - a.q.z) * k, a.q.w + (bq.w - a.q.w) * k})};
}
inline Quat from_ypr(float yaw, float pitch, float roll) {   // about Z, then Y, then X, degrees (b178 reload_pose.cpp)
    const float d = 3.14159265f / 360.0f;
    const Quat qz{0, 0, std::sin(yaw * d), std::cos(yaw * d)}, qy{0, std::sin(pitch * d), 0, std::cos(pitch * d)}, qx{std::sin(roll * d), 0, 0, std::cos(roll * d)};
    return qnorm(qmul(qmul(qz, qy), qx));
}
inline bool finite(const Pose& a) { return std::isfinite(a.p.x) && std::isfinite(a.p.y) && std::isfinite(a.p.z) && std::isfinite(a.q.w) && std::isfinite(a.q.x); }
} // namespace vr8::reload::own
