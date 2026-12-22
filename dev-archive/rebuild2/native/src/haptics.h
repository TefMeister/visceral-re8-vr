// haptics.h -- rebuild 2 (2026-12-22, RE8-221, the port of b178's haptics.cpp): RUMBLE ON THE CONTROLLERS.
// The game's own rumble orders reach both controllers through the script's forward (lua/re8_vr.lua, praydog's). On top:
//   - the LEFT hand feels a SHOT only while it is on the gun (leftgrip's dock): the script asks S_LEFT_ON_GUN;
//   - every forwarded rumble is scaled by rumble.txt's one number (0.8 when there is no file; 0 = none, up to 1.5);
//   - HANDLING PULSES of our own, a short tick when a hand does something: the left hand takes a part of the gun, a
//     magazine leaves or goes in, a shell goes in, a gun is drawn from a holster (bridge::pulse(), fired by the script).
// Not ported yet: one tick per round on full-auto guns (b178 knew which guns are automatic; no gun here is yet).
// Switch "haptics" in off.txt = no scaling, no left-hand rule, no pulses. [compile-verified 2026-12-22]
#pragma once
namespace vr8::haptics {
void pose();   // once a frame: the left-on-gun flag and the scale, for the script
} // namespace vr8::haptics
