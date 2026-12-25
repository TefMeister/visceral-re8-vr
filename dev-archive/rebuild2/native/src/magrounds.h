// magrounds.h -- rebuild 2 (2026-12-25, RE8-225; b178's magdisp.cpp was read, nothing copied): THE MAGAZINE OUT OF THE GUN LOOKS
// AS FULL AS ITS OWN ROUNDS.
//
// Tefa, 2026-10-31: "we need to change the mag that goes in full from the pouch when the gun is empty, also the mag in hand
// changes to the empty model when that one last round is fired. the empty mag model should only be the one that comes out of
// the gun when all but one ammo is depleted".
//
// HOW THE GAME DOES IT [inferred-static 2026-12-25, re8.exe: the type database and the code]: app.WeaponGunCore.lateUpdate runs
// execSwitchVanishEmptyPartsDisp EVERY FRAME; while the gun's IsEnableVanishEmptyPartsDisp is true it switches every mesh part in
// the list switchVanishEmptyPartsDisp: off when the gun's count is 0, on otherwise (and always on when a check on the player's
// status says so: endless ammo, [hypothesis]). The magazine in the hand is the gun's own mesh, so the GUN's count ruled its look.
// [measured, kept logs of 2026-11, four guns]: b178's part only wrote the parts; with the gun at 0 it found them off again at all
// 67 follow-up looks, one a second, each at the first frame it was allowed to look.
//
// SO THIS PART TAKES THE GAME'S SWITCH, IT DOES NOT FIGHT IT: while the look is ours the flag is false (the game then leaves
// the parts alone) and the parts are written once; when the magazine is home the flag goes back to true and the game shows its
// own look on that very frame. ONE WRITER AT ANY MOMENT, told apart by the flag. Every frame the look is ours the first part is
// read back: if somebody switched it, that is counted, said in the log and written again.
//
// OURS while: the gun's own magazine is out (in the hand, falling, on its way in: reload::rounds_out()), or it is in and a rack
// is due (rack::due(): the rounds are there, the game counts none). Never on the pool's copies: those are pool.cpp's, by their
// own rounds, but the list comes from here (parts()): the flag cannot be asked while it is held false.
//
// WHICH GUNS have such parts [measured, kept logs 2026-11 to 2026-12]: LEMI, M1911 and F2 part 50, Samurai Edge part 2. None: V61,
// SYG-12, WCX, S.T.A.K.E, USM-AI, Dragoon (their magazine has one look), and every gun loaded round by round.
// Switch "magrounds" in off.txt. [compile-verified 2026-12-25, never run]
#pragma once
#include <string>

namespace vr8::magrounds {

constexpr int MAX = 16;           // mesh parts in one gun's list (every gun seen so far: 0 or 1)

void frame();                     // UpdateBehavior pre, after reload::frame() and rack::frame()
int parts(int (&out)[MAX]);       // the gun in hand's rounds parts: how many; 0 = its magazine has one look only
std::string state_json();         // for evp_state.json: ,"magrounds":{"look":1,"out":9,"part":50,"shown":true,"again":0}

} // namespace vr8::magrounds
