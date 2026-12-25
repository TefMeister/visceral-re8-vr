// padpress.h -- rebuild 2 (2026-12-25, RE8-270): ONE OF THE GAME'S OWN BUTTONS, pressed for the player as long as a thumb's tap.
//
// For what the game does best itself: drinking the med drink (its quick-heal button) and opening its map / journal screen. The plugin only
// says which button in the bridge's slot S_PRESS; re8_vr.lua, which hands every button of the controllers to the game, adds it to
// what it hands over (as it does with B, bbutton.h). So the pad keeps its one writer, and the game runs all its own checks.
//     HEAL  the right shoulder button (RTrigTop), praydog's own healing press (re8vr.wants_heal)
//     MAP   the pad's View button (CLeft), what praydog's "minimap" sends [verified-live 2026-11-15, simulator, n=1: it opens the map]
#pragma once
#include <string>

namespace vr8::padpress {

enum class Button : int { NONE = 0, HEAL = 1, MAP = 2 };   // the numbers re8_vr.lua knows
constexpr float PRESS_S = 0.10f;           // as bbutton.h's GAME_PULSE_S: a tap of B reaches the game with that
constexpr int PRESS_FRAMES = 3;            // ... and never fewer frames than this (a hitch)

void press(Button b);                      // from a request the gate makes
void frame();                              // UpdateBehavior pre, after gate::run()
void let_go();                             // "frame" in off.txt: nothing pressed

} // namespace vr8::padpress
