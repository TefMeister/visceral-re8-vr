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
// names (poolshow.h). No guns on them yet. Numbers in tablets.txt (all optional):
//     size <x> <y> <z>        the tablet model's scale (its own box decides what that is in cm)
//     backsize <x> <y> <z>    the backdrop's
//     turn <x> <y> <z>        degrees, the model's own turn so its face looks at the player
//     centre <x> <y> <z> / backcentre ...   the point of the model (its own metres) that stands on the piece's place
//     backturn <x> <y> <z>    the backdrop model's own turn
//     gap <cm>                between the tablets' middles, across and up
//     show 1                  the tablets stand in front of the hand all the time (a test look, no B needed)
// STEP T4 (2026-12-25): THE PICK. The way the right hand moves from where the hold began lights one of the four (tabletmath.h): it
// comes LIT_M towards the player and grows, with a tick; B let go takes that quick slot's weapon by the holsters' own route
// (holsters::take: the weapon in hand is put away instead), nothing lit = nothing taken. An empty slot's tablet is smaller and
// cannot be lit. They do not open behind one of the game's screens nor while a hand is off the gun for its reload.
// STEP T3 (2026-12-25): each weapon's own card (poolshow.h, the lines "cardmesh" and "card<number>" of tablets.txt); a weapon without
// one shows the plain tablet, as before.
// THE EIGHT (2026-12-25, RE8-270, Tefa: "8 cards in total with long B press - 4 for guns and 4 for bomb, mine, knife and med drink"): the four
// quick slots as before and four things out of the case by their number (thingslist.h); taking one is the holsters' take_thing(): in the
// hand, away when it is what the hand holds, or drunk. A thing the case has none of keeps its card, small, with a 0, and cannot be lit. Where
// the eight stand: tabletmath.h, chosen in tablets.txt (all optional):
//     layout ring | rows | four     ring = the guns in the corners as before, the others between them (what counts without the line)
//     gap8 <across> <up>            cm between two cards' middles when there are eight
//     size8 <k>                     the cards' size against "size" when there are eight
//     backsize8 <x> <y> <z>         the backdrop's own scale then; without the line it is worked out for a flat square of 1 m
// Switch "cards8" in off.txt: the four alone, as they were. Switch "tablets" in off.txt. [T1, T2 verified-live 2026-12-25, simulator, robot; note 2026-12-24c. T3, T4 compile-verified 2026-12-25]
#pragma once
#include <string>

namespace vr8::tablets {

constexpr float PUSH_M = 0.10f;          // further from the head than the hand was
constexpr float BACK_M = 0.03f;          // the backdrop stands this far behind the tablets
constexpr float GAP_CM = 16.0f;          // between two tablets' middles (a 12 x 19 cm tablet: across 16, up 22)
constexpr float GAP_UP_K = 1.4f;
constexpr float LIT_M = 0.03f, LIT_GROW = 0.15f, LIFT_S = 0.10f;   // the lit one: this much nearer and bigger, over this long
constexpr float EMPTY_K = 0.7f;          // an empty slot's tablet
constexpr float GAP8_CM[2] = {13.0f, 17.0f};      // eight cards: across, up
constexpr float SIZE8_K = 0.875f;                 // ... and their size: 10.5 x 14 cm
constexpr float BACK8_EDGE_M = 0.04f;             // the backdrop past the outermost cards

void frame();     // UpdateBehavior pre, after bbutton::frame() and before poolshow::frame()
void pose();      // PrepareRendering post, before poolshow::pose()
bool open();
std::string state_json();   // ,"tablets":{...}

} // namespace vr8::tablets
