// quickcross.h -- rebuild 2 (2026-12-22, RE8-220, the port of b178's lua/visceral_re8_hud.lua; Tefa's idea 15 of
// 2026-10-24: "change the actual game hud to show 4 diagonal points - LEFT SHOULDER, RIGHT SHOULDER, LEFT HIP, RIGHT HIP"):
// THE QUICK-SLOT CROSS DRAWN AS THE FOUR HOLSTER POINTS.
//
// The game's cross (app.GUIQuickEquip, panel c_layout) holds four slot panels c_top / c_right / c_bottom / c_left and four
// key texts m_key_T / R / B / L [measured 2026-10-24, b178's HUD probe]. While the cross is up, its slots are moved onto
// the diagonals as the holster spots lie (up = right shoulder, right = right hip, down = left hip, left = left shoulder)
// and each key text becomes its spot's name beside its slot; the cross sits in the middle of the view.
// What b178 learned and this keeps: nothing is called or refused on the cross itself (its open / close state stays the
// game's); the slot panels keep the game's own scale; set_FontSize is NEVER called (it threw 4 times a frame and the
// game crashed a second later at re8.exe+0x415879c, 2026-10-31).
// RULE 8: the hook on app.GUIQuickEquip.onLateUpdate only remembers the cross and the time. The moving is done on the
// main thread in PrepareRendering (after the game's own late update laid the cross out). A call that fails three times
// switches the part off for the run, one log line. Switch "quickcross" in off.txt.
#pragma once
#include "base.h"

namespace vr8::quickcross {

constexpr float CENTER_X = 960.0f, CENTER_Y = 540.0f;   // the middle of the game's 1920 x 1080 GUI
constexpr float RX = 300.0f, RY = 170.0f;               // the slots' distance from it (Tefa 2026-10-25: closer together)
constexpr float LABEL_DY = 90.0f;                       // a label this far above an upper slot, below a lower one
constexpr float SEEN_S = 0.25f;                         // the cross counts as up this long after its last late update
constexpr int MAX_FAILS = 3;

void install();   // first game frame, main thread
void pose();      // PrepareRendering post, main thread

} // namespace vr8::quickcross
