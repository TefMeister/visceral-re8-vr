// sparefire.h -- rebuild 2 (2026-12-30, RE8-273): THE SPARE IS FIRED BY THE LEFT TRIGGER.
//
// The spare (spare.h) is a weapon the game knows, but its shooting (app.PlayerGun) is for the right hand's alone. So the left trigger asks the
// weapon itself, in the game's own words, what the game does for a shot of the right hand [measured 2026-12-30, simulator, q_shot_watch.lua:
// shoot -> expendBullet, createBullet, createBulletImple, shootEvent, shootCommon, callWeaponEffect; then shootEnd]:
//   shoot(ray, not aiming, a real round, the round is spent)   along the muzzle joint; the round goes, the bullet, the sound, the flash and the
//                                                              smoke come [verified-live 2026-12-30 by hand through the probe, n=2: 5 -> 4 -> 3]
//   shootEnd()
//   requestMotion(Attack | LastShoot)                          the gun's own clip: the slide runs back and home, or stays back on the last round
//                                                              [verified-live 2026-12-30 by hand, n=1 each]
// One pull = one shot (both pistols are single fire), no faster than the gun's own ShootableTime; the rule is sparerule.h's Trigger.
// The slide of an empty spare stays back (EmptyIdle) and comes home when it has rounds again (Idle): the game does that for the right hand only.
// All of it goes through the request gate (RULE 5). Switch "sparefire" in off.txt. [compile-verified 2026-12-30; this file never run]
#pragma once
#include <string>

namespace vr8::sparefire {

void frame();                // UpdateBehavior pre, before gate::run(): a pull now is a shot in this same frame
bool shot(float& frame);     // the spare's shot is on: which frame of its clip (60 a second), for the kick
std::string state_json();    // ,"sparefire":{...}

} // namespace vr8::sparefire
