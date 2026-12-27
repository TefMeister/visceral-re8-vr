// accuracy.h -- rebuild 2 (2026-12-26, RE8-230, the port of b114-b178's accuracy.cpp; the reader's note of 2026-12-22):
// HANDGUN ACCURACY FROM HOW IT IS HELD AND HOW FAST THE PLAYER MOVES. Tefa's nine numbers and the sums: accuracymath.h.
//
// WHICH GUNS: the magazine handguns only (the gun table's MAG + PISTOL: M1911, LEMI, V61, S.T.A.K.E, Samurai Edge, USM-AI and
// their copies), as b178, AND THE REVOLVERS (Tefa 2026-12-27: "yes"; the table's PISTOL + CYLINDER: M1851 Wolfsbane, Handcannon PZ).
// Every long gun keeps the game's own scatter. [the revolvers: compile-verified 2026-12-27, never run]
//
// THE HOLD, on rebuild 2's own states: BOTH = the left hand holds a part of the gun (leftgrip's dock, LG held) with nothing
// in it; MAG = the same with a spare magazine or the old one in that hand; ONE = everything else, a magazine merely carried
// too. (b178's "LG within 12 cm of the well" stood in for a dock that did not exist yet: gone.) A hand on the SLIDE is ONE
// hand (Tefa 2026-12-27: "no"; it counted as both hands on 2026-12-26). [compile-verified 2026-12-27, never run]
//
// THE LEVER [reported: re-village-scope-vr dossier 9bk / 9bl, proven there on the sniper rifle; b178 on the LEMI, simulator,
// 2026-11-11, n=3 a class]: for each bullet the game calls app.WeaponGunCore.createBullet (argument 2: a via.Ray, its
// direction 16 bytes in) and then createBulletImple (argument 3: a pointer to the bullet's turn, already scattered). In a
// PRE hook on the second, the turn is written again: the clean aim along the ray, then our own cone.
// RULE 8: the hooks only read their own arguments and plain numbers prepared on the main thread, and write through the
// call's own argument; nothing of the game is called from them, and they do not log: each shot is put in a small record
// and frame() prints it. Every read and write of an argument is guarded: a wrong guess costs a shot left as the game made
// it, never the game.
//
// accuracy.txt in the data folder (read again every 2 s; no file = Tefa's table): nine percentages (one hand: running,
// walking, still; a magazine in the hand; both hands), then the cone in degrees, the walking and the running speed (m/s).
// Switch "accuracy" in off.txt. [compile-verified 2026-12-26; the sums self-tested with no game; never run in rebuild 2]
#pragma once
#include <string>

namespace vr8::accuracy {

void frame();                 // UpdateBehavior pre, after reload::frame() and the left grip's: the classes, the hooks, the log
std::string state_json();     // for evp_state.json: ,"accuracy":{...}

} // namespace vr8::accuracy
