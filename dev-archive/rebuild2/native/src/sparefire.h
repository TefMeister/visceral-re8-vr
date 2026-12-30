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
// One pull = one shot, or shots for as long as it is held on a gun the game lets fire on (enableFullAuto: the M1911, not the LEMI), no faster than the gun's
// own ShootableTime; the rule is sparerule.h's Trigger.
// The slide of an empty spare stays back (EmptyIdle) and comes home when it has rounds again (Idle): the game does that for the right hand only.
// THE PLACE OF THE SHOT. The gate says yes (RULE 5), and the shot is made in the same frame from inside THAT gun's own update: asked anywhere else, the game's effect maker throws (IndexOutOfRange, in either hand, at nine moments of the frame) and the LEMI has no flash and
// no smoke; from inside its update both come, in the left hand too [verified-live 2026-12-30, simulator, n=1 each]. The M1911 makes its flash another way and
// never minded. THE ONE EXCEPTION TO RULE 8: that update runs on a helper thread five times out of six, and so does the game's own shot, the right hand's, from
// the player's action tree [verified-live 2026-12-30, simulator, n=8 shots]; waiting for the main thread failed 5 of 6. So the hook makes this one call (shoot)
// wherever it is, touching nothing else of ours; the count, the kick, the rumble, the clip and shootEnd are the main thread's, in and after the same frame.
// No update by the next frame: the shot is made at the gate after all.
// All of it goes through the request gate (RULE 5). Switch "sparefire" in off.txt.
#pragma once
#include <string>

namespace vr8::sparefire {

void frame();                // UpdateBehavior pre, before gate::run(): a pull now is a shot in this same frame
void after();                // the frame's last part, right after spare::pose(): what came of the shot; before the kick reads it
bool shot(float& frame);     // the spare's shot is on: which frame of its clip (60 a second), for the kick
std::string state_json();    // ,"sparefire":{...}

} // namespace vr8::sparefire
