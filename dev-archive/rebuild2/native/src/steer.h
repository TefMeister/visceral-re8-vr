// steer.h -- rebuild 2 (2026-12-27, RE8-346): THE LEFT HAND STEERS EVERY LONG GUN: the plugin's half, WHEN and AROUND WHAT.
//
// Tefa, 2026-12-27: "by default the long guns are steered with the left hand when hand is docked on the front of the weapon,
// so something has maybe broken it? but anyway, left hand must steer all long weapons."
// praydog's own two-handed dock did that and is off while a gun is in hand (nodock.h); b178's own steering (design item 30)
// had not been moved over. Measured on b322: 10 cm of left hand, 0.07 deg of gun (tools/sim/steerround.py).
//
// The turn itself is the script's (lua/visceral_re8_steer.lua says why: the right hand's offsets live in the VR mode's own
// table, and it has the controllers of this very solve). This part only says, through the bridge:
//   S_STEER_ON      1 = steer now: a LONG gun, the left hand docked on its FRONT (leftgrip's GRIP part, LG held: on a pump
//                   gun that is the pump) or on its SEATED MAGAZINE, the hands the player's
// Tefa, 2026-12-27, a rule for every game: "left hand on the long weapon mag must still steer the weapon, that goes for every game, silent h
// ill, fallout, the darkness as well, as well as whatever we mod in the future. only taking the mag out makes the right hand steer the gun"
//   S_STEER_SOCKET  where that docked hand's target sits in the right hand target's frame, as glided on and as carried
//                   by a pump: the line the script turns onto the real hands' line
// NOT while: a pistol is in hand (Tefa 2026-10-02: a support hand must not steer it); the app's puppet has a hand; the
// right hand works the bolt (boltright.h: the rifle is the left controller's then); the game's own reload plays (nodock
// lets praydog's dock through for it, F-592); the magazine released or on its way out (reload's state is not "seated").
// Holding the slide or the bolt's handle never steers.
// Switch "steer" in off.txt. [compile-verified 2026-12-27]
#pragma once

namespace vr8::steer {

void pose();   // PrepareRendering post, AFTER leftgrip::pose(): this frame's word for the next frame's hand solves
bool on();     // what was said this frame

} // namespace vr8::steer
