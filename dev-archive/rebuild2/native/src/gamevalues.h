// gamevalues.h -- rebuild 2 (2026-12-11, DRK-039 "Next steps" 1, enhanced-vr-presence docs/PORTING.md step 5):
// THE MCP GAME BRIDGE in Village's mod, so its tunable numbers answer by name like The Darkness's do.
//
// What it is: mcp-game-bridge-cubed's in-game half (src/gamebridge/bridge.c, an unchanged copy of core/ at d2bc988)
// opens the named pipe \\.\pipe\mcp-game-bridge-<process id> on a thread of its own and answers "list", "get", "set".
// Enhanced VR Presence's Game tab (and its Holsters rows) and a Claude session's bridge tools read it.
//
// NOT the same thing as bridge.h beside this file: that one is the Lua float array (praydog's flags in). This part is
// named gamevalues so the two are never mixed up.
//
// WHAT IS REGISTERED, and the one rule: THE TUNING FILE STAYS THE TRUTH. Every value here is a number in one of the
// mod's own small text files (reload.txt, wall.txt). "get" reads the file; "set" rewrites the file (whole, through a
// temporary file) and the part that owns it takes the change at its next re-read (half a second), exactly as when
// the app or a person edits the file. So nothing in reload.cpp or wall.cpp changes, no value is written from the
// pipe's thread into game state, and a value set here survives the game closing (the sentence of each says "[kept]",
// which tells the app not to keep it a second time).
//   holster.pouch_right / _up / _fwd / _size   the ammo pouch, METRES from the head (the bridge's unit for places)
//   reload.well / reload.pull                  metres
//   collide.on / .show / .hand / .arm / .palm   the hand wall (b226: named and tagged for the app's Collision tab)
//
// Nothing here runs on the game's frame: start() is called once at load. Switch "gamevalues" in off.txt.
// [compile-verified 2026-12-11]
#pragma once

namespace vr8::gamevalues {

void start(const char* series);   // once, at plugin load: registers the values, opens the pipe

} // namespace vr8::gamevalues
