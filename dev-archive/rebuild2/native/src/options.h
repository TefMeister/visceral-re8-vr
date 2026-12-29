// options.h -- rebuild 2 (2026-12-29, RE8-234): THE VR OPTIONS SCREEN. Our own room screen in the weapon cards' style, a list on the left, its settings on
// the right (Tefa 2026-12-29, his words in optionslist.h). Design and plan: modding-notes 2026-12-29c.
//
// OPENED with Y in the game's pause menu (Tefa: "yes Y please"), shut with B (or X, the game's own "back"), or by the pause menu going away. The pause
// menu is known by its name: lua/re8_vr.lua sees every one of the game's screens as it is drawn and says when "GUIPause" was (bridge::S_PAUSE_UP).
// While it is up, and until its closing button is let go, the game is handed no stick, no button and no trigger (bridge::S_OPTIONS, re8_vr.lua).
//
// WHERE: AWAY_M in front of the head and DOWN_M under the eyes, facing them, and there it stays. Sheet 69 x 43 cm. While it is up none of the game's own flat
// pages is drawn (re8_vr.lua, on_pre_gui_draw_element): the pause menu's dark page lay over ours [seen 2026-12-29].
// KNOWN LIMIT: a wall nearer than AWAY_M hides it, as it does the weapon cards.
// THE PIECES: poolshow's: the sheet on the game's flat square with our picture, and one model (visceral/options.mesh) of which each piece shows one part
// (optionslist.h, part_entry() ...): so the page changes and the lit look comes with no picture ever being swapped. Knob, bar and mark are pieces
// moved and stretched on their strip. Made ahead in play, as the cards.
// THE VALUES: read from the parts' own files as it opens; a change is written WRITE_AFTER_S after the last step (optionsfile.h) and the part takes it by
// itself. It proves its effect in the log: this file's line with the old and the new number, then the part's own line.
//
// tablets.txt, all optional:   options 1                     opens it with no pause menu (a test: B shuts it until the line goes 0 and 1 again)
//                              optionsat <m> <cm> <size k>   how far away, how far under the eyes, the size against 69 cm
// Switch "options" in off.txt. [compile-verified 2026-12-29; never run in the game]
#pragma once
#include <string>

namespace vr8::options {

constexpr float AWAY_M = 0.75f, DOWN_M = 0.15f;
constexpr float POINT_M = 0.000345f;                    // one picture point of the sheet: 2000 of them = 69 cm
constexpr float PLATE_M = 0.010f, LIT_M = 0.015f;       // the plates stand this far in front of the sheet, the lit ones this much more
constexpr float LIT_GROW = 0.02f, LIFT_S = 0.10f;
constexpr float BAR_M = 0.0015f, KNOB_M = 0.0030f;      // in front of their strip, or the two flicker through each other (cardnums.h's 1.5 mm)
constexpr float WRITE_AFTER_S = 0.5f;

void frame();                // UpdateBehavior pre, after the parts that read buttons and before poolshow::frame()
void pose();                 // PrepareRendering post, before poolshow::pose()
bool has_buttons();          // it is up, or its closing button is still down: nobody else reads A, B, X, Y
std::string state_json();    // ,"options":{...}

} // namespace vr8::options
