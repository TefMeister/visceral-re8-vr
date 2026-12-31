// backspots.h -- rebuild 2 (2026-12-25, RE8-270): THE TWO SPOTS ON THE BACK: the med drink at the right, the spare handgun at the left.
//
// Tefa, 2026-12-25: "health drink has to stay in it's own holster at the right back holster, left back holster for the journal".
//     right_back   the RIGHT hand, RG pressed there: the med drink is drunk (heal.h)
//     left_back    the LEFT hand, LG pressed there: the spare handgun comes out, or goes back (spare.h, RE8-273).
// 2026-12-30, Tefa on the journal that was at the left: "no key for it, lives in the map menu". The left back is the spare's alone; journal.cpp
// stays (its frame step, the page turning) and nothing asks it any more.
// Places from the head by the rule of every body spot (holsters::body_spot), numbers in backspots.txt: right / up / forward / size in cm, the
// right back first, in holsters.txt's style but a file of its own. The first numbers: the height and depth of the old build's drink spot
// (b013, Tefa 2026-10-31: worn, works: 12 right, 62 down, 30 behind) and the 22 cm to the side Silent Hill 2 came to once there were TWO spots
// back there (b028: at 12 cm "the map comes out of the medicine one").
//
// The right hand's spot is chosen in holsters.cpp together with the four holsters (one hand, one spot, the nearer middle), so with
// "holsters" in off.txt the right hand has none here either; the left hand's is found here, and stands down in the ammo pouch and while
// the app holds that hand. A press counts by its edge, not in a film and not behind one of the game's screens. RG here is not the game's aim
// (holsters::aim_back). Told to the MCP Game Bridge as holster.right_back_* / holster.left_back_*, so the app's Holsters tab has a row for
// each, and the open row's sphere is drawn. Switch "backspots" in off.txt. [compile-verified 2026-12-25; not run]
#pragma once
#include "base.h"
#include "holsters.h"

#include <string>

namespace vr8::backspots {

enum : int { RIGHT_BACK = 0, LEFT_BACK, SPOTS };
constexpr const wchar_t* FILE_NAME = L"backspots.txt";
constexpr holsters::Spot TABLE[SPOTS] = {     // (no quick slot belongs to these)
    {"right_back", "",  22.0f, -62.0f, -30.0f, 15.0f},
    {"left_back",  "", -22.0f, -62.0f, -30.0f, 15.0f},
};

bool place(int i, Vec3& room, float& radius_m);   // false = not there now (switched off, no head)
void right_hand_alone(bool closed);   // 2026-12-31 (RE8-274): the left hand draws: is the right one in the right back spot
void right_hand(int i);                           // holsters::frame() says so every frame: the right hand's spot of these, -1 = none
void frame();                                     // UpdateBehavior pre, right after holsters::frame() and before gate::run()
void pose();                                      // PrepareRendering post, beside holsters::pose(): the open row's sphere
std::string state_json();                         // ,"backspots":{...}

} // namespace vr8::backspots
