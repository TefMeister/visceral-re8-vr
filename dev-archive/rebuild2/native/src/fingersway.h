// fingersway.h -- rebuild 2 (2026-12-29, RE8-228, from b178's righthand.cpp): the slow drift of an empty hand's fingers. Sums only.
// Tefa 2026-11-02: "both need a subtle finger sway that is not tied to movement just natural subtle hand movement"; 2026-11-09: with a
// gun in hand the free hand is still, "that is only when there is nothing in hand at all".
#pragma once
#include <cmath>

namespace vr8::fingersway {

constexpr float WIDEST_DEG = 2.5f;                 // a middle joint at its widest (b178 FINGER_SWAY_DEG)
constexpr float W1 = 0.9f, W2 = 0.37f;             // its two waves, radians a second (about 7 s and 17 s)
constexpr float SHARE[3] = {0.6f, 1.0f, 0.8f};     // a finger's base, middle and tip joint
constexpr float PHASE[2] = {2.4f, 0.0f};           // left, right: the two hands never move together

// degrees about the joint's own z (Village's bend), joint 0..14 in the order of fingers.cpp's table
inline float deg(float t, int hand, int joint) {
    const float f = (float)(joint / 3), p = PHASE[hand & 1];
    return WIDEST_DEG * SHARE[joint % 3] * (0.6f * std::sin(t * W1 + f * 1.3f + p) + 0.4f * std::sin(t * W2 + f * 2.1f + p * 0.7f));
}

} // namespace vr8::fingersway
