// bbutton.h -- rebuild 2 (2026-12-22, RE8-246 step T1): THE RIGHT B BUTTON HAS TWO JOBS, told apart by time.
//
// Tefa, 2026-12-22: "B held opens the weapon tablets"; the short press (the magazine drop) moves to "let go before
// 0.25 s": "yes, right thumb has to do a little flick when let go". B held 0.25 s is the weapon-wheel hold of every
// Visceral mod.
//
//   tapped()   one frame: B was let go before HOLD_S. The magazine drop reads this (reload.cpp), no longer B's press.
//   held()     B has been down for HOLD_S or longer (the weapon tablets read this).
//   the game   never sees B while this part manages it; a tap is handed to it afterwards as a short pulse of GAME_PULSE_S
//              (its own reload still runs on B for the shotguns). Bridge slot S_GAME_B, read by re8_vr.lua one frame later:
//              0 = B as the controller has it (this part is not managing), 1 = no B, 2 = B pressed.
//   the flick  flick() starts a short bump of the right thumb (FLICK_DEG over FLICK_S); fingerwall.cpp adds thumb_deg()
//              to the thumb's bend the way it adds the trigger pull to the index.
// It manages B only in play with the hands the player's (headset active, no cutscene, a player); the script hands B
// over untouched while the case (the inventory) is open. Switch "bbutton" in off.txt: off = B as it was before b308.
#pragma once
#include <string>

namespace vr8::bbutton {

constexpr float HOLD_S = 0.25f;         // shorter = a tap, this long = the hold (every game's weapon-wheel time)
constexpr float GAME_PULSE_S = 0.10f;   // how long the game sees B after a tap
constexpr float FLICK_S = 0.18f;        // the thumb's flick, there and back
constexpr float FLICK_DEG = 14.0f;      // how far (the sign = which way: + curls in, as the finger bend does)

void frame();           // UpdateBehavior pre, before every part that reads it
bool managing();        // false = the switch is off or not in play: a reader falls back to B's press. TRUE and silent (no tap, no hold) while one of the
                        // game's screens or our options screen is up (2026-12-29: false there made every B in a menu the reload's raw B: the magazine dropped)
bool tapped();
bool held();
float held_s();         // how long B has been down (0 when up)
void flick();           // the thumb's flick starts now
float thumb_deg();      // the right thumb's extra bend now (degrees)
std::string state_json();   // ,"bbutton":{...} for evp_state.json

} // namespace vr8::bbutton
