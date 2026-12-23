// rack.h -- rebuild 2 (2026-12-22, RE8-223 step 1; the reload's "step 5"): AN EMPTY GUN THAT GETS A MAGAZINE NEEDS A RACK
// BEFORE IT FIRES.
//
// Tefa's rule for every game (2026-12-17): a magazine + 1 in the chamber, and a rack only after running dry.
// b178 (rack.cpp) learned the hard part (b096, 2026-11-09: "the slide closes as soon as the mag is in"): the game holds
// an EMPTY gun's slide back by itself and lets it go the moment the gun counts as loaded. So this file never fights
// the slide. It keeps the gun EMPTY for the game:
//   1. reload.cpp seats a magazine into a gun whose chamber was empty: the rounds it just put in are TAKEN BACK and
//      kept here for that gun (hold_back(), inside the reload's own gate request). The game still sees an empty gun:
//      the slide stays back, the trigger clicks dry, the counter says 0.
//   2. The player works the part (partmove.cpp: the hand docked on it with LT, or the app's slider): pulled to FULL or
//      past it (a slide the game holds back is there already when it is taken), then let go.
//   3. The kept rounds go into the gun through the request gate; the game lets its slide run home by itself.
// A magazine pulled out again before the rack takes the kept rounds with it (take_back()). What is kept is per gun,
// so a rack still due survives putting the gun away (b178's Kept, Tefa 2026-10-24).
// KNOWN GAP: the kept rounds are not in the game's record while a rack is due; a save made in that moment loses them.
// STEP 2 (2026-12-22), PUMP GUNS: after every shot that leaves a shell in the gun, and after the first shell into an
// empty gun, the pump is due: the right trigger is not handed to the game (bridge slot S_BLOCK_FIRE, read by
// re8_vr.lua) until the pump is pulled to FULL and pushed back under PUMP_HOME (or let go). The shells stay in the
// game's record (shells.cpp counts them), so nothing is kept back here and a save loses nothing.
// The F2 (bolt action) follows the pump's rule with its bolt: worked after every shot (2026-12-22).
// The bolt's lift: partmove.cpp; the right hand on a bolt: boltright.cpp; the spent case: eject.cpp. A bolt that is due is kept shut (partmove::keep_shut).
// Switch "rack" in off.txt. [compile-verified 2026-12-22]
#pragma once
#include "base.h"

#include <string>

namespace vr8::rack {

constexpr float FULL = 0.85f;      // pulled this far (0..1) counts as worked
constexpr float PUMP_HOME = 0.30f; // a pump must come forward again under this to count
constexpr float HOME = 0.60f;      // ... and let go, or back under this while still held, finishes it

void frame();                      // UpdateBehavior pre, after reload::frame(): the pull watched, the kept rounds given
// ONLY inside a request-gate ask: the gun in hand was empty and has just been given rounds: take them back and keep
// them until it is racked. false = this gun needs no rack (or the part is switched off): nothing done.
bool hold_back();
// the magazine leaves the gun in hand: the rounds kept for a rack go with it (0 = none were kept)
int take_back();
// our own write of the round count (a magazine leaving with its rounds), said from inside the same request-gate ask:
// the pump / bolt watch must not take it for a shot (2026-12-23: B on the F2 with 2 rounds left "a shot: its bolt is due")
void ours(int change);
bool due();                        // the gun in hand waits for its rack
bool pump_due();                   // the pump gun in hand waits for its pump (no shot until then)
std::string state_json();          // for evp_state.json: ,"rack":{"due":true,"kept":10,"worked":false}

} // namespace vr8::rack
