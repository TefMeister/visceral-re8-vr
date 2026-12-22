// partmove.h -- rebuild 2 (2026-12-14, RE8-140; design: modding-notes/2026-12-14-re8-140-part-moves-design.md):
// EVERY MOVING PART OF A GUN GETS ITS OWN MOVE, WITH THE HAND KEYED ALONG IT.
//
// Tefa, 2026-12-13: "play every moving part of the weapon one frame at the time, with the hand on this part and each
// frame for me to be able to fine tune the hand pose ... change how the hand is positioned throughout the pull, giving it
// a much more natural feel and look."
//
// ONE NUMBER PER GUN IN HAND: how far its moving part (slide, pump, bolt, charging handle) is PULLED, 0 = at rest,
// 1 = fully pulled. This file owns it and is the only thing that moves the part's joint. Two sources:
//   the app      Enhanced VR Presence holds the hand on a Grip zones row and names that row's move with a step
//                (evp.json "zone" + "move": "rack" | "rack-left" + "step"): pulled = step / steps
//   the hand     in play: the left hand docked on the part (LG) with LT held: pulled follows the left controller along
//                the part's own travel line, measured in the gun's frame, one to one; let go, the part runs home
// The keys of the move (tracks.json, puppet.h) sit on HOW FAR THE PART IS PULLED, not on time, so the app's slider and a
// real pull read the same keys:
//   the hand's place on the part   hand_shift(): the travel so far + the keys' "pos" / "rot"; leftgrip.cpp (the docked
//                                  hand) and puppet.cpp (a part with no kept hold) add it to the hand's target
//   the fingers                    live_move(): which move and frame the left hand is on; handpose.cpp blends the pose
//                                  files of the keys either side ("<gun> @ <spot> @ <frame>.json"; frame 0 = the spot's own)
// Which row has which move: the slide's rows "part" -> "rack" and "slide-left" -> "rack-left"; on a pump gun the front
// grip is the pump: "grip" -> "rack". The magazine's move ("mag-insert") stays puppet.cpp's and reload.cpp's; live_move()
// only reports its frame for the fingers.
//
// NOT HERE (on purpose): what a rack does to the rounds (RE8-105 step 5), sounds, rumble, a bolt's lift before its pull.
// Nothing is written while nobody pulls: the game's own slide (the shot, an empty gun's lock) is untouched then.
// Switch "partmove" in off.txt. [compile-verified 2026-12-14]
#pragma once
#include "base.h"
#include "leftgrip.h"

#include <string>

namespace vr8::partmove {

void pose();           // PrepareRendering post, BEFORE puppet::pose() and leftgrip::pose(): the pull, the part's joint
float pulled();        // 0..1, the gun in hand's part now
// 2026-12-22 (rack.h): the gun was just racked: the part runs shut and stays shut until the game lets go of the lock
// it draws on an empty gun (its first shot), or a hand takes the part again
void close_now();
// 2026-12-22 (RE8-223): a bolt whose action is DUE is kept shut and down while no hand has it: after a shot the game's own
// after-shot motion (ids 24xx) ran the F2's bolt once by itself (the old build cut that motion at its frame 8 in a script;
// here the joint is simply written at rest every frame, after the motion). rack.cpp says when.
void keep_shut(bool on);
bool by_someone();     // 2026-12-22 (rack.h): a hand (LT on the docked part) or the app's slider holds the part now
// the shift of the left hand's target while it is on a part with a move: world metres to add, a world turn to put in
// front of the target's own. false = that part has no move on this gun (nothing to add).
// ride: true = the travel so far is in (a kept hold, in the gun hand's frame, does not ride the joint by itself);
//       false = only the keys' place (a hand placed from the zone's middle rides already: the zone sits on the joint)
bool hand_shift(leftgrip::Part part, Vec3& world_dp, Quat& world_dq, bool ride = true);
bool hand_shift_row(const std::string& window_row, Vec3& world_dp, Quat& world_dq, bool ride = true);
// the move the LEFT hand is on now, for the fingers: its name, the hand's spot it belongs to (handpose.cpp's names),
// the frame on it and its steps; false = none
bool live_move(std::string& move, std::string& spot, float& frame, int& steps);
// what the part's joint has NOT got yet this frame (world metres): the place wanted minus where the joint stood when
// read. leftgrip.cpp adds it to a zone anchored on that joint, so the zone and its sphere sit on the part as drawn.
Vec3 joint_lag(MO* joint);
// 2026-12-22 (boltright.h, RE8-223): the part's joint as it stands now: its place at REST in the world (the travel so far
// taken out), its whole travel as a world vector, the joint's own z in the world (a bolt lifts about it). false = no part.
bool part_frame(Vec3& rest_world, Vec3& travel_world, Vec3& axis_world);
float lift_deg();           // a bolt's lift now, degrees about its own z (0 = down)
std::string state_json();   // for evp_state.json: ,"part":{...},"partmoves":[...]

} // namespace vr8::partmove
