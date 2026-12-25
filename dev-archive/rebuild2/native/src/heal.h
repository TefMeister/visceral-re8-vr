// heal.h -- rebuild 2 (2026-12-25, RE8-270): THE MED DRINK, drunk from the right back spot or its card.
//
// Asked first, so the hand learns why nothing happens (one log line, a faint tick): is there one in the case, is the health full
// (app.IPlayerStatus get_isMaxHealth), would the game take it now (get_isQuickUseItemCommandAcceptable, what its own button asks). Then the
// game's OWN heal button is pressed (padpress.h), not its use call. Why the button:
//   - PlayerWeaponChange.requestUseItem, when it refuses, wipes a weapon change that waits [inferred-static 2026-12-25], and the old
//     build's author had to put the gun away and equip the bottle by hand before the game listened to it (re8_vr_holster.lua, "or the heal
//     request is ignored") [reported];
//   - the button is praydog's own way of healing, runs every check of the game and lets it choose the bottle and the motion.
// DONE_S later the count is looked at again and the log says whether one was drunk. Switch "heal" in off.txt. [compile-verified; not run]
#pragma once
#include <string>

namespace vr8::heal {

constexpr float DONE_S = 5.0f;             // the drink's motion is over by then

void ask(const char* who);                 // from a part's frame step; made by the request gate
void frame();                              // UpdateBehavior pre: the look afterwards
std::string state_json();                  // ,"heal":{...}

} // namespace vr8::heal
