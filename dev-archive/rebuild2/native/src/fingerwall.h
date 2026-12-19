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

// STAGE 3 (2026-12-16, Tefa the same day: "finger gives way"; one frame late: "yes i think so"): THE BEND, against the
// other arm only. Each finger has one number: degrees of extra bend about its joints' own bending line (local z), the
// same on its three joints (shared 1 / 0.8 / 0.6 from the knuckle out). After the flush, a finger that is inside the
// other arm has that number moved the way that carries its nearest point OUT (worked out from the knuckle's bending
// line in the world and the way out: so it opens or closes by geometry, not by a rule), by its depth; a finger with air
// around it lets the number run back to zero only as fast as the air allows. The number is DRAWN in the next frame, as
// an extra turn on top of whoever has the finger's joints (jointwriter::ask_extra_turn: the pose, the rest hold, or the
// game's own): one frame late by design. A finger that is hit from the side (the way out is across its bending line)
// is not bent: that is the hand's push (stage 4).
// Switch "fingerbend" in off.txt (the measuring stays).
#include "fingermath.h"
namespace vr8::fingerwall {
// 2026-12-19 (RE8-198): both arms' shapes as built this frame (after_flush), for gunshapes.cpp; nullptr when not built
const fingermath::Arm* arms();
void pose();                // PrepareRendering post, before jointwriter::flush(): last frame's bend asked for
void after_flush();          // after jointwriter::flush(): measures, changes nothing
std::string state_json();    // for evp_state.json: ,"fingers":{...}
} // namespace vr8::fingerwall
