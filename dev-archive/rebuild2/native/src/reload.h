// reload.h -- rebuild 2 (2026-12-02, RE8-105 steps 3 and 4): THE MAGAZINE BY HAND, with two magazines, the LEMI first.
//
// Tefa, 2026-12-01 23:2x ("functional but not too realistic"): "still have the 2 mag system, it's cool and actually
// accurate to the flat game. so step 1 - have mag1 in the chamber and take another mag, mag2 from the pouch 2- bring
// hand to the mag1, while holding mag2 with LG and it docks under mag1 that is still in the gun 3 - pressing B then
// releases mag 1, so it can be pulled out by the player and when it gets pulled out completely, we model a hand
// animation that after the game knows that mag1 is now out of the chamber, hand automatically inserts mag2, while
// still holding on to the mag1 that just got taken out of the gun. normally, if no second mag is in hand, then hand
// just docks under mag1 and B ejects it into Ethan's hand. when no hand is docked, it just falls on the ground or
// wherever it lands on and player has to grab a new one from the ammo pouch."
//
// AS BUILT (each line is one of his five):
//   1. LG at the ammo pouch (the left hip spot) with the magazine still in the gun: a SPARE in the left hand (the
//      pool's second magazine, pool.h), held while LG is held.
//   2. The hand with the spare, LG still held, comes into the gun's magazine zone: it docks under the magazine
//      (leftgrip.h takes it without a fresh press).
//   3. Right B with the hand docked: the gun's magazine is released and rides the hand. Pulled PULL_OUT cm from where
//      it sat it is out: with a spare in the hand the spare then goes in BY ITSELF (the hand carries it up and stays
//      under it for a moment), and the magazine that came out stays in the palm until LG is let go.
//   4. No spare: the hand docked under the magazine, B: it is in Ethan's hand. Brought back to the well it goes in
//      again with its own rounds; let go, it falls.
//   5. Nobody docked, B: it falls out of the gun. A new one comes from the pouch (LG there) and goes in at the well.
// The rounds: a round stays in the chamber when a magazine with rounds comes out; a magazine keeps its own rounds;
// a fresh one is filled from the carried rounds by the game's own reload(); a dropped magazine's rounds are never
// lost (they are counted into the next fresh one before the carried rounds are touched). The game's own reload is
// skipped for a gun this file handles.
//
// NOT IN THIS STEP: the rack after an empty gun (step 5: until then a gun reloaded from empty fires at once), rumble
// and sounds (step 6), the poses (Hand Poser, step 7), the thrown magazine lying on the floor (it falls and is gone).
//
// On the frame: the magazine's joints, the hand while it seats the spare, and the second magazine go through the
// joint writer; every change to the rounds goes through the request gate; the second magazine is the pool's; the
// hook on the game's reload request reads one flag (rule 8); switch "reload" in off.txt. reload.txt in the data
// folder (read again every 2 s): well cm, pull-out cm, then the pouch: right cm, up cm, forward cm, size cm.
// [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "base.h"

namespace vr8::reload {

void frame();          // UpdateBehavior pre, after the request gate: the buttons, the pouch, the steps
void pose();           // PrepareRendering post, before jointwriter::flush(): the magazine, the spare, the hand
bool mag_seated();     // the magazine of the gun in hand sits in the gun (also true for a gun this file leaves alone)
int rounds_out();      // 2026-12-25 (RE8-225, magrounds.h): the rounds in the magazine that is OUT (the hand, the air, its way in); -1 = it is in, or none
bool well(Vec3& centre_world, float& radius_m);   // where a magazine goes in, for the Grip Zones window and its sphere
// while a magazine is in the left hand: how far IT is from the well's middle, metres (what the well goes by; the hand
// itself is a hand's width away from the magazine it holds); -1 = no magazine in the hand
const char* draw_word();   // did pose() draw the magazine last frame ("yes"), or why not
float well_dist();
// 2026-12-05 (puppet.h, RE8-107): a move on the app's slider.
//   mag_hand_target: where the left hand IK's target must be for the hand to hold this gun's magazine `off` metres from
//                    its seat (the gun's own axes), by the hand's own hold of it; false = no such gun in hand
//   puppet_take:     the seated magazine is in the puppet hand now (the same state as after a pull-out); while it is,
//                    the well's own last bit is off: the slider is the way in
//   puppet_seat:     it is seated again with its own rounds (also called when the puppet hand goes away)
bool mag_hand_target(const Vec3& off, Vec3& p, Quat& q);
void puppet_take();
void puppet_seat(const char* why);
bool in_pouch();       // 2026-12-16 (RE8-150): the real left hand is inside the ammo pouch's sphere (for the hand's pose there)
bool pouch_spot(Vec3& room, float& radius_m);   // 2026-12-19 (RE8-207): the ammo pouch in the room (shells.cpp uses it for any gun)
float path_step();     // 2026-12-14 (RE8-140): the step on the magazine's guided way in while it is on it (pushed, or finished by the game); -1 = not on it
int state_code();      // for the walk file: 0 seated, 1 released, 2 in the hand, 3 falling, 4 out, 5 going in, 6 on its path (pushed
                       // by the hand), 7 finished by the game (2026-12-06); +10 a spare, +20 the old one in the palm

} // namespace vr8::reload
