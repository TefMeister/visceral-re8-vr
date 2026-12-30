// sparerule.h -- rebuild 2 (2026-12-30, RE8-273): WHICH GUN LIVES IN THE SPARE HOLSTER. No game in this file:
// native/tests/sparetest.cpp plays every case.
//
// Tefa (2026-12-30): "which ever is not equipped or in the holsters, you were right! and when none is put in holsters, it's the last one
// that was in there. when the one in the spare holster gets sold, it automatically changes to the other. so it does have to automatically
// live there, but remember ammo counts for both pistols". Only the LEMI and the M1911 ("only Lemi or 1911 handgun"). No options row.
//
// The rule, each time it is asked:
//   1  a gun that is not carried, in the right hand or in a holster (a quick slot's spot) cannot be the spare
//   2  one of the two can: that one
//   3  both can: the one that was the spare last (kept in a file: over a load and a restart); never one before: the first of the table
//   4  neither can: the spare holster is empty (my reading: one pistol carried and it is in the hand or a holster)
// While the spare is OUT, in the left hand, it stays what it is: the pick is not made again until it is put away or gone.
#pragma once

#include <array>
#include <cstdint>

namespace vr8::sparerule {

struct Pistol { uint32_t item; const char* name; const char* number; };
inline constexpr std::array<Pistol, 2> PISTOLS{{{97158149u, "LEMI", "ri3046"}, {2735256250u, "M1911", "ri3040"}}};

struct State {
    bool carried = false;
    bool in_right_hand = false;
    bool in_holster = false;
    bool free() const { return carried && !in_right_hand && !in_holster; }
};

inline int index_of(uint32_t item) {
    for (int i = 0; i < (int)PISTOLS.size(); ++i) if (PISTOLS[i].item == item) return i;
    return -1;
}

// the item number of the gun in the spare holster, 0 = the holster is empty. last: the spare as it was last (0 = never one);
// out: that gun is in the left hand now
inline uint32_t pick(const std::array<State, 2>& s, uint32_t last, bool out) {
    const int l = index_of(last);
    if (out && l >= 0 && s[l].carried) return last;
    if (s[0].free() && s[1].free()) return l >= 0 ? last : PISTOLS[0].item;
    if (s[0].free()) return PISTOLS[0].item;
    if (s[1].free()) return PISTOLS[1].item;
    return 0;
}

// THE GAME'S OWN HANDS (a film, a door, a thing picked up): the spare is not drawn while the game moves the arms, and drawn again after; it stays out
// all the while. A flicker of a frame or two hides nothing.
struct Scene {
    enum class Says { NOTHING, HIDE, SHOW };
    static constexpr float AFTER_S = 0.12f;
    float since = -1.0f;
    bool hidden = false;
    Says step(bool out, bool games_hands, float now) {
        if (!out) { since = -1.0f; hidden = false; return Says::NOTHING; }   // put away or gone: its drawing is the game's own again
        if (!games_hands) { since = -1.0f; if (!hidden) return Says::NOTHING; hidden = false; return Says::SHOW; }
        if (since < 0.0f) since = now;
        if (hidden || now - since < AFTER_S) return Says::NOTHING;
        hidden = true;
        return Says::HIDE;
    }
};

// THE LEFT TRIGGER ON THE SPARE (sparefire.h): one pull = one shot, or, on a gun the game lets fire on (`fires_on`: the M1911, not the LEMI
// [measured 2026-12-30: enableFullAuto; the right hand does the same]), shots for as long as it is held; never faster than `gap_s` apart; a pull made too early goes off when the
// gun is ready, if the trigger is still held; a pull made while it cannot fire (a menu, a film) is nobody's, held on or not
struct Trigger {
    enum class Says { NOTHING, SHOT, EMPTY };
    bool was = false, waits = false, shot_held = false;   // shot_held: this very pull has fired
    float ready_at = -1000.0f;
    Says step(bool held, bool can, int rounds, float now, float gap_s, bool fires_on = false) {
        const bool pull = held && !was;
        was = held;
        if (!can || !held) { waits = shot_held = false; return Says::NOTHING; }
        if (pull || (fires_on && shot_held && rounds > 0)) waits = true;   // empty: one click a pull, no more
        if (pull) shot_held = false;
        if (!waits || now < ready_at) return Says::NOTHING;
        waits = false;
        if (rounds <= 0) return Says::EMPTY;
        ready_at = now + gap_s;
        shot_held = true;
        return Says::SHOT;
    }
};

} // namespace vr8::sparerule
