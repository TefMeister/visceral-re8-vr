// roomscreen.h -- rebuild 2 (2026-12-29): the sums a "room screen" needs (Tefa's name: it stays put in front of the player, it does not follow the
// head): a place and three axes in the bridge's room space, turned into a place and a turn in the game's world. Moved out of tablets.cpp
// unchanged but for the screen's own "up" (the weapon cards stand upright, the options screen leans towards the eyes); used by tablets.cpp and options.cpp.
#pragma once
#include "base.h"
#include "leftgrip.h"

#include <cmath>

namespace vr8::roomscreen {

inline Vec3 scaled(Vec3 v, float k) { return {v.x * k, v.y * k, v.z * k}; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline Vec3 unit(Vec3 v) { const float n = length(v); return n > 1e-6f ? scaled(v, 1.0f / n) : Vec3{0, 0, 1}; }

// the turn whose x, y and z axes are the three unit vectors (a right-handed set)
inline Quat from_axes(Vec3 x, Vec3 y, Vec3 z) {
    const float t = x.x + y.y + z.z;
    Quat q{};
    if (t > 0.0f) { const float s = std::sqrt(t + 1.0f) * 2.0f; q = {(y.z - z.y) / s, (z.x - x.z) / s, (x.y - y.x) / s, 0.25f * s}; }
    else if (x.x > y.y && x.x > z.z) { const float s = std::sqrt(1.0f + x.x - y.y - z.z) * 2.0f; q = {0.25f * s, (y.x + x.y) / s, (z.x + x.z) / s, (y.z - z.y) / s}; }
    else if (y.y > z.z) { const float s = std::sqrt(1.0f + y.y - x.x - z.z) * 2.0f; q = {(y.x + x.y) / s, 0.25f * s, (z.y + y.z) / s, (z.x - x.z) / s}; }
    else { const float s = std::sqrt(1.0f + z.z - x.x - y.y) * 2.0f; q = {(z.x + x.z) / s, (z.y + y.z) / s, 0.25f * s, (x.y - y.x) / s}; }
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return n > 1e-6f ? Quat{q.x / n, q.y / n, q.z / n, q.w / n} : Quat{0, 0, 0, 1};
}

// a room point and the room's axes there, in the world (the room may be turned and moved against the world)
inline bool to_world(const Vec3& room, const Vec3& right, const Vec3& up, const Vec3& toward, Vec3& at, Quat& turn) {
    Vec3 wx{}, wy{}, wz{};
    if (!leftgrip::room_to_world(room, at) || !leftgrip::room_to_world(room + right, wx) ||
        !leftgrip::room_to_world(room + up, wy) || !leftgrip::room_to_world(room + toward, wz)) return false;
    turn = from_axes(unit(wx - at), unit(wy - at), unit(wz - at));
    return std::isfinite(turn.w);
}

} // namespace vr8::roomscreen
