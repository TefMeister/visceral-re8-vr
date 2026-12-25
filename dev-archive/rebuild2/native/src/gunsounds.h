// gunsounds.h -- rebuild 2 (2026-12-25, RE8-226): THE HANDLING SOUNDS: slide, pump, bolt, magazine, rounds, each gun's own.
//
// Tefa, 2026-10-24: "can you just use the normal game sounds for racking, pumping and racking the bolt, i mean all weapons".
//
// HOW IT PLAYS ONE: the gun in hand carries the game's own sound box (app.WwiseContainerApp). It is asked exists(number) and, if
// it knows the sound, trigger(number), through the request gate (rule 5). A sound it does not know stays silent, with a line.
// [measured, the old build's kept logs: of the table's 108 lines (gun, moment, sound) 44 were ever asked: each time that gun's own
// box knew the sound] so the old search through the player and all its children is not needed. Nothing is kept between two
// sounds (rule 7).
//
// WHO SAYS WHEN: the slide, the pump, the bolt and the magazine are WATCHED here from what partmove.h and reload.h tell anyway;
// a moment only its own file knows is said there with one line: gunsounds::say(gunsounds::Moment::ROUND_IN).
//
// WHICH SOUND: the table in gunsoundsmath.h, by the sounds' names; lines in reframework/data/visceral_re8/gunsounds.txt win over
// it and are read again every 2 s in play, so a wrong sound is swapped by ear with no rebuild.
//
// NOT HERE: the pump's push 10 % louder than its pull (Tefa 2026-10-24): it needs an object made for every sound (rule 4), and
// 10 % is 0.8 dB. Sounds not known for the Wolfsbane's cover, the Handcannon's drum, the GM 79's latch: those are silent.
// Switch "gunsounds" in off.txt. [compile-verified 2026-12-25, never run]
#pragma once
#include "gunsoundsmath.h"

namespace vr8::gunsounds {

using gunsoundsmath::Moment;

void frame();             // UpdateBehavior pre, after rack, shells, breech and gateload
void say(Moment m);       // the gun in hand has reached this moment: its sound plays next frame. Main thread, also inside a gate request
bool has(Moment m);       // there is a game sound for it on the gun in hand

} // namespace vr8::gunsounds
