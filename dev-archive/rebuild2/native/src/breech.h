// breech.h -- rebuild 2 (2026-12-25, RE8-224): THE GUNS THAT OPEN TO LOAD: the Handcannon PZ's swing-out drum and the GM 79's
// break-open barrel (the Wolfsbane loads through a cover with the gun in the left hand: gateload.h). The rules are
// breechmath.h's (tested with no game); this file feeds them the hands and moves the gun's parts and the left hand.
//
// HANDCANNON: LG on the drum, LT held and the hand dragged 5 cm out to the gun's left: it opens. Muzzle up (30 degrees) with it
//   open: the spent cases fall out. LG at the ammo pouch takes as many rounds as there are empty chambers; brought to the drum
//   with LG still held the hand docks; each LT puts one in. LT with none in the hand shuts it, or a flick of the gun hand
//   right or up with the left hand off the drum.
// GM 79 (Tefa 2026-12-25): right B (a tap) flicks the latch open. LG on the barrel's top or its front grip + LT and a nudge down
//   (2 cm) opens it all the way, a nudge up shuts it and its latch; a flick of the gun hand down or up does the same.
//   A grenade from the pouch (LG) brought to the chamber's end: from there the animation has it, LG or not: a spent case still
//   in there comes out first and stays in the hand until LG is let go, the live one goes in. LG there with an empty hand takes
//   the case out; LG + LT a live one (back to the carried ammo).
// No shot goes off while any of it is open (S_BLOCK_FIRE), and the game's own reload of these guns is skipped (reloadhook.h).
//
// THE ZONES are rows the EVP app already shapes (leftgrip.h): "part" = the drum / the top of the barrel, "grip" = the GM 79's
// front grip, "well" = its chamber end. The "default" rows of zones.json are tuned for pistols and do not count for these guns.
//
// The gun has ONE grenade joint, so the live one is drawn with it and the spent case with our own model (poolshow.h).
//
// NOT HERE YET (the old build had them): sounds, the choice between the two kinds of grenade, the bands on the live ones. Switch "breech" in off.txt. [compile-verified 2026-12-25]
#pragma once
#include "fingermath.h"
#include "leftgrip.h"
#include "posemath.h"

#include <string>

namespace vr8::breech {

bool ours();                  // the gun in hand opens to load and is loaded by hand (all three)
bool works();                 // ... and its parts were found: only then is the game's own reload skipped
void frame();                 // UpdateBehavior pre, after rack::frame() (it writes the fire block after it)
void pose();                  // PrepareRendering post, beside partmove::pose(): the drum, the barrel, the latch, before the hands read them
void hands();                 // ... after leftgrip and the wall: the rounds, the left hand on a case

// how many chambers of the gun in hand are KNOWN to have nothing in them (the other empty ones hold spent cases)
int emptied();
void set_emptied(int n);

// for leftgrip.cpp: where the "part" zone sits; the hand on a part rides it (back = the other way, for a hold being learned);
// the left hand is on a case or a round (no dock then)
bool anchor(Vec3& world);
void carry_hand(leftgrip::Part part, Vec3& p, Quat& q, bool back = false);
bool hand_busy();
bool well(Vec3& centre, float& radius_m);   // where a round goes in, the case comes out (the Wolfsbane: its cover)
float well_dist();                          // the fingertips from it; -1 = not known

bool round_in_hand();         // the left hand's fingers are on a round or a case (handpose.cpp's "shell in hand")
bool in_pouch();
bool tube(fingermath::Tube& t);   // ... as a shape the fingers close on
std::string state_json();     // ,"breech":{...} for evp_state.json

} // namespace vr8::breech
