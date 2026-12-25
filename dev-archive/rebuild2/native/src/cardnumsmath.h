// cardnumsmath.h -- rebuild 2 (2026-12-25, RE8-246): the ammo line on a weapon card, "10 + 30", with no game in it, so
// native/tests/cardnumstest.cpp runs the shipped rule. cardnums.cpp reads the numbers and shows what this says.
//
// Tefa, 2026-12-25: "add the ammo please that's a nice touch"; the approved picture has it under the weapon's name: rounds in the
// gun + rounds carried. ONE model per card (visceral/cardnums.mesh, tools/art/number_model.py) holds every digit in every place, each
// as a mesh part of its own; a number is which parts are drawn. number_model.py reads the numbers below out of this file, so
// the model and the code cannot disagree.
//
// The places stand still, the "+" in the middle of the card: the rounds in the gun end at it (right-aligned), the carried
// ones begin after it (left-aligned). A number above 999 shows 999. NOT KNOWN (-1): a dash in that number's place; both
// not known: no line at all. A bomb, a mine, a med drink (COUNT) has no "+": how many are in the case, alone in the middle,
// 0 too. The knife (NONE) has no line.
#pragma once
#include <algorithm>
#include <bitset>

namespace vr8::cardnumsmath {

constexpr int PLACES = 3;
constexpr int LOADED_FIRST = 0;      // + place * 10 + digit; place 0 stands next to the "+", 1 and 2 further left
constexpr int CARRIED_FIRST = 30;    // + place * 10 + digit; place 0 stands next to the "+", 1 and 2 further right
constexpr int PLUS = 60;
constexpr int LOADED_DASH = 61;      // stands in the gun's place 0
constexpr int CARRIED_DASH = 62;     // stands in the carried place 0
constexpr int ONE_FIRST = 63;        // + digit: a count alone, one digit, in the middle
constexpr int TENS_FIRST = 73;       // + digit: ... two digits, the left one
constexpr int UNITS_FIRST = 83;      // + digit: ... two digits, the right one
constexpr int PARTS = 93;
using Parts = std::bitset<96>;       // poolshow.h's PartSet
static_assert(PARTS <= 96);

enum class Kind { NONE, GUN, COUNT, BY_ITEM };   // BY_ITEM: cardnums.cpp asks the item what it is, before it comes here

// the digits of n, the first one first; how many there are
inline int digits(int n, int out[PLACES]) {
    n = std::clamp(n, 0, 999);
    const int count = n >= 100 ? 3 : n >= 10 ? 2 : 1;
    for (int i = count - 1; i >= 0; --i) { out[i] = n % 10; n /= 10; }
    return count;
}

// which parts draw this line; none = no line
inline Parts line(Kind kind, int loaded, int carried) {
    Parts on;
    int d[PLACES];
    if (kind == Kind::GUN && (loaded >= 0 || carried >= 0)) {
        on.set(PLUS);
        if (loaded < 0) on.set(LOADED_DASH);
        else for (int n = digits(loaded, d), i = 0; i < n; ++i) on.set(LOADED_FIRST + (n - 1 - i) * 10 + d[i]);
        if (carried < 0) on.set(CARRIED_DASH);
        else for (int n = digits(carried, d), i = 0; i < n; ++i) on.set(CARRIED_FIRST + i * 10 + d[i]);
    }
    if (kind == Kind::COUNT && carried >= 0) {
        if (digits(std::min(carried, 99), d) == 1) on.set(ONE_FIRST + d[0]);
        else { on.set(TENS_FIRST + d[0]); on.set(UNITS_FIRST + d[1]); }
    }
    return on;
}

} // namespace vr8::cardnumsmath
