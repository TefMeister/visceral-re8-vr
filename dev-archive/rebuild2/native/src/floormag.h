// floormag.h -- rebuild 2 (2026-12-22, RE8-222): THE THROWN-AWAY MAGAZINE LIES ON THE FLOOR.
//
// Until now a dropped magazine was drawn falling for FALL_S and was gone (reload.h, "not in this step"). The old build
// (reload_throw.cpp + magthrow lua, simulator only, never seen by Tefa) made a new object per magazine at run time and
// cast a ray per step; both break rebuild 2's rules (rule 4: nothing is made while a part is at work). So, written fresh:
//   - reload.cpp asks reached() while its magazine falls; at the floor it hands the magazine over with land() and its
//     own falling one is gone that frame.
//   - THE FLOOR is the height of the player's own object in the game world (where Ethan stands). No ray: on stairs
//     or a ledge the magazine lies at the height of Ethan's feet, not on the step below.
//   - land() lays it on its side (its long axis level, the way it was turned kept) a little above the floor, and it
//     lies there LIE_S; drawn by the pool's SECOND copy of that gun's magazine (pool.h mag_copy, which = 1), so the
//     copy the hand uses for the spare is free at once. One lying magazine per gun: the next one dropped takes its place.
//   - gone with the scene (a load, a death): the pool lets its copies go and this file forgets what lay there.
// 2026-12-26 (RE8-293): A THROW'S OWN SPEED: a magazine let go of leaves with the hand's swing (throw_speed below), flies and
// comes to lie where it reaches the floor; the rounds are banked as before, the count never changes for a throw.
// NOT HERE: a bounce or a tumble; the landing sound (the old build never found one: its land_sound was empty; the game plays
// a sound on an object's own sound box, and the lying copy has none: to be looked for with the game running). Switch "floormag" in off.txt. [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "base.h"

#include <string>

namespace vr8::floormag {

bool reached(const Vec3& world);   // this falling magazine is at the floor (false while the floor is not known)
void land(const Vec3& world, const Quat& turn, int rounds);   // the gun in hand's magazine comes to rest here
void pose();                       // PrepareRendering post, BEFORE pool::pose(): the lying magazines asked of the pool
// 2026-12-26 (RE8-293): the speed a magazine let go of RIGHT NOW leaves the left hand with, the game world, metres a second
// (throwmath.h: the hand's way over the last 0.08 s; a hand held still gives none and it falls straight). Switch "magthrow".
Vec3 throw_speed();
std::string state_json();          // for evp_state.json: ,"floormag":{"n":1,"floor_y":..,"at":[x,y,z]}

} // namespace vr8::floormag
