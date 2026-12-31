// pullmath.h -- rebuild 2 (2026-12-31, RE8-210): when a trigger that is pulled by an AMOUNT counts as pressed. No game in it:
// native/tests/pulltest.cpp plays the shipped rule.
//
// Tefa, 2026-12-20: "for the finger to start curling without any dead zone with the right trigger button, and half way through
// pressing it down it fires the gun, then pressing the right trigger to the end also presses the gun trigger to the end in game".
// So: pressed from HALF WAY on; let go a little further out, as a real trigger's reset, so a finger resting at half way cannot
// make the gun stutter. Below NOTHING the controller's own noise at rest is no pull at all.
#pragma once

namespace vr8::pullmath {

constexpr float FIRES_AT = 0.50f, LETS_GO_AT = 0.40f;   // trigger.txt's fifth and sixth number say otherwise
constexpr float NOTHING = 0.01f;

inline float clean(float pull) { return !(pull > NOTHING) ? 0.0f : pull > 1.0f ? 1.0f : pull; }   // (a NaN is no pull either)

// pressed now? `was` = the last answer. A let-go point above the firing point would never let go: it counts as the firing point
inline bool pressed(float pull, bool was, float fires_at = FIRES_AT, float lets_go_at = LETS_GO_AT) {
    if (lets_go_at > fires_at) lets_go_at = fires_at;
    return was ? pull >= lets_go_at : pull >= fires_at;
}

// a number out of the file: only a sensible one counts (0.05 .. 0.95)
inline float sane(float v, float fallback) { return v >= 0.05f && v <= 0.95f ? v : fallback; }

} // namespace vr8::pullmath
