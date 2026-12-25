// gateload.h -- rebuild 2 (2026-12-25, RE8-224): THE WOLFSBANE LOADED THROUGH ITS COVER, the gun in the left hand and the right
// hand putting the rounds in. The rules are breechmath.h's Gate (tested with no game); the carry is boltright.h's method.
//
//   right B (a tap)   the thumb flicks the loading cover (the gun's Lid) open; one spent case comes out. B again shuts it.
//   LG, anywhere      with the cover open: the LEFT hand takes the gun by the drum and carries it, the right hand is free
//   RG at the pouch   takes as many rounds as the drum has room for; RG held to the cover: the right hand docks there
//   RT                puts one in, and the left hand turns the drum one chamber by itself, a spent case falls out (Tefa
//                     2026-12-25; LT did it before): only then the next goes in, an RT that came too early right after
//   the last one in   the right hand goes back to the grip, the thumb shuts the cover, the gun eases back onto the right
//                     controller; LG still held: the left hand takes the two-handed hold
//   LG let go         the gun goes back to the right hand; the cover stays open
// Worn by Tefa in the old build ("the reload system works and feels awesome!", 2026-11-01). The numbers: breechset.h.
//
// NOT HERE YET (the old build had them): the thumb's lift over the hammer before the cover opens, the rest of a grab lying in
// the palm, the palm on the hammer and fanning, sounds. Switch "breech" in off.txt. [compile-verified 2026-12-25]
#pragma once
#include "base.h"

#include <string>

namespace vr8::gateload {

bool ours();               // the Wolfsbane is in hand (and "breech" is not switched off)
bool works();              // ... and its drum and cover were found
bool active();             // the left hand has the gun (or it is on its way back): the right hand is not the gun's
void frame();              // UpdateBehavior pre, after breech::frame()
void carry();              // PrepareRendering post, beside boltright::carry(): BEFORE everything that reads the gun
void hands();              // ... after leftgrip and the wall: the right hand, the rounds
bool gun(Vec3& p, Quat& q);        // where the gun is carried; false = not carried
bool gun_hand(Vec3& p, Quat& q);   // ... and where its grip's hand would be (the left hand's hold is measured from it)
bool right_free();         // the right hand is off the grip: no grip pose on it
void turn_hand(Vec3& p, Quat& q);  // the left hand on the drum, moved round with its turn
int rounds();              // in the right hand
// for breech.cpp, which answers for all three guns
bool anchor(Vec3& world);
bool well(Vec3& centre, float& radius_m);
float well_dist();
std::string state_json();

} // namespace vr8::gateload
