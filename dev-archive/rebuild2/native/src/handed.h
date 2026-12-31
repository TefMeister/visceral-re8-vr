// handed.h -- rebuild 2 (2026-12-31, RE8-274): THE LEFT-HANDED PROFILE: the gun in the LEFT hand, the right hand works on it.
//
// Tefa, 2026-12-30: "this work will get used to make a left handed profile as well, so this work is more improtant than just the spare gun";
// and of the sticks: "no they stay the same".
//
// THE SHORT WAY (modding-notes 2026-12-30a sections 15 and 17, tried 2026-12-31: 2026-12-31a section 9). The gun stays the game's own RIGHT-hand
// weapon in everything: its shot, rounds, holsters, menus. Only its BODY hangs on the left hand's weapon joint, by its own right-hand
// mounting mirrored, as the spare handgun's does. praydog's aim is read off the gun's own muzzle, so it follows by itself. Then:
//     sides.h           the holder is the left hand, the worker the right one: grips, triggers, zones, holds, poses, all mirrored
//     lua/re8_vr.lua    shoots and aims by the holder's trigger and grip (bridge slot S_GUN_LEFT)
//     holsters, pouch   the four spots and the pouch change sides; the left hand draws
//     fingers.cpp       the left hand takes the right one's grip, mirrored; the right one is an empty hand
//
// WHICH GUNS, the first form: those with a magazine and no bolt (fits() below). Every other thing stays in the right hand and is right-handed in
// every way: the revolvers, the shotguns fed by hand, the GM 79, the F2's bolt, the knife, the throwables. The left hand on a long
// gun's front does not steer it yet when the hands are changed. The spare handgun needs the left hand: it stays in its holster.
//
// handed.txt in the data folder: "left" or "right" (its first word), read again every 2 s; no file = right. Switch in off.txt: handed.
// In a scene, and while the game moves the arms, the gun goes back on the right hand: the game's moves are made for that one.
#pragma once
#include "base.h"

#include <string>

namespace vr8::handed {

void frame();                  // UpdateBehavior pre, after gun::refresh(): the file, does the gun in hand belong in the left one; asks of the gate
bool hung_on_left(MO* gun);    // this gun's object hangs on the left hand now (gun.cpp)
bool hung();                   // ... any
void pose();                   // PrepareRendering post, beside spare::pose(): the left hand's weapon joint at its base
std::string state_json();      // ,"handed":{...}

} // namespace vr8::handed
