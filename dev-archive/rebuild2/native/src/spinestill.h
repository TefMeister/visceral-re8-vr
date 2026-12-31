// spinestill.h -- rebuild 2 (2026-11-26): the stomach no longer turns with the head.
//
// Tefa (2026-11-26, with the body turn's dead zone in): "looking left and right seems to move the stomach area
// only, Ethan's coat and clothing only at the stomach level seem to move with turning my head left or right";
// asked which way: "stomach moves the same way as my head".
//
// Measured (the recorder's twist lines, 2026-11-26 14:08, n=1 run, 45 lines, the head between -15 and +19 degrees
// off the body): the joint Spine_0 turns about the up axis by half the head's angle off the body (-15 -> -9 from a
// rest of about -1.5; +19 -> +8) and Spine_1 turns the same amount the other way (13 and -4 from a rest of about
// 5.5); Spine_2, the neck joints and the hip do not change. So the game (or the loader's body solver) turns the
// lower spine toward the view and takes it out again one joint up: unseen while the body was one chunk with the
// head (the angle was always 0), seen now that the head may look off the body.
//
// 2026-11-29 (RE8-101): taking that angle out of both joints made the gun wobble, done here (after the hand solve) and done in the script
// (before it): the two turns are about two different up lines, about a degree was left over and the arms hung on it. Switched off in b193.
//
// 2026-12-31 (RE8-108): THE NEW WAY (spinemath.h). Only Spine_0 is turned back; Spine_1 is put, place and turn, exactly where it was in the
// world. Whatever the angle, nothing above Spine_1 moves: no chest, no arm, no gun. The motion's own spine pose passes through.
// bodyplace.json "spine": 1 = this (the default again), 0 = off (the stomach turns with the head), 2 = the script's old try.
//
// It stands down for a cutscene and when the body turn is not running, and gives back what is still ours.
// It writes no joint itself (rule 3) and makes nothing (rule 4). Its switch in off.txt / off-live.txt: spinestill.
#pragma once
#include <string>

namespace vr8::spinestill {

void pose();      // post-PrepareRendering, before the joint writer's flush
std::string state_json();   // "spinestill":{"deg"}: how much is taken out of the stomach now

} // namespace vr8::spinestill
