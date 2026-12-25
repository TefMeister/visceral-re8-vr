// gunrounds.h -- rebuild 2 (2026-12-25, RE8-224): THE ROUNDS OF THE GUNS THAT OPEN TO LOAD, drawn with the gun's OWN round joints.
//
// The pump guns' shell in the hand is a copy of the gun with only its shell in reach (pool.h). For these three guns that road is
// shut: the old build's copy of the GM 79 "showed no grenade" (b170, never found among its mesh parts). What worked there, and
// is done here: the gun's own round joint is written where the round is: in the fingers, on its way in or out, falling. A
// chamber with nothing in it has its round drawn at no size.
//
// One round per chamber: the Handcannon's Bullet00-04, the Wolfsbane's Five_Bullet00-04 or Seven_Bullet00-06 (the bigger drum is
// an upgrade), the GM 79's Ammo01 (the case) with Ammo02-04 (the grenade's fronts, measured flat in b174) riding on it.
//
// breech.cpp and gateload.cpp ask every frame; a round nobody asks for any more goes back to its place in the gun once.
// HOW THE GAME draws an empty chamber is not known: the first lines of a run say which mesh parts and joint sizes changed when
// the count did. [compile-verified 2026-12-25]
#pragma once
#include "posemath.h"

namespace vr8::gunrounds {

using posemath::Pose;
constexpr int MAX = 7;

void frame();                                  // UpdateBehavior pre: the joints of the gun in hand, looked up when it changes
// a joint's own rest on its parent, from the skeleton: never the open place a gun put away half way was left in
bool rest_of(MO* joint, Pose& out);
int count();                                   // chambers with a joint; 0 = not one of these guns, or not found
bool seat(int i, Pose& on_parent);             // where the round rests, on the drum / the barrel
void show_at(int i, const Pose& world, bool spent);   // this frame: the round there (spent: the grenade's fronts gone)
void show_spent(int i);                        // this frame: in its chamber, but only the case
void hide(int i);                              // this frame: not there
void drop(int i, const Pose& from, const Vec3& push);   // from here on it falls and is gone (a show_at() ends that)
bool falling(int i);
// the round as the thumb, index and middle finger hold it: its base on the thumb's tip, its nose toward the other two (shells.cpp's
// way). The joints are read before the arm is solved again, so: `stands` = the hand IK's target they were solved for, `drawn` = the
// one asked for this frame; the round comes along. The same twice = the hand stays where the controller has it.
bool in_fingers(bool left, const Pose& stands, const Pose& drawn, Pose& out);
// the a-th of m rounds lying in that palm (breechmath.h palm_row, breech.txt palm_*); `stands` and `drawn` as above
bool in_palm(bool left, const Pose& stands, const Pose& drawn, int a, int m, Pose& out);
void pose();                                   // PrepareRendering post, after both askers, before jointwriter::flush()

} // namespace vr8::gunrounds
