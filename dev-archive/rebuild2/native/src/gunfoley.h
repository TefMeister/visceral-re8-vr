// gunfoley.h -- rebuild 2 (2026-12-25, RE8-226): THE GAME'S OWN HANDLING SOUNDS GO QUIET where the hand makes them now.
//
// After every shot of a pump or bolt gun the game's own after-shot motion (24xx) still plays the action's sounds, though the pump
// and the bolt wait for the hand (partmove::keep_shut). They come from the player's app.WwiseWeaponMotionSequence (weaponTrigger,
// manualTrigger), driven by the upper body's motion. Those two are skipped while
//   - the gun in hand is a pump or bolt gun the hand works, and the motion is 24xx [measured 2026-10-24: the M1897 plays only its
//     pump there, the F2 only bolt and hand sounds; the gunshot itself is NOT one of these sounds];
//   - the Wolfsbane is carried by the left hand, and the motion is a ready / aim / lowered one (the old foley.cpp, Tefa 2026-11-06).
//
// RULE 8: the frame step reads the motion's number and decides; the hook compares one address, reads one yes / no and counts.
// Not ported: the block's clack (Tefa 2026-11-09): it is told only by its name, which a hook may not read.
// Switch "gunfoley" in off.txt. [compile-verified 2026-12-25, never run]
#pragma once

namespace vr8::gunfoley {

void frame();             // UpdateBehavior pre: the hooks placed once; quiet now or not
unsigned shot_sounds();   // how many sounds the game itself played in a shot motion so far (dryclick.h waits for one)

} // namespace vr8::gunfoley
