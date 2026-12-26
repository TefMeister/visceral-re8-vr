// crosshide.h -- rebuild 2 (2026-12-26, RE8-220): THE GAME'S OWN QUICK-SLOT CROSS STAYS HIDDEN.
//
// Tefa, 2026-12-25, asked whether the old four-name weapon cross (quickcross.cpp, the port of b178's HUD script) comes out
// now that the weapon cards exist (tablets.h): "yes". quickcross.cpp is out of the build (kept in archive/). With it gone
// the game would draw its cross in its own old look again, so this part keeps it out of sight: while the game updates its
// cross (app.GUIQuickEquip, the same hook quickcross.cpp had), the cross's layout panel is set not visible.
// Nothing is called or refused on the cross itself: its open / close state stays the game's, as b178 learned.
// RULE 8: the hook only remembers the cross and the time; the hiding is done on the main thread in PrepareRendering (after
// the game's own late update). A call that fails three times switches the part off for the run, one log line.
// Switch "crosshide" in off.txt (then the game's cross shows as the game draws it). [compile-verified 2026-12-26; never run]
#pragma once
#include "base.h"

namespace vr8::crosshide {

constexpr float SEEN_S = 0.25f;   // the cross counts as up this long after its last late update
constexpr int MAX_FAILS = 3;

void install();   // first game frame, main thread
void pose();      // PrepareRendering post, main thread

} // namespace vr8::crosshide
