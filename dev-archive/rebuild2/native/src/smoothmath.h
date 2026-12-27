// smoothmath.h -- rebuild 2 (2026-12-26, RE8-227 and RE8-295): HOW MUCH THE GUN HAND IS SMOOTHED RIGHT NOW. No game in this file:
// native/tests/gripruletest.cpp plays every case. smoothgate.cpp feeds it; lua/visceral_re8_smooth.lua does the smoothing.
//
// THE GATE (Tefa, 2026-11-02, a rule for every game): "hand smoothing must always be off for melee weapons in any game, only
// option for guns. smooth melee feels so bad in vr". The check is here, in the smoothing itself, never a menu setting: with no
// real gun in the hand (the knife, a bomb, a mine, bare hands) the answer is 0 = the hand follows the controller raw.
// Raw as well: not in play (a film, a menu, the hands not the player's), the gun hand's controller asleep, the app or the
// robot's puppet placing a hand (every measurement of "where the hand is" would gain a lag).
// THE SETTINGS (Tefa 2026-12-27): "left hand smoothing and right hand smoothing for two handed guns, on/off single hand weapon
// smoothing - if on right hand smoothing will apply to pistols as well. free hand that is not holding on to a gun or holding a
// gun has to automatically have smoothing turned off. no crazy individual tuning per weapon options like b178 had." So: ONE
// strength for the right hand, ONE for the left, one on/off for the single-hand guns (the gun table's PISTOL shape: the magazine
// handguns and the revolvers). No number per gun.
// THE LEFT HAND'S NUMBER (RE8-344, in use from 2026-12-27): a left hand docked on a long gun's FRONT steers the gun (steer.h),
// and the number is the filter on that controller (lua/visceral_re8_steer.lua; smoothgate.cpp hands it over as it stands).
// A free left hand is raw by Tefa's rule, and a hand on a pistol, a magazine or a slide rides the smoothed gun: no filter there.
// RE8-295 (Tefa, picked 2026-12-26): "pistol held in two hands: hand smoothing turned down by 75%": a pistol with the left
// hand on it keeps a quarter of its strength.
#pragma once

namespace vr8::smoothmath {

constexpr float DEFAULT_STRENGTH = 4.0f;    // b178's, as Tefa wore it (the filter's still cut-off 2.1 Hz)
constexpr float MAX_STRENGTH = 10.0f;
constexpr float TWO_HAND_PISTOL_K = 0.25f;  // "turned down by 75%"

struct Settings {
    float right = DEFAULT_STRENGTH;   // the gun hand, 0..10, 0 = raw
    float left = DEFAULT_STRENGTH;    // the left hand while it steers a long gun, 0..10, 0 = raw (see the top)
    bool single = true;               // the single-hand guns (pistols, revolvers) are smoothed too
    bool operator==(const Settings& o) const { return right == o.right && left == o.left && single == o.single; }
};

struct Now {
    bool gun = false;          // a REAL gun is in the hand (it has a gun core); the knife and the throwables have none
    bool in_play = false;      // the hands are the player's
    bool asleep = false;       // the gun hand's controller reports no place
    bool puppet = false;       // the app (or the robot through it) places a hand
    bool pistol = false;
    bool left_on_gun = false;  // the left hand holds a part of the gun
};

// 0 = raw; else the strength for the gun hand's filter (0..10)
inline float strength(const Now& n, const Settings& set) {
    float strength = set.right;
    if (!n.gun || !n.in_play || n.asleep || n.puppet) return 0.0f;
    if (n.pistol && !set.single) return 0.0f;                  // the single-hand guns switched off
    if (!(strength > 0.0f)) return 0.0f;                       // also not-a-number
    if (strength > MAX_STRENGTH) strength = MAX_STRENGTH;
    if (n.pistol && n.left_on_gun) strength *= TWO_HAND_PISTOL_K;
    return strength;
}

} // namespace vr8::smoothmath
