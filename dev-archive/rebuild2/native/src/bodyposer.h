// bodyposer.h -- rebuild 2 (2026-12-11, RE8-112): THE BODY'S OWN SIZES, for the Body tab of Enhanced VR Presence.
//
// Tefa, 2026-12-08: "what about arms and hands separately? to complement different weapon sizes ... the whole arm from wrist
// to shoulders to be tunable"; "can bone be made wider and just bigger or smaller in all dimentions?"; the body "has to stay
// same" whatever the weapon. 2026-12-09: built as the Body tab, not its own app. Design: modding-notes/2026-12-08-body-poser-
// design.md, carried to rebuild 2 in modding-notes/2026-12-11c (what was measured in the running game).
//
// THE FILE: <data>\body.json, read again four times a second:
//   {"joints": {"L_UpperArm": {"length": 10, "width": -5, "size": 0}, "R_Hand": {"size": 10}}}
// Each number is a change in percent, -50 .. 50; a missing joint or number is 0 (the game's own). The parts it knows, each
// with L_ and R_: Shoulder (length), UpperArm and Forearm (length, width, size), Hand (size), Thigh and Shin (width).
//
// HOW (each MEASURED on the simulator 2026-12-11 before it was built):
//   LENGTH  a bone is longer when the joint at its far end sits further out on it. Those places are written BEFORE the arm
//           is solved again (jointwriter::ask_bone_place), so the game's own two-bone solve works with the new lengths and
//           the hand stays on its target (0.00002 m off at x1.3 and at x1.5 / x0.8; written with no new solve: 0.13 m off).
//           The elbow-to-hand joints are the rubber arm's (armstretch.cpp asks them, with this part's factor: one owner);
//           this part asks the upper arm's own place (the shoulder's length) and the twist joints' (so the skin spreads
//           along the longer bone). An arm made too short to reach its target is stretched by the rubber arm, as before.
//   WIDTH   the scale across the bone on the part's FIRST TWIST JOINT (the limb's skin hangs on the twist joints; they only
//           turn about the bone, so nothing shears and nothing below changes size). Scaling the arm joint itself made the
//           hand and the gun bigger and skewed them (picture, 2026-12-11): not done.
//   SIZE    length and width together. A HAND's size is an even scale of the hand joint (the fingers come with it); the
//           weapon's mount under it (R_Wep, L_Wep) gets the opposite scale, so the weapon keeps Weapon Poser's size.
//   The game puts every joint's place and scale back each frame [measured], so a part set back to 0 is the game's own again
//   the next frame; this part still writes the game's own once when a number goes back to 0.
// Lengths stand only while the hands are the player's (ready.h): in a cutscene the game's own arms keep their own lengths.
// Widths and hand sizes stand whenever the player is there.
//
// Not in it yet: other joints (spine, neck, head: a scale there shears what hangs below); leg lengths (they lift the body).
// The hand wall (wall.h) still measures the forearms before these lengths go in.
// Switch "bodyposer" in off.txt. [verified-live 2026-12-11, simulator: see the note]
#pragma once

namespace vr8::bodyposer {

void pose();          // PrepareRendering post, BEFORE armstretch::pose() (it reads this frame's factors)
void after_flush();   // right after the flush: the hands' distance to their targets, logged while a length is set

// how much longer the arm's bone is to be: bone 0 = the upper arm, 1 = the forearm (1 = the game's own)
float bone_factor(bool left, int bone);

} // namespace vr8::bodyposer
