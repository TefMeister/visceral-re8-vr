// posemath.h -- rebuild 2 (2026-12-25, RE8-224): a place and a turn together, and the few sums made with them. Header only, no
// game, so the tests use the same sums as the plugin. (The older parts each keep their own copy of these; new parts use this.)
#pragma once
#include "base.h"

#include <algorithm>
#include <cmath>

namespace vr8::posemath {

struct Pose { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };

inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
inline float smooth(float k) { k = std::clamp(k, 0.0f, 1.0f); return k * k * (3.0f - 2.0f * k); }
// v moved toward `want`, the whole way 0..1 taking `seconds`
inline float toward(float v, float want, float dt, float seconds) {
    const float step = seconds > 1e-4f ? dt / seconds : 1.0f;
    return want > v ? std::min(want, v + step) : std::max(want, v - step);
}
inline Quat qmul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat qnorm(Quat q) {
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}
inline Quat axis_turn(Vec3 axis, float deg) {
    const float n = std::sqrt(dot(axis, axis));
    if (!(n > 1e-6f)) return {0, 0, 0, 1};
    const float h = deg * 3.14159265f / 360.0f, s = std::sin(h) / n;
    return {axis.x * s, axis.y * s, axis.z * s, std::cos(h)};
}
inline Pose mul(const Pose& a, const Pose& b) { return {a.p + rotate(a.q, b.p), qnorm(qmul(a.q, b.q))}; }
inline Pose inverse(const Pose& a) { const Quat i = conjugate(a.q); return {rotate(i, scaled(a.p, -1.0f)), i}; }
inline Pose blend(const Pose& a, const Pose& b, float k) {   // the short way round
    k = std::clamp(k, 0.0f, 1.0f);
    const float s = a.q.x * b.q.x + a.q.y * b.q.y + a.q.z * b.q.z + a.q.w * b.q.w < 0.0f ? -1.0f : 1.0f;
    return {a.p + scaled(b.p - a.p, k),
            qnorm({a.q.x + (s * b.q.x - a.q.x) * k, a.q.y + (s * b.q.y - a.q.y) * k, a.q.z + (s * b.q.z - a.q.z) * k, a.q.w + (s * b.q.w - a.q.w) * k})};
}
// the move that turns everything by `turn` about the point `pivot`
inline Pose about(Vec3 pivot, Quat turn) { return {pivot - rotate(turn, pivot), turn}; }
inline bool finite(const Pose& a) { return std::isfinite(a.p.x) && std::isfinite(a.p.y) && std::isfinite(a.p.z) && std::isfinite(a.q.x) && std::isfinite(a.q.w); }

} // namespace vr8::posemath
