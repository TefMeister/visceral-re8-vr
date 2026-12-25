// tabletmath.h -- rebuild 2 (2026-12-25, RE8-246 step T4; the eight cards RE8-270): where the weapon cards stand and which one the hand picks,
// with no game in it, so native/tests/tablettest.cpp runs the shipped rule. tablets.cpp feeds it the hand and draws what it says.
//
// Tefa, 2026-12-22: "choose by holding B and moving the motion controller to select, let go to pick"; 2026-12-25: "8 cards in total with
// long B press - 4 for guns and 4 for bomb, mine, knife and med drink". The rule (modding-notes 2026-12-22g, answer 5): the way the
// hand has moved since the hold began says which card: the one whose place lies nearest to that direction, seen from the middle; less than
// DEAD_CM = nothing lit, and letting go there takes nothing. A lit card stays lit until the hand is back inside KEEP_CM or CROSS_CM past the
// line halfway to a neighbour, so a hand on a line does not flicker between two. A card with nothing behind it cannot be lit.
#pragma once
#include <cmath>

namespace vr8::tabletmath {

constexpr float DEAD_CM = 4.0f, KEEP_CM = 3.0f, CROSS_CM = 1.0f;
constexpr int GUNS = 4, MOST = 8;          // cards 0..3 = the quick slots in holsters.h TABLE's order: right shoulder, right hip, left hip,
                                           // left shoulder; 4..7 = the pipe bomb, the mine, the knife, the med drink
struct Place { float across, up; };        // from the middle, in gaps between two cards
enum class Layout : int { FOUR = 0, RING, ROWS };

constexpr Place FOUR[GUNS] = {{0.5f, 0.5f}, {0.5f, -0.5f}, {-0.5f, -0.5f}, {-0.5f, 0.5f}};
// THE RING: the guns stay in the corners, the way the hand knows them; the other four fill the sides of the square between them, the middle
// is empty: the pipe bomb right, the mine left, the knife up, the med drink down. Eight ways, all far apart
constexpr Place RING[MOST] = {{1, 1}, {1, -1}, {-1, -1}, {-1, 1}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
// THE ROWS: two rows of four, the guns inside, the others at the ends: right the bomb over the drink, left the knife over the mine
constexpr Place ROWS[MOST] = {{0.5f, 0.5f}, {0.5f, -0.5f}, {-0.5f, -0.5f}, {-0.5f, 0.5f}, {1.5f, 0.5f}, {-1.5f, -0.5f}, {-1.5f, 0.5f}, {1.5f, -0.5f}};

constexpr int cards(Layout l) { return l == Layout::FOUR ? GUNS : MOST; }
constexpr const Place* places(Layout l) { return l == Layout::RING ? RING : l == Layout::ROWS ? ROWS : FOUR; }

// the angle between the hand's way and a card's place as they are seen (0..pi)
inline float angle_to(float across, float up, const Place& at) {
    return std::fabs(std::atan2(across * at.up - up * at.across, across * at.across + up * at.up));
}

struct Pick {
    int lit = -1;                                   // the card, -1 = none
    // across: cm to the player's right since the hold began, up: cm up; at[i]: card i's place from the middle, in cm (what the
    // player sees is what counts); can[i]: there is something behind card i. true = lit changed
    bool step(float across, float up, const Place* at, int n, const bool* can) {
        const int was = lit;
        if (!std::isfinite(across) || !std::isfinite(up) || lit >= n) { lit = -1; return lit != was; }
        const float gone = std::sqrt(across * across + up * up);
        int near = -1;
        float a = 9.0f;
        for (int i = 0; i < n; ++i) if (const float b = angle_to(across, up, at[i]); b < a) { a = b; near = i; }
        // how far past the line halfway between the lit card and the nearest one the hand is, cm
        if (lit >= 0 && gone >= KEEP_CM && can[lit] && gone * std::sin((angle_to(across, up, at[lit]) - a) * 0.5f) < CROSS_CM) return false;
        lit = gone >= DEAD_CM && near >= 0 && can[near] ? near : -1;
        return lit != was;
    }
};

} // namespace vr8::tabletmath
