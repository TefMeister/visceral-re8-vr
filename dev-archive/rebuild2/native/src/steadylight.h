// steadylight.h -- rebuild 2 (2026-12-29, RE8-236, b178's exposure.cpp + visceral_re8_whitepoint.lua as one native part):
// THE GAME'S AUTOMATIC BRIGHTNESS HELD, THE SAME IN BOTH EYES.
//
// What Tefa wore and kept in October: "hold" (AutoExposure Disable + one fixed EV, 6.4), the per-area colour grading off, contrast 1.2
// ("it works! whatever you did it works!", then "contrast needs to go up by 0.2") [verified-live 2026-10-29, headset, n=1].
// The game's app.ToneMapController writes its own values in its late update, every frame, so ours are written every frame AFTER it:
// PrepareRendering post, before the frame is drawn. Nothing is hooked.
//   steadylight.txt (read again every 2 s, so it can be tuned with the game running): hold 0|1 / ev / contrast / grading 0|1 (1 = the game's)
//   switch "steadylight" in off.txt. Either way off: what we wrote is put back once, then nothing is written.
#pragma once
#include <cmath>
#include <string>

namespace vr8::steadylight {
struct Settings {
    bool hold = true;
    float ev = 6.4f;          // the adapted value read outdoors on 2026-10-29
    float contrast = 1.2f;    // the game has 1.0; 0 = not written
    bool grading = false;     // false = the per-area colour grading off
    bool operator==(const Settings&) const = default;
};
// one line of the file into the settings; false = not a line of ours (or a number that cannot be meant)
bool read_line(const char* line, Settings& s);
void pose();                  // PrepareRendering post
std::string state_json();     // ,"light":{...} for evp_state.json
} // namespace vr8::steadylight
