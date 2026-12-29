// medhand.h -- rebuild 2 (2026-12-29, F-728 / RE8-351): THE MED BOTTLE IS TAKEN INTO THE RIGHT HAND, AND ONLY RT DRINKS IT.
//
// Asked for by RG in the right back spot (backspots.cpp) or the med's card (holsters.cpp). It is the GAME'S OWN bottle, by the calls
// praydog's loader makes for its heal gesture (REFramework, RE8VR.cpp update_heal_gesture; read 2026-12-29), each tried by itself on the
// pretend headset the same night [measured, n=1: in the hand, drawn, 4 meds then 3, the health full]:
//   take    the med item's setActive(true), the weapon change's removeWeaponWithNoAction, the equip controller's equipObject(its object)
//   drink   the weapon change's requestUseItem(item, false, false)
//   back    removeWeaponWithNoAction, setActive(false)
// The rules (stays with the grip let go, back when asked again, ...) are medrules.h's; all of it goes through the request gate.
//
// PRAYDOG'S OWN GESTURE IS OFF WHILE THIS PART IS ON (bridge::S_OWN_MED; lua/re8_vr.lua, update_player_gestures). His fires on RG anywhere
// within 35 cm of the head and a little behind it, whatever the hand holds: with a med in the case it took the knife drawn at the left
// shoulder away again and put a bottle there [measured 2026-12-29: 8 of 8 draws of Tefa's wear of 2026-12-27 fit, and healgrab.py].
//
// The bottle's turn in the hand is praydog's (the game has it lying "all weird", his words). The fingers: Hand Poser's "no gun @ med bottle"
// for the right hand, Tefa's to make; until then the empty hand's. Switch "medhand" in off.txt: RG drinks at once as before (heal.h) and
// praydog's gesture is back.
#pragma once
#include <string>

namespace vr8::medhand {

void ask(const char* who);     // from a part's frame step: into the hand, or back when it is there
void frame();                  // UpdateBehavior pre, after gateload (it holds RT back from the game while the bottle is in the hand)
void pose();                   // PrepareRendering post: the bottle's turn in the hand
bool held();                   // the bottle is in the right hand
void leave();                  // ONLY from a request the gate makes: a weapon is about to be drawn, the bottle goes first
std::string state_json();      // ,"med":{...}

} // namespace vr8::medhand
