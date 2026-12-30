// trigger.h -- rebuild 2 (2026-12-19, RE8-209): THE GUN'S TRIGGER MOVES WITH THE TRIGGER FINGER.
//
// Tefa, 2026-12-19: "one thing we need to do is get the weapon trigger to move with the trigger finger pull".
// The controller's trigger reaches the mod as held / not held (bridge.h S_R_TRIGGER; the VR layer hands over no pull
// amount), so the pull is given a short travel of its own: held, it runs to 1 over PULL_S; let go, back to 0 over
// RELEASE_S, both on an ease. The same number turns the gun's own "Trigger" joint back about its own x axis by TRIGGER_DEG
// and curls the right index by FINGER_DEG (shared over its three joints as the finger bend is: fingerwall.cpp adds it to
// the index's bend, one extra turn a joint a frame), so the finger and the trigger move together.
// trigger.txt in the data folder (read every 2 s): trigger degrees, finger degrees, pull seconds, release seconds (a
// minus sign turns either the other way). Switch "trigger" in off.txt. [compile-verified 2026-12-19]
#pragma once
#include <string>

namespace vr8::trigger {
void pose();            // PrepareRendering post, before fingerwall::pose(): the pull, the gun's Trigger joint
float finger_deg(int hand);   // that hand's index: its extra curl now (degrees); 0 = left, 1 = right
std::string state_json();
} // namespace vr8::trigger
