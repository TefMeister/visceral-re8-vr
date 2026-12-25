// tabletmath.h -- rebuild 2 (2026-12-25, RE8-246 step T4): which weapon tablet the hand picks, with no game in it, so
// native/tests/tablettest.cpp runs the shipped rule. tablets.cpp feeds it the hand and draws what it says.
//
// Tefa, 2026-12-22: "choose by holding B and moving the motion controller to select, let go to pick". The rule (modding-notes
// 2026-12-22g, answer 5): the way the hand has moved since the hold began says which quarter; less than DEAD_CM = nothing lit, and
// letting go there takes nothing. A lit tablet stays lit until the hand is back inside KEEP_CM or CROSS_CM past the line to a
// neighbour, so a hand on a line does not flicker between two. A tablet with no weapon cannot be lit.
#pragma once
#include <cmath>

namespace vr8::tabletmath {

constexpr float DEAD_CM = 4.0f, KEEP_CM = 3.0f, CROSS_CM = 1.0f;
// each tablet's quarter, in holsters.h TABLE's order: right shoulder, right hip, left hip, left shoulder (across, up)
constexpr float QUARTER[4][2] = {{1, 1}, {1, -1}, {-1, -1}, {-1, 1}};

struct Pick {
    int lit = -1;                                   // 0..3 = that tablet, -1 = none
    // across: cm to the player's right since the hold began, up: cm up; can[s]: tablet s holds a weapon. true = lit changed
    bool step(float across, float up, const bool can[4]) {
        const int was = lit;
        if (!std::isfinite(across) || !std::isfinite(up)) { lit = -1; return lit != was; }
        const float gone = std::sqrt(across * across + up * up);
        if (lit >= 0 && gone >= KEEP_CM && can[lit] && across * QUARTER[lit][0] > -CROSS_CM && up * QUARTER[lit][1] > -CROSS_CM) return false;
        lit = -1;
        if (gone >= DEAD_CM) {
            const int s = across >= 0.0f ? (up >= 0.0f ? 0 : 1) : (up >= 0.0f ? 3 : 2);
            if (can[s]) lit = s;
        }
        return lit != was;
    }
};

} // namespace vr8::tabletmath
