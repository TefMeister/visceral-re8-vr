// smoothgate.h -- rebuild 2 (2026-12-26, RE8-227): HAND SMOOTHING, GUNS ONLY: the plugin's half, the decision.
//
// Each frame it works out how much the gun hand is smoothed (smoothmath.h: 0 with no real gun in hand, never melee) and
// hands that one number to lua/visceral_re8_smooth.lua through the bridge (slot S_SMOOTH_R). The script filters the
// controller and lays the result on praydog's hand solve; why that half is a script: the two offsets it swaps live in
// re8_vr.lua's own table (the reader's note of 2026-12-22, RE8-227).
//
// smooth.txt in the data folder (read again every 2 s; no file = right 4, left 4, single 1). Tefa 2026-12-27: "left hand
// smoothing and right hand smoothing for two handed guns, on/off single hand weapon smoothing - if on right hand smoothing will
// apply to pistols as well ... no crazy individual tuning per weapon options like b178 had":
//     right <0..10>       the gun hand's strength, every gun; 0 = raw
//     left <0..10>        the left hand's on a two-handed gun: the left controller's filter while it steers a long gun (RE8-344, steer.h)
//     single <0|1>        1 = the single-hand guns (pistols, revolvers) are smoothed too; 0 = they are raw
//     melee <0|1>         1 = the knife and every melee weapon too   | 2026-12-29 (RE8-359), Tefa: "melee, throwables and also bare
//     throw <0|1>         1 = a bomb, a mine, a grenade in the hand  | hands, all with a saparate on/off". Not named in the file = 0 =
//     bare <0|1>          1 = both hands with nothing in them        | raw, as it always was
// The strength is the hand's own number above. A thing no switch is about (the med bottle) stays raw. The lines of 2026-12-26 ("<on> <strength>"
// first, then a number per gun) are not the form any more: the first is read as "right", a gun's own number is not read.
// Switch "handsmooth" in off.txt. [compile-verified 2026-12-26; the decision self-tested with no game; never run]
#pragma once

namespace vr8::smoothgate {

void frame();   // UpdateBehavior pre, after gun::refresh() and the left grip's frame

} // namespace vr8::smoothgate
