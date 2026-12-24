// approach.h -- rebuild 2 (2026-12-16, RE8-153; design: modding-notes/2026-12-16b-hand-tuning-grown-design.md, section 2):
// THE HAND ACROSS A ZONE.
//
// Tefa, 2026-12-14: "i need to be tune frame by frame how the hand pose changes based on distance from the middle of the
// grip zone to the very edge, and be able to use all the tilt, rotate and jaw sliders for that too".
//
// ONE NUMBER: HOW DEEP the left hand is in a grip zone, 0 at the zone's edge, 1 at its middle (1 - distance / size, the
// hand's controller point against the zone's sphere: what leftgrip.cpp's nearest-zone rule measures). Only while the
// hand is in a zone and NOT holding it, with no magazine carried.
// A MOVE PER ZONE ROW ON THAT NUMBER: tracks.json "near-<row>" ("near-part", "near-slide-left", "near-mag",
// "near-mag-hc", "near-grip"), the format of every move: frame 0 = at the edge, the last frame = in the middle.
//   the hand's place   a key's "pos" (metres) and "rot" (degrees), the gun's own axes: the DRAWN hand's shift from where
//                      the controller has it. The app locks the key at frame 0 at zero, so crossing the edge never jumps.
//   the fingers        live_move(): handpose.cpp blends the pose files of the keys either side
//                      ("<gun> @ ready at <part> @ <frame>.json"; frame 0 = the spot's own file, as today)
// WHICH STEP RUNS LAST: the hand wall (wall.cpp) reads the hand's target itself and asks for the hand; a second ask for
// one hand in a frame is refused. So this part never asks: for a real hand it MOVES THE TARGET NOW
// (jointwriter::move_hand_target_now), after leftgrip and reload and before the wall, and the wall pushes on top of it.
// The app's hand (Enhanced VR Presence, HAND APPROACH) is placed and shifted by puppet.cpp itself from the same keys.
// No move in tracks.json for a row = nothing is done there: everything as before this file existed.
// Switch "approach" in off.txt. [verified-live 2026-12-16, simulator; note 2026-12-16c]
#pragma once
#include "base.h"
#include <string>

namespace vr8::approach {
void pose();           // PrepareRendering post, after leftgrip::pose() and reload::pose(), BEFORE wall::pose()
// the move the free left hand is on now, for the fingers; false = in no zone, holding, or that row has no move
bool live_move(std::string& move, std::string& spot, float& frame, int& steps);
// the row's name inside a move's name ("near-part" -> "part"); "" = not an approach move
std::string row_of_move(const std::string& move);
std::string state_json();   // for evp_state.json: ,"near":{...}
} // namespace vr8::approach
