// nodock.h -- rebuild 2 (2026-12-01, RE8-105 step 2; design item 26, b178's nodock.cpp): praydog's own left-hand dock
// switched off while a gun is in hand, so our grip zones (leftgrip.h) place the left hand and his two-handed dock never
// fights them (b178, 2026-10-28: with his dock on, the hand "still docked on the rifle grip ... like holding a pistol").
//
// How (b178's, measured there for weeks): praydog's dock finds the game animation's left-hand joint through
// via.motion.Motion.getJointIndexByNameHash with the left hand IK's joint hash. While this part is on, HIS asks for that
// hash are answered with joint 0 (the root, at the feet), so his dock never comes within reach. Only asks that return into
// REFramework's own module are touched: the game rebuilds its IK joints through the same call (b178, 03:12: a crash when
// the game's own asks were answered too).
//
// RULE 8: the hook runs on the game's worker threads too. It only compares its own arguments with two numbers the main
// thread put in atomics (the hash, on/off) and changes its own return value. No game call, no object, no log line in it.
#pragma once
#include "base.h"

namespace vr8::nodock {

void install();      // first game frame (the type database must be up), main thread
void frame();        // UpdateBehavior pre: on whenever a gun is in hand and the hands are the player's
bool on();

} // namespace vr8::nodock
