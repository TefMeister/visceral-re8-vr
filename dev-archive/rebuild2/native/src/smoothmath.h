// smoothmath.h -- rebuild 2 (2026-12-26, RE8-227 and RE8-295): HOW MUCH THE GUN HAND IS SMOOTHED RIGHT NOW. No game in this file:
// native/tests/gripruletest.cpp plays every case. smoothgate.cpp feeds it; lua/visceral_re8_smooth.lua does the smoothing.
//
// THE GATE (Tefa, 2026-11-02, a rule for every game): "hand smoothing must always be off for melee weapons in any game, only
// option for guns. smooth melee feels so bad in vr". The check is here, in the smoothing itself, never a menu setting: with no
// real gun in the hand (the knife, a bomb, a mine, bare hands) the answer is 0 = the hand follows the controller raw.
// Raw as well: not in play (a film, a menu, the hands not the player's), the gun hand's controller asleep, the app or the
// robot's puppet placing a hand (every measurement of "where the hand is" would gain a lag).
// RE8-295 (Tefa, picked 2026-12-26): "pistol held in two hands: hand smoothing turned down by 75%": a pistol with the left
// hand on it keeps a quarter of its strength.
#pragma once

namespace vr8::smoothmath {

constexpr float DEFAULT_STRENGTH = 4.0f;    // b178's, as Tefa wore it (the filter's still cut-off 2.1 Hz)
constexpr float MAX_STRENGTH = 10.0f;
constexpr float TWO_HAND_PISTOL_K = 0.25f;  // "turned down by 75%"

struct Now {
    bool gun = false;          // a REAL gun is in the hand (it has a gun core); the knife and the throwables have none
    bool in_play = false;      // the hands are the player's
    bool asleep = false;       // the gun hand's controller reports no place
    bool puppet = false;       // the app (or the robot through it) places a hand
    bool pistol = false;
    bool left_on_gun = false;  // the left hand holds a part of the gun
};

// 0 = raw; else the strength for the filter (0..10). `strength`: the file's number for this gun (or the default)
inline float strength(const Now& n, bool on, float strength) {
    if (!on || !n.gun || !n.in_play || n.asleep || n.puppet) return 0.0f;
    if (!(strength > 0.0f)) return 0.0f;                       // also not-a-number
    if (strength > MAX_STRENGTH) strength = MAX_STRENGTH;
    if (n.pistol && n.left_on_gun) strength *= TWO_HAND_PISTOL_K;
    return strength;
}

} // namespace vr8::smoothmath
