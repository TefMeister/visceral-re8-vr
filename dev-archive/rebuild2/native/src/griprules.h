// griprules.h -- rebuild 2 (2026-12-26, RE8-285 + RE8-287): WHICH HOLD THE LEFT HAND TAKES ON A PISTOL.
//
// Tefa, 2026-12-26, two lines that replace the October rules this file was first written from the same morning:
//   "i think that is the old way - i need LG to grip the mag when it's in the gun, regardless of the racking status, so even when
//    the slide is half way pulled back, the bottom of the mag can still be gripped as long as it is in the weapon chamber"
//   "if the old two handed grip can be used ONLY when no mag is in the gun, please use that"
//
// So, on a pistol:
//   MAGAZINE IN    the hand takes the MAGAZINE's bottom (leftgrip.cpp's magazine zone). The rack and the slide decide nothing.
//                  The old two-handed grip is not there: not as a zone, not as a sphere, not for a press.
//   MAGAZINE OUT   the magazine zone is gone (reload.h: a magazine that is not in the gun cannot be held there), and the old
//                  two-handed grip takes its place, for a gun that has a kept two-handed hold (gripdata.txt).
//   A HOLD KEPT    a two-handed grip held when a magazine goes in stays until LG is let go: nothing is torn off a hand.
// Long guns are left alone: their front grip is there all the time.
// No game in this file: tests/gripruletest.cpp plays every case. Switch "griprules" in off.txt (leftgrip.cpp asks it): off = a
// pistol has no two-handed grip at all, as from 2026-12-01 to 2026-12-26.
#pragma once

namespace vr8::griprules {

// 2026-12-29 (F-726, Tefa: "cannot get the left hand to dock at all ... i pressed LG around the mag area and nothing so far"). THE ZONE
// WAS NOT WHERE THE HAND GOES: its middle was the kept hold's WRIST, while the hand is measured by its PALM (F-504), and the magazine's zone
// still stood 7 cm to the gun's right, where the CONTROLLER used to be measured: of Tefa's 46 presses not one was in it [measured, his run's
// walk file]. So on a pistol both zones are one place now: a tall one, from the palm as it lies in the kept hold down to well under the
// magazine, where most of his presses were (14 to 20 cm under the gun's middle). The magazine's is written in zones.json, the grip's is this:
constexpr float PISTOL_GRIP_ZONE_M = 0.09f, PISTOL_GRIP_LEN_M = 0.13f;             // round, and long along the gun's own up
constexpr float PISTOL_GRIP_OFF_M[3] = {-0.010f, -0.063f, 0.003f};                 // its middle from the held palm (the gun's axes)
constexpr float PALM_FROM_WRIST_M = 0.047f;   // the palm's middle from the hand joint, along the joint's own x [measured 2026-12-29, the drawn hand]

// RE8-353 (2026-12-29, Tefa: "left hand should follow the mag that goes into the gun and get docked on it, with a hand pose that looks like
// i'm holding on to the grip, where actually it's masked holding on to the mag"): on a pistol with a kept two-handed hold the hand that takes
// the MAGAZINE is drawn in that two-handed hold. Not with a spare magazine in the hand: that one is drawn by the magazine's own hold.
inline bool masked(bool pistol, bool has_grip_hold, bool spare_in_hand) { return pistol && has_grip_hold && !spare_in_hand; }

struct Gun {
    bool pistol = false;       // gun::Shape::PISTOL
    bool mag_seated = true;    // reload::mag_seated()
};

// is the two-handed grip there to be taken now?
inline bool may_start(const Gun& g) { return !g.pistol || !g.mag_seated; }

// why not, for the log ("" = it may)
inline const char* why_not(const Gun& g) { return may_start(g) ? "" : "the magazine is in: the hand takes the magazine's bottom"; }

// a grip that is held now: does it stay? (always: only LG lets go; here so the rule is written down and tested)
inline bool stays(const Gun&, bool lg_held) { return lg_held; }

} // namespace vr8::griprules
