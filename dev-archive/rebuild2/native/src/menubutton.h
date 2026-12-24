// menubutton.h -- RE8-256 (2026-12-25): THE MENU BUTTON OPENS THE PAUSE MENU EVERY TIME, also with a gamepad connected.
//
// praydog's VR mode hands the left controller's menu button to the game as ONE input update of the pad's Start, on the merged
// pad device only. Two ways to lose it [measured 2026-12-25, simulator, frame by frame]:
//   1. The game takes its pause from the LAST-INPUT device. With an Xbox pad present (Virtual Desktop makes one while the
//      headset is connected) that is another device: 4 presses of 4 lost.
//   2. Now and then the game updates its input TWICE before its next UpdateBehavior: the second update wipes Start before
//      anybody read it. The first version of this file looked at UpdateBehavior and lost 5 presses of 12 that way.
// So: hid() looks right after every input update, frame() then holds Start on the last-input device for HOLD_FRAMES frames.
// Switch "menubutton" in off.txt.
#pragma once
#include "base.h"

namespace vr8::menubutton {
void hid();     // UpdateHID, post: is Start there
void frame();   // UpdateBehavior, pre: hold it where the game reads it
}
