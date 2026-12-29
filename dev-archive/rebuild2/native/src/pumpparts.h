// pumpparts.h -- rebuild 2 (2026-12-29, F-725 / RE8-348): THE M1897'S HAMMER AND SHELL CARRIER GO WITH THE HAND'S PUMP.
//
// Tefa, wearing b323: "the hammer mechanism of the shotgun doesn't move with the manual racking, it still moves after a shot and follows the
// game's pump action timing". Measured the same way the game does it (tools/sim/q_shotrec.lua, 2026-12-29, one shot, 166 frames): at the shot
// the hammer falls (its joint's own turn: cocked -86 degrees about x, fallen 0); in the first sixth of the pump's way back it is cocked
// again; the carrier tips up to 20 degrees with the pump and down with it. Both by TURN only, their places never move. During a hand pump
// neither moved: only the slide and the bolt were ours. Here both are read off how far the pump is pulled. Plain sums, no game.
#pragma once
#include <algorithm>
#include <cmath>

namespace vr8::pumpparts {

constexpr float HAMMER_COCKED_DEG = -86.0f;
constexpr float HAMMER_COCKED_AT = 0.17f;    // of the pump's way back
constexpr float CARRIER_UP_DEG = 20.0f;
constexpr float CARRIER_UP_AT = 0.90f;

struct Hammer {
    float fallen = 0.0f;                     // 1 = down on the pin, 0 = cocked
    bool case_was = false;
    // case_in: fired and not pumped since (eject.h). A shot drops it; the pump cocks it; half cocked it stays half cocked
    void step(bool case_in, bool new_gun, float pulled) {
        if (new_gun) { fallen = 0.0f; case_was = false; }
        if (case_in && !case_was) fallen = 1.0f;
        case_was = case_in;
        fallen = std::min(fallen, std::clamp(1.0f - pulled / HAMMER_COCKED_AT, 0.0f, 1.0f));
    }
    float deg() const { return HAMMER_COCKED_DEG * (1.0f - fallen); }
};

inline float carrier_deg(float pulled) {
    return CARRIER_UP_DEG * std::sin(std::clamp(pulled / CARRIER_UP_AT, 0.0f, 1.0f) * 1.5707963f);
}

} // namespace vr8::pumpparts
