// fingerwall.h -- rebuild 2 (2026-12-16, RE8-164 stage 1; design: modding-notes/2026-12-16d-finger-collision-design.md):
// EACH FINGER BONE AS ITS OWN SHAPE, MEASURED. The sums are fingermath.h's (tested with no game).
//
// Stage 1 changes NOTHING in the picture: after the joint writer's flush (the hands are where they are drawn) it reads
// both arms' finger joints, wrists and elbows, builds the 17 tubes of each arm and measures every finger's smallest
// gap to the other arm. The state file says them ("fingers"), and the log says when a finger goes inside the other
// arm and how deep. The later stages (the hand pushed out by its fingers, a finger bent, the body, the gun, the world)
// read these same shapes.
// Switch "fingerwall" in off.txt. [compile-verified 2026-12-16]
#pragma once
#include <string>

namespace vr8::fingerwall {
void after_flush();          // after jointwriter::flush(): measures, changes nothing
std::string state_json();    // for evp_state.json: ,"fingers":{...}
} // namespace vr8::fingerwall
