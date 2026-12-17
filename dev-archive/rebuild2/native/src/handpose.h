// handpose.h -- rebuild 2 (2026-12-09, RE8-107 step 2e, design note 2026-12-09 section 3): THE HAND POSES.
//
// Tefa, 2026-12-09: "10 we'll do it all from scratch": the design is on, the b178 poses are NOT brought back; the files
// start empty and every pose is made fresh (Hand Poser in the headset, the Hand poses tab at the monitor).
//
// WHERE THEY LIVE: Hand Poser's own per-gun files, format unchanged:
//   <game>\reframework\data\hand_poser\guns\<gun> @ <spot>.json   {"joints": {"L_IndexF1": [x, y, z], ...}}
// angles in degrees, the joint's LOCAL Euler angles as Hand Poser reads and sets them (via.Joint LocalEulerAngle).
// "<gun>" is the gun's plain name ("LEMI"); "any gun @ <spot>" is the pose for every gun with none of its own there;
// "<gun>.json" (no spot) is the gun's own pose: the RIGHT hand on the grip. Only the finger joints are taken (15 per hand,
// the names fingers.cpp holds); a wrist in a file is left alone (the dock's kept hold places the hand).
//
// WHICH SPOT: per hand, every frame, from the parts that know where the hand is:
//   left   leftgrip::docked()   slide, "slide from the left", magazine, "front grip"
//          reload::state_code() "magazine in hand", "spare in hand, docked on the magazine", "spare in hand",
//                               "old magazine in palm, the new one going in"
//          leftgrip::hand_in()  "ready at <slide | slide from the left | magazine | front grip>" (in a zone, not holding)
//   right  a gun in hand        the gun's own pose; "trigger pulled" while the right trigger is held
// A spot with no pose falls back along a short chain (the spare spots to "magazine" / "magazine in hand", "ready at X" to
// "ready"), "<gun> @ s" before "any gun @ s" at each step. No file anywhere: the hand is not held here (the game's, or
// fingers.cpp's for an empty hand).
//
// HOW: each held finger joint is asked of the joint writer (Owner::HandPose) at PrepareRendering, eased over EASE_S from
// where it was (smoothstep, slerp). A pose file is looked at again every RECHECK_S: a file changed on disk shows at once
// (the proof, and how the Hand poses tab will tune live). fingers.cpp asks handpose::holds() first and leaves such a hand.
// pose() runs BEFORE fingers::pose(), on what the hand parts found the frame before (one frame late, never two asks).
//
// Switch "handpose" in off.txt. [compile-verified 2026-12-09]
#pragma once
#include "base.h"

#include <string>

namespace vr8::handpose {

void pose();                       // PrepareRendering post, before fingers::pose()
bool holds(int side);              // 0 = left, 1 = right: this part holds that hand's fingers this frame
const std::string& spot(int side);
const std::string& spot_at(int side);   // where the hand really is, before a shown spot (the app's spot list) // the spot the hand is at now ("" = none), for the app's state file
const std::string& pose_file(int side);   // the file in use for that hand ("" = none)
// the 15 finger joints' local angles as drawn (degrees, x y z each) as a JSON array, "null" when they cannot be read
std::string live_json(int side);

// Hand Poser's numbers: degrees, LocalEulerAngle order (measured live 2026-12-09: q = qy * qx * qz, see handpose.cpp)
Quat euler_deg_to_quat(float x_deg, float y_deg, float z_deg);

} // namespace vr8::handpose
