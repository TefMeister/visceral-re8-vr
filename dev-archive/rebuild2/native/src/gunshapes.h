// gunshapes.h -- rebuild 2 (2026-12-19, RE8-198; RE8-178 step 3 of note 2026-12-17b): THE GUN'S OWN COLLISION SHAPES.
//
// Tefa, 2026-12-19 (one job for the EVP app, LEMI first): "place the collision zones to follow fingers as accurately as
// possible ... Ethan's hand is always touching the weapon with all the available 3 fingers of his left hand, but not
// clipping through ... the mag colliding with the rest of the gun". Everything after this (fingers stopping on the gun
// RE8-199, the rack RE8-200, the magazine into the hand RE8-202, the magazine against the gun RE8-203) needs the gun's
// surface as shapes first.
//
// THE FILE: gunshapes.json in the mod's data folder (the app's Collision tab writes it; read again within a twentieth
// of a second of a change):
//   { "show": true, "sel": <the picked one, in the gun in hand's list>,
//     "guns": { "<gun id, e.g. ri3046_Inventory>": [ { "name": "slide top", "on": "<the gun's joint it rides>",
//               "x", "y", "z": metres from that joint in its OWN axes, "len": metres (0 = a ball), "r": metres,
//               "yaw", "pitch": degrees (the tube's line: 0 / 0 = the joint's own z; yaw 90 = its x; pitch 90 = its y),
//               "rgb": [r, g, b] (optional) } ] } }
// "on" names one of the gun's joints ("Slide", "Magazine", ...; the gun's own place when empty or not found), so a shape
// on the slide moves with the slide when it is racked, one on the magazine goes with the magazine.
//
// WHAT IT DOES, after the joint writer's flush (the gun and hands as drawn): places every shape of the gun in hand, draws
// it (pool slots GUN_FIRST..; drawn WITH depth, so a shape shows only where it stands out of the gun: the visible band
// is the collision surface's distance from the gun's own), the picked one white, and measures every finger of both
// hands to them (fingermath.h measure_tubes). Nothing is pushed or bent here (that is RE8-199).
// Switch "gunshapes" in off.txt. [compile-verified 2026-12-19]
#pragma once
#include "base.h"
#include "fingermath.h"

#include <string>

namespace vr8::gunshapes {

constexpr int MAX = 64;   // shapes a gun (pool.h GUN_COUNT)

void place();               // after the joint writer's flush, BEFORE fingerwall::after_flush(): the shapes placed and drawn
void after_flush();         // after fingerwall::after_flush(): every finger measured to them (for the app)
// 2026-12-20 (F-488): after pool::pose_late(): the first shape as placed read back against where the gun puts it this
// frame, and how far it moved since the last frame (what the old one-frame lag showed); logged every 10 s with a gun
void check_same_frame();
std::string state_json();   // for evp_state.json: ,"gunshapes":{...}
// this frame's shapes of the gun in hand, in the world (for RE8-199 / RE8-203); the count
int tubes(const fingermath::Tube*& out);

} // namespace vr8::gunshapes
