// magrelease.h -- rebuild 2 (2026-12-26, RE8-286): WHAT LETS A SEATED MAGAZINE GO. No game in this file:
// native/tests/gripruletest.cpp plays every case.
//
// Tefa (ideas, 2026-10-25; picked 2026-12-26 with "no faint glow"): "with select guns, like the rifle ... to reload the rifle, i
// have to put my left hand on the mag, press LT to release it, then i can throw it on the ground and non-spent bullets will still
// be in my inventory, then put a new mag in and continue. so B only ejects the mag on pistols".
//   A PISTOL      right B (its tap, bbutton.h), hand under it or not: as it was.
//   A LONG GUN    the left hand ON the magazine (docked on its zone, LG held) and the LEFT TRIGGER pressed: the magazine comes
//                 out onto the hand. B does nothing to a long gun's magazine. No hand on it = it stays in.
// Everything after the release is reload.cpp's as before (the pull, the spare, the drop, the rounds kept).
// Switch "ltrelease" in off.txt: B on every gun, as before 2026-12-26.
#pragma once

namespace vr8::magrelease {

struct Asked {
    bool release = false;      // let the magazine go this frame
    bool by_trigger = false;   // ... by the left trigger (no right-thumb flick then)
};

class Rule {
public:
    // pistol: gun::Shape::PISTOL; b_tap: B's tap this frame; lt: the left trigger now; on_mag: the left hand is docked on the
    // magazine's zone; lg: the left grip is held; old_rule: the switch is off
    Asked step(bool pistol, bool b_tap, bool lt, bool on_mag, bool lg, bool old_rule) {
        const bool lt_pressed = lt && !lt_was_;
        lt_was_ = lt;
        if (pistol || old_rule) return {b_tap, false};
        return {lt_pressed && on_mag && lg, true};
    }
private:
    bool lt_was_ = false;
};

inline Rule& rule() { static Rule r; return r; }

} // namespace vr8::magrelease
