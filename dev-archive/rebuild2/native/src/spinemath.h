// spinemath.h -- rebuild 2 (2026-12-31, RE8-108): THE STOMACH STILL, AND NOTHING ABOVE IT MOVED. No game call in here (tests/spinetest.cpp).
//
// The game turns the lowest spine bone toward the view by half the head's angle off the body and the bone above it back by as much, so the
// belly and the coat follow the head. Taking that half angle out of both bones was tried twice (2026-11-26, 2026-11-29) and made the gun
// wobble (RE8-101): the two turns are about two different up lines, so about a degree was left over, and the arms hung on it.
//
// Here only the LOWER bone is turned. The bone above it is not turned "back" by an angle: it is PUT WHERE IT WAS IN THE WORLD, place and
// turn, worked out from the lower bone's old and new stand. So whatever the angle is, right or wrong, early or late, everything that hangs
// on the upper bone (chest, arms, hands, gun, neck) stands exactly where it stood: there is nothing left over to carry it.
#pragma once
#include "posemath.h"

namespace vr8::spinemath {
using posemath::Pose;

// `lower`: the lower bone's turn on the hip as the motion left it; `upper`: the bone above, its place and turn on the lower one.
// `angle` radians about the hip's up line are taken out of the lower bone.
struct Still { Quat lower{0, 0, 0, 1}; Pose upper; };
inline Still still(Quat lower, const Pose& upper, float angle) {
    const float h = -0.5f * angle;
    Still out;
    out.lower = posemath::qnorm(posemath::qmul(Quat{0.0f, std::sin(h), 0.0f, std::cos(h)}, lower));
    const Quat was_in_new = posemath::qmul(conjugate(out.lower), posemath::qnorm(lower));   // the old lower bone, seen from the new one
    out.upper = posemath::mul(Pose{{0, 0, 0}, posemath::qnorm(was_in_new)}, upper);
    return out;
}

inline float wrap(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
// how far a bone is turned about its parent's up line, radians
inline float twist(Quat q) { return wrap(2.0f * std::atan2(q.y, q.w)); }
// THE GAME'S OWN SHARE. It turns the lowest bone by half the angle from the body to the camera, all the way round [measured 2026-12-31,
// simulator, the fly camera at 20, 45, 90, 150, 180, -45, -90 degrees: 9.7, 22.4, 44.8, 74.7, -89.9, -22.7, -44.9]. Near straight behind, the
// half angle may be the one or the other way round (90 or -90): the one the bone really stands at is meant
inline float game_share(Quat lower, float camera_off_body) {
    const float half = 0.5f * wrap(camera_off_body), other = half > 0.0f ? half - 3.14159265f : half + 3.14159265f, at = twist(lower);
    return std::fabs(wrap(at - half)) <= std::fabs(wrap(at - other)) ? half : other;
}
// the way a thing looks, level, radians: its own z line (the body's) or against it (the camera looks along its -z)
inline float yaw_of(Quat q, bool against) { const Vec3 z = rotate(q, {0, 0, against ? -1.0f : 1.0f}); return std::atan2(z.x, z.z); }

} // namespace vr8::spinemath
