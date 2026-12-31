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

} // namespace vr8::spinemath
