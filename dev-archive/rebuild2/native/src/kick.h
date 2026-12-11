// kick.h -- rebuild 2 (2026-12-11, RE8-133 = RE8-110 step c, design note 2026-12-09 section 4.4): THE RECOIL KICK.
//
// Tefa, 2026-12-06: "same for recoil kick, to make sure that hands ride the gun all the way through the recoil animation".
// Rebuild 2 had no kick at all. It is built on the shot's own frames: while the gun's firing clip plays (or is held on a
// frame by FIRE, fireclip.h), the gun hand's target is pushed BACK and UP and the muzzle tipped UP by what the kick's keys
// say for that frame (straight lines from key to key), so it is tuned on the Timings tab's slider like the magazine's path.
//
// THE FILE: <data>\kick.json, read again four times a second:
//   {"default": {"keys": [[frame, back_cm, up_cm, muzzle_up_deg], ...]}, "3046": {"keys": [...]}}
// A gun with keys of its own uses them whole, else "default"; no file: the built-in default (a short, light kick).
//
// HOW: at PrepareRendering post, BEFORE the hand parts (plugin.cpp): the right hand IK's target, as praydog's layer left it,
// is moved NOW (jointwriter::move_hand_target_now), so every part after it (the left hand's dock, the reload, the wall) reads
// the kicked gun and the docked left hand rides it; the right arm is solved again at the flush. The target is praydog's
// again each frame; a target that is still what this part wrote is not kicked twice.
// The muzzle's "back" and "up" are the gun object's own axes [checked by picture 2026-12-11, see kick.cpp AXIS notes].
// Only while the hands are the player's. Switch "kick" in off.txt.
#pragma once

namespace vr8::kick {

void pose();   // PrepareRendering post, before puppet / leftgrip / reload / wall

} // namespace vr8::kick
