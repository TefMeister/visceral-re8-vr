// dryclick.h -- rebuild 2 (2026-12-25, RE8-226): THE EMPTY CLICK: a press of the right trigger that will not fire clicks.
//
// Tefa, 2026-10-30: "add an empty click sound to every RT press if gun is empty or needs racking before the shot"; 2026-11-01: the
// hammer being cocked, and only "once the gun is quiet", since the game sometimes plays an empty sound of its own.
//
// WHEN: the gun counts 0 rounds (dry, or a rack is due: rack.cpp keeps it at 0 then), or the trigger is kept from the game
// (S_BLOCK_FIRE: a pump or bolt due, the gun open). A round in the chamber with the magazine out FIRES: no click. Not while the
// trigger has another job (the Wolfsbane open: RT puts a round in; the right hand on the bolt), nor in one of the game's screens.
// With the trigger kept from the game there is nothing to wait for: it clicks at once. Else the game gets 0.12 s to answer first.
//
// WHAT: the gun's own "dry" sound if the table has one (gunsounds.h: the Wolfsbane's hammer), else sfx/dry_click.wav through
// Windows: not placed in the world and not under the game's volume, as in the old build. 135 ms, -13 dB. Our own sound, made from
// nothing (tools/art/dry_click.py): the old build's was a recording of the game's own hammer.
// Switch "dryclick" in off.txt. [compile-verified 2026-12-25, never run]
#pragma once

namespace vr8::dryclick {

void frame();   // UpdateBehavior pre, after gunfoley::frame() and everything that writes S_BLOCK_FIRE

void click_for_spare();     // 2026-12-30 (RE8-273): the same click for the empty spare in the left hand beside another gun (sparefire.cpp)

} // namespace vr8::dryclick
