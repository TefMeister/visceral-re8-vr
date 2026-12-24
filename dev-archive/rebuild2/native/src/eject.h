// eject.h -- rebuild 2 (2026-12-22, RE8-223): THE SPENT CASE LEAVES WHEN THE ACTION IS WORKED, not at the shot.
//
// The old build's eject.cpp (2026-10-24, never proven by eye): the game throws the spent case through
// app.WeaponCore.ejectCartridge() at the shot. For a pump or bolt gun the player works by hand that is too early: the
// case should fly when the pump or the bolt reaches the back. So the game's own call is SKIPPED for the gun in hand
// while it is a pump / bolt gun, and the SAME call is made by rack.cpp when the part is at the back (the case, its
// flight and its sound all stay the game's). Nothing is made or drawn here.
// 2026-12-24 (RE8-254): the game asks for the case 0.4 to 0.9 s AFTER the shot, so a quick pump threw nothing. The case is
// now known from the SHOT itself (rack.cpp's round count: shot()), per gun, the last round and a gun put away in between
// included; the game's own late request for the gun in hand is only skipped, it says nothing any more.
// The hook hears only plain numbers (rule 8): the gun's address to compare, a counter.
// [hypothesis until a picture shows the case at the pump: the log counts the skipped and the thrown ones]
// Switch "eject" in off.txt.
#pragma once

namespace vr8::eject {

void frame();       // UpdateBehavior pre: the hook placed once; which gun's throw is held back now
void shot();        // the pump / bolt gun in hand has fired: its spent case is in it until the part is worked
bool case_in();     // a spent case is in the gun in hand
void by_hand();     // the part is at the back: the case flies now (none in it: nothing happens)

} // namespace vr8::eject
