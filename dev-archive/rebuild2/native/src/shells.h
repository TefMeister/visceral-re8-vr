// shells.h -- rebuild 2 (2026-12-19, RE8-207): SHELLS INTO A PUMP SHOTGUN BY HAND (the M1897, the W870).
//
// Tefa, 2026-12-19: "please do the shotgun in the same save as well, you do need to summon some shotgun ammo to do the
// hands putting shells into the weapon animation". The old build had it (dev-archive/native reload.cpp + shell2.lua); the
// rebuild had not reached the shotgun yet (memory: Village from zero, in play order). Written fresh on rebuild 2's parts:
//   TAKE     LG pressed with the left controller inside the ammo pouch (reload.h pouch_spot; LG already held coming in
//            counts too), a pump shotgun in hand, rounds carried and room in the gun: a shell is in the left hand. It is the
//            pool's copy of the gun's own mesh with its Body 100 m away and its "Bullet" joint (the shell) placed in the
//            hand at the HOLD below (pool.h mag_copy, the same copy the spare magazine uses). The left fingers take the
//            spot "shell in hand" (handpose.cpp) and close onto the shell (fingerwall.cpp: the shell is one of the shapes
//            they wrap on).
//   IN       the shell's middle within PORT_R of the gun's own "Bullet" joint at rest (the loading port under the
//            receiver): it leaves the hand and slides in over SLIDE_S: onto the port turned as the gun's own shell, then
//            DEPTH along the barrel into the tube. At the end the game's own reload(1) takes one round from the carried
//            ones (gate.h, rule 5) and the counter is told.
//   LET GO   LG let go before the port: the shell goes back to the pouch (nothing was taken from the carried rounds).
// shells.txt in the data folder (read again every 2 s): the hold, x y z cm and three turns in degrees in the left hand
// joint's own axes, then the port's reach cm, the slide's seconds and its depth cm. Switch "shells" in off.txt.
// 2026-12-26 (RE8-296, Tefa: "no LT presses, automatically loads 2 shells with hand animated to push in the shells"): ONE GRAB TAKES
// TWO (one if only one is carried or the gun has room for one: shellrules.h). At the port the first slides in, the hand pulls back
// out while the second moves under the thumb (BETWEEN), the second slides in: one round asked of the game at each slide's end.
// From the port on it finishes by itself, LG held or not, the controller near or far (the hand is the part's until the end). The
// second shell is the pool's copy "which 2". shells.txt, four more numbers: the seconds between the two; where the second lies
// beside the first (x y z cm). Switch "twoshells" in off.txt: one shell a grab, as before.
// [compile-verified 2026-12-26; the rule self-tested with no game; never run]
#pragma once
#include "base.h"
#include "fingermath.h"

#include <string>

namespace vr8::shells {

void frame();          // UpdateBehavior pre, after reload::frame(): the pouch, LG, the round through the gate
void pose();           // PrepareRendering post, BEFORE pool::pose(): the shell placed (in the hand, or sliding in)
bool in_hand();        // a shell is in the left hand (or sliding in from it)
int count_in_hand();   // 2026-12-26 (RE8-296): how many are still in the hand (2 = two, before the first has gone in)
bool in_pouch();       // the left controller is inside the ammo pouch with a shotgun out
// 2026-12-29 (F-724, Tefa: "B still automatically reloads the shotgun, so does the last shot"): a pump shotgun is loaded by hand, so the
// game's own reload is skipped for it as for the magazine guns (reload.cpp hands this to reloadhook.h). "shells" or "shotblock" in
// off.txt: the game's own reload is back (tools/sim/reloadarm.py needs it). Our rounds go in by another call and are not touched.
bool by_hand_only();
bool tube(fingermath::Tube& t);   // the shell as a shape the left fingers close onto (world); false = none
std::string state_json();         // for evp_state.json: ,"shells":{...}

} // namespace vr8::shells
