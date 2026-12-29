// holstermath.h -- rebuild 2 (2026-12-25, RE8-270): what one press of the right grip in a holster means, with no game in it, so
// native/tests/holstertest.cpp runs the shipped rule. holsters.cpp feeds it the grip and the spot and does what it says.
//
// Tefa, 2026-12-25: "is there a way to add knife, land mine, pipe bomb, as alternitive to the 3 main hlosters, all except left hip -
// drawn with the long hold of RG?" So a spot with a second thing has two meanings for one press:
//     RG let go within HOLD_S                               the MAIN weapon
//     the hand leaves the spot, or goes PULL_M, RG down     the MAIN weapon (people grab and pull; a slow pull was still inside at HOLD_S)
//     RG still down, the hand kept there, at HOLD_S         the SECOND thing
// A press that can mean only one thing is not made to wait: it counts at once, as every press did before (left hip; a spot with no second
// thing; the spot of what is in the hand, main or second: that puts it away and a hold does nothing more).
// One press does one thing. A film, a screen or a controller falling asleep in the middle of a press ends it with nothing.
#pragma once
#include <cmath>

namespace vr8::holstermath {

constexpr float HOLD_S = 0.35f;
constexpr float PULL_M = 0.10f;            // the hand this far from where it closed = a pull, also while still inside the (28 cm wide) spot

enum class Does : int { NOTHING = 0, MAIN, SECOND };
enum class Means : int { TWO = 0, ONLY_MAIN, ONLY_SECOND };   // asked at the press

struct Press {
    int spot = -1;                 // the spot of the press that waits, or (after step) of the one just decided
    float down_at = 0.0f;
    float held_s = 0.0f;           // how long the press just decided was held
    bool waits = false, rg_was = false;

    // a press begins this frame: the caller works out what it can mean (a few reads of the game, so only now)
    bool begins(bool rg, int in, bool closed) const { return rg && !rg_was && in >= 0 && !closed; }

    // rg: the right grip; in: the spot the hand is in (-1 = none); closed: no press counts now (a film, a screen, the hand asleep);
    // moved: metres from where the hand was when this press began
    Does step(bool rg, int in, bool closed, Means means, float now, float moved = 0.0f) {
        const bool begin = begins(rg, in, closed);
        rg_was = rg;
        if (begin) {
            spot = in; down_at = now; held_s = 0.0f;
            waits = means == Means::TWO;
            return means == Means::ONLY_MAIN ? Does::MAIN : means == Means::ONLY_SECOND ? Does::SECOND : Does::NOTHING;
        }
        if (!waits) return Does::NOTHING;
        held_s = now - down_at;
        if (closed) { waits = false; return Does::NOTHING; }
        // let go or pulled away comes first: after a long frame (a hitch) nobody knows which it was, and the main weapon is the harmless one
        if (!rg || in != spot || moved >= PULL_M) { waits = false; return Does::MAIN; }
        if (held_s >= HOLD_S) { waits = false; return Does::SECOND; }
        return Does::NOTHING;
    }
};

// 2026-12-26 (RE8-270 b, Tefa: "long grip puts it away, press swaps for the gun"): what a press in a spot can mean, from four facts:
//   second        the spot has a second thing
//   main_there    its quick slot holds a gun (RE8-275: the knife, a mine or a bomb in the slot counts as none)
//   main_in_hand  ... and that gun is what the hand holds
//   second_in_hand  the spot's second thing is what the hand holds
// With the second thing in hand at its own spot: a short press draws the spot's gun, only the long one puts the thing away. With no
// gun in the slot there is nothing to swap for, so any press puts it away at once (as before).
// 2026-12-29 (F-729, Tefa: with a gun in hand a long press only put it away): the spot's own gun in hand AND its second thing in the case
// (second_there): short = the gun away, long = the second thing. Nothing to swap for: the gun goes away at the press, no waiting.
inline Means means_of(bool second, bool main_there, bool main_in_hand, bool second_in_hand, bool second_there) {
    if (!second) return Means::ONLY_MAIN;
    if (main_there && main_in_hand) return second_there ? Means::TWO : Means::ONLY_MAIN;
    if (second_in_hand) return main_there ? Means::TWO : Means::ONLY_SECOND;
    return Means::TWO;
}

// 2026-12-26 (F-693, RE8-339): THE HEAD THE SPOTS HANG FROM WHILE THE APP FLIES. It is kept from the first frame the app says fly
// AND the player is in play: with the app's fly left on over a restart of the game, the head was kept while the game was still
// loading (not where it is in play), and the four spots and the pouch hung from there, out of reach, the whole run. A new player
// (a load) lets the kept head go, to be taken again in play. step() says whether the kept head stands in for this frame's
// (take = this frame's head is the one to keep). old_rule = the switch "heldplay" is off: the first frame of fly, as before.
struct HeldHead {
    bool held = false;
    unsigned generation = 0;
    bool step(bool fly, bool in_play, bool head_ok, unsigned player_generation, bool old_rule, bool& take) {
        take = false;
        if (!fly) { held = false; return false; }
        if (held && !old_rule && player_generation != generation) held = false;
        if (!held) {
            if (!head_ok || (!in_play && !old_rule)) return false;
            held = true; generation = player_generation; take = true;
        }
        return true;
    }
};

// which of n places the hand is in: d = its distance from each, r = each one's size (d < 0 = that place is not there). In under its size,
// out past leave_k sizes (no flicker at the edge); in two at once, the nearer middle
inline int nearest(const float* d, const float* r, int n, int was, float leave_k) {
    int best = -1;
    for (int i = 0; i < n; ++i) {
        if (!(d[i] >= 0.0f) || !(d[i] < r[i] * (i == was ? leave_k : 1.0f))) continue;
        if (best < 0 || d[i] < d[best]) best = i;
    }
    return best;
}

} // namespace vr8::holstermath
