// smoothmath.h -- rebuild 2 (2026-12-26, RE8-227 and RE8-295): HOW MUCH THE GUN HAND IS SMOOTHED RIGHT NOW. No game in this file:
// native/tests/gripruletest.cpp plays every case. smoothgate.cpp feeds it; lua/visceral_re8_smooth.lua does the smoothing.
//
// THE GATE (Tefa, 2026-11-02, a rule for every game): "hand smoothing must always be off for melee weapons in any game, only
// option for guns. smooth melee feels so bad in vr". The check is here, in the smoothing itself, never a menu setting: with no
// real gun in the hand (the knife, a bomb, a mine, bare hands) the answer is 0 = the hand follows the controller raw.
// 2026-12-29 (RE8-359), Tefa on the options screen: "please add those as options too, melee, throwables and also bare hands, all
// with a saparate on/off". So three switches, melee / throwables / bare hands, and all three are OFF until the player says otherwise:
// with no smooth.txt, and with a smooth.txt that does not name them, the rule above stands exactly as it did.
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

// what the right hand holds. OTHER = something no switch is about (the med bottle, a thing no list names): always raw
enum class Held : int { BARE = 0, GUN, MELEE, THROWN, OTHER };

struct Settings {
    float right = DEFAULT_STRENGTH;   // the gun hand, 0..10, 0 = raw
    float left = DEFAULT_STRENGTH;    // the left hand while it steers a long gun, 0..10, 0 = raw (see the top)
    bool single = true;               // the single-hand guns (pistols, revolvers) are smoothed too
    bool melee = false;               // RE8-359: the knife and every melee weapon
    bool thrown = false;              // ... a bomb, a mine, a grenade in the hand
    bool bare = false;                // ... a hand with nothing in it, the left one too
    bool operator==(const Settings&) const = default;
};

struct Now {
    Held held = Held::BARE;    // GUN = a REAL gun is in the hand (it has a gun core); the knife and the throwables have none
    bool in_play = false;      // the hands are the player's
    bool asleep = false;       // the gun hand's controller reports no place
    bool puppet = false;       // the app (or the robot through it) places a hand
    bool pistol = false;
    bool left_on_gun = false;  // the left hand holds a part of the gun
};

// a slider's number as the filter takes it: 0..MAX_STRENGTH, 0 for less and for not-a-number
inline float clamped(float strength) { return !(strength > 0.0f) ? 0.0f : strength > MAX_STRENGTH ? MAX_STRENGTH : strength; }

// 0 = raw; else the strength for the right hand's filter (0..10): the right hand's own number, whatever it holds
inline float strength(const Now& n, const Settings& set) {
    if (!n.in_play || n.asleep || n.puppet) return 0.0f;
    const float s = clamped(set.right);
    switch (n.held) {
    case Held::GUN:
        if (n.pistol && !set.single) return 0.0f;              // the single-hand guns switched off
        return n.pistol && n.left_on_gun ? s * TWO_HAND_PISTOL_K : s;
    case Held::MELEE: return set.melee ? s : 0.0f;
    case Held::THROWN: return set.thrown ? s : 0.0f;
    case Held::BARE: return set.bare ? s : 0.0f;
    default: return 0.0f;
    }
}

// the LEFT hand while it is free (RE8-359, "bare hands"): its own number, only with nothing in it and nothing of the gun under it: on the
// gun the plugin places it, and a magazine, a shell or a torch in it keeps the controller's own feel. busy = any of those.
struct Left { bool in_play = false, asleep = false, puppet = false, busy = false; };
inline float left_free(const Left& l, const Settings& set) {
    return !set.bare || !l.in_play || l.asleep || l.puppet || l.busy ? 0.0f : clamped(set.left);
}

} // namespace vr8::smoothmath
