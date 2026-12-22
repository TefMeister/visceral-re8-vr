// eject.h -- rebuild 2 (2026-12-22, RE8-223): THE SPENT CASE LEAVES WHEN THE ACTION IS WORKED, not at the shot.
//
// The old build's eject.cpp (2026-10-24, never proven by eye): the game throws the spent case through
// app.WeaponCore.ejectCartridge() at the shot. For a pump or bolt gun the player works by hand that is too early: the
// case should fly when the pump or the bolt reaches the back. So the game's own call is SKIPPED for the gun in hand
// while it is a pump / bolt gun, and the SAME call is made by rack.cpp when the part is at the back (the case, its
// flight and its sound all stay the game's). Nothing is made or drawn here.
// The hook hears only plain numbers (rule 8): the gun's address to compare, a counter.
// [hypothesis until a picture shows the case at the pump: the log counts the skipped and the thrown ones]
// Switch "eject" in off.txt.
#pragma once

namespace vr8::eject {

void frame();       // UpdateBehavior pre: the hook placed once; which gun's throw is held back now
bool waiting();     // a case of the gun in hand was held back at a shot and has not been thrown yet
void by_hand();     // the part is at the back: the held-back case flies now (nothing waiting: nothing happens)

} // namespace vr8::eject
