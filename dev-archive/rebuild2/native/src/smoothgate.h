// smoothgate.h -- rebuild 2 (2026-12-26, RE8-227): HAND SMOOTHING, GUNS ONLY: the plugin's half, the decision.
//
// Each frame it works out how much the gun hand is smoothed (smoothmath.h: 0 with no real gun in hand, never melee) and
// hands that one number to lua/visceral_re8_smooth.lua through the bridge (slot S_SMOOTH_R). The script filters the
// controller and lays the result on praydog's hand solve; why that half is a script: the two offsets it swaps live in
// re8_vr.lua's own table (the reader's note of 2026-12-22, RE8-227).
//
// smooth.txt in the data folder (read again every 2 s; no file = on, strength 4 for every gun):
//     <on 0|1> <strength 0..10>          the first line: every gun
//     <gun id> <strength>                a line per gun that wants its own, e.g. "ri3046 2" (Tefa 2026-11-09: "hand smoothing
//                                        has to be individual on each gun"); 0 = that gun raw
// Switch "handsmooth" in off.txt. [compile-verified 2026-12-26; the decision self-tested with no game; never run]
#pragma once

namespace vr8::smoothgate {

void frame();   // UpdateBehavior pre, after gun::refresh() and the left grip's frame

} // namespace vr8::smoothgate
