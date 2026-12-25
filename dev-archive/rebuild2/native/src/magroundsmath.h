// magroundsmath.h -- RE8-225: when the magazine's rounds are OURS to show and when the game's. Plain rules, no game
// (native/tests/magroundstest.cpp plays them against the game's own rule as read off the exe).
#pragma once

namespace vr8::magroundsmath {

// GAME: the game's own look, from the gun's count. FULL / EMPTY: ours.
enum class Look { GAME = -1, EMPTY = 0, FULL = 1 };

// the look wanted now. `out` = the rounds in the magazine that is out of the gun (-1 = it is in, or there is none);
// `rack_due` = a magazine sits in the gun and its rounds wait for the rack: the game counts none and would show it empty
inline Look wanted(int out, bool rack_due) {
    if (out >= 0) return out > 0 ? Look::FULL : Look::EMPTY;
    return rack_due ? Look::FULL : Look::GAME;
}

// A magazine is home a frame BEFORE its rounds are in the gun's count (the request gate makes the change one frame after it is
// asked), and the game shows its look from that count: handed back at once, a full magazine would blink empty.
constexpr int HAND_BACK_FRAMES = 3;

struct Rule {
    Look look = Look::GAME;      // what stands now
    int left = 0;                // frames our look is still kept after the last one that wanted it
    // one frame: returns true when `look` changed
    bool step(Look want) {
        const Look was = look;
        if (want != Look::GAME) { look = want; left = HAND_BACK_FRAMES; }
        else if (look != Look::GAME && --left <= 0) look = Look::GAME;
        return look != was;
    }
};

} // namespace vr8::magroundsmath
