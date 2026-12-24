// tablets.h -- rebuild 2 (2026-12-22, RE8-246): THE WEAPON TABLETS. B held 0.25 s (bbutton.h) opens them.
//
// Tefa, 2026-12-22: "weapon 3d object floating in front of a emporium rectangle tablet, vertical sides longer, choose by
// holding B and moving the motion controller to select, let go to pick"; the layout: "2 by 2 please ... and then the
// background has to be just a square i think, with ornaments". The design: modding-notes 2026-12-22g (16 answers).
//
// Where they stand: in the ROOM (a "room screen": they stay put while B is held, they do not follow the head), around
// the place the right hand had when the hold began, PUSH_M further from the head, turned to face the head.
// Layout A: two by two, each tablet in its holster's quarter (holsters.h TABLE: right shoulder up right, right hip down
// right, left hip down left, left shoulder up left), on ONE square backdrop behind the four.
//
// STEP T2 (b308): the pieces exist and are seen: the backdrop and the four bare tablets, from the model tablets.txt
// names (poolshow.h). No guns on them, no pick yet. Numbers in tablets.txt (all optional):
//     size <x> <y> <z>        the tablet model's scale (its own box decides what that is in cm)
//     backsize <x> <y> <z>    the backdrop's
//     turn <x> <y> <z>        degrees, the model's own turn so its face looks at the player
//     centre <x> <y> <z> / backcentre ...   the point of the model (its own metres) that stands on the piece's place
//     backturn <x> <y> <z>    the backdrop model's own turn
//     gap <cm>                between the tablets' middles, across and up
//     show 1                  the tablets stand in front of the hand all the time (a test look, no B needed)
// Switch "tablets" in off.txt. [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include <string>

namespace vr8::tablets {

constexpr float PUSH_M = 0.10f;          // further from the head than the hand was
constexpr float BACK_M = 0.03f;          // the backdrop stands this far behind the tablets
constexpr float GAP_CM = 16.0f;          // between two tablets' middles (a 12 x 19 cm tablet: across 16, up 22)
constexpr float GAP_UP_K = 1.4f;

void frame();     // UpdateBehavior pre, after bbutton::frame() and before poolshow::frame()
void pose();      // PrepareRendering post, before poolshow::pose()
bool open();
std::string state_json();   // ,"tablets":{...}

} // namespace vr8::tablets
