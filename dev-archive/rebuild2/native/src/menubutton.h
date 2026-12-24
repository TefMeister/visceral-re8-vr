// menubutton.h -- RE8-256 (2026-12-25): THE MENU BUTTON OPENS THE PAUSE MENU ALSO WITH A GAMEPAD CONNECTED.
//
// praydog's VR mode hands the left controller's menu button to the game as ONE frame of the pad's Start, and only on the
// pad device it reaches first: the merged one. The game takes its pause from the last-input device. With an Xbox pad present
// (Virtual Desktop makes one while the headset is connected) those are two devices and the press is lost [measured
// 2026-12-25, simulator: merged 32768 for 1 frame in 4 presses of 4, no pause menu; with the bit copied across, 2 of 2].
// So: Start seen on the merged device is held on the last-input device for HOLD_FRAMES frames.
// Switch "menubutton" in off.txt.
#pragma once
#include "base.h"

namespace vr8::menubutton {
void frame();   // UpdateBehavior, pre
}
