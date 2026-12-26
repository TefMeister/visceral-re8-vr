// griprules.h -- rebuild 2 (2026-12-26, RE8-285 + RE8-287): WHEN THE LEFT HAND MAY TAKE A PISTOL'S TWO-HANDED GRIP.
//
// Tefa, 2026-10-25: "when ejecting a mag, left hand should not be able to dock and if holding two hands on the grip while
// ejecting the mag, two hands must still stay on until LG is released, after which it cannot grip the pistol again before
// new mag has been inserted"; and: "with a pistol it is better if it's required to have the new mag in and if gun is empty,
// then first racked too".
//
// The rules, as plain sums (no game in this file: tests/gripruletest.cpp plays every case):
//   START  a pistol's two-handed grip may be TAKEN only with its magazine in the gun and no rack due
//   STAY   a grip already held is never taken away by these rules: it ends when LG is let go
// Long guns are left alone (the front hand carries a rifle through its whole reload), and so is every other part of a
// pistol: the magazine and the slide are what the hand must reach while the grip is refused.
// Switch "griprules" in off.txt (leftgrip.cpp asks it).
#pragma once

namespace vr8::griprules {

struct Gun {
    bool pistol = false;       // gun::Shape::PISTOL
    bool mag_seated = true;    // reload::mag_seated()
    bool rack_due = false;     // rack::due(): it ran dry and got a magazine, the slide not worked yet
};

// may a FRESH take of the two-handed grip start now?
inline bool may_start(const Gun& g) { return !g.pistol || (g.mag_seated && !g.rack_due); }

// why not, for the log and the state file ("" = it may)
inline const char* why_not(const Gun& g) {
    if (may_start(g)) return "";
    return !g.mag_seated ? "no magazine in the pistol" : "the pistol wants its rack first";
}

// a grip that is held now: does it stay? (always: only LG lets go; here so the rule is written down and tested)
inline bool stays(const Gun&, bool lg_held) { return lg_held; }

} // namespace vr8::griprules
