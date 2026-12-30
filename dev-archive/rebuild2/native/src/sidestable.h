// sidestable.h -- rebuild 2 (2026-12-30, RE8-273 + RE8-274): THE TABLE OF SIDES and the mirror, the sums only. No game in
// this file: native/tests/sidestest.cpp checks every row and the mirror against the game's own numbers.
//
// Tefa, 2026-12-30: "this work will get used to make a left handed profile as well, so this work is more improtant than just
// the spare gun". So no part asks "left or right" for a gun's work any more: it asks for THE GUN HAND (it holds the gun) or
// THE WORK HAND (it racks, holds the magazine, steadies). Each is one row here: its buttons, its controller, its joints.
//
// THE MIRROR. Every hold, zone and path Tefa tuned was tuned with the gun in the RIGHT hand. With the gun in the left hand
// the same numbers are used, mirrored across the gun's own middle: x is the gun's left-right [2026-12-18, leftgrip.cpp], and
// the two arms' joints are each other's mirror the same way. The game says so itself: its Wolfsbane has a mounting for either
// hand, and the right one with x flipped lands 15 degrees and 1.2 cm from the left one it was given by hand; flipped along y
// or z it misses by more than 160 degrees [verified-numerically 2026-12-30, the test below plays it].
#pragma once
#include "bridge.h"

namespace vr8::sides {

struct Side {
    const char* word;          // "left" / "right", for the log
    int hand;                  // 0 = left, 1 = right: bridge::pulse, fingerwall's arms, handpose's sides
    int ik;                    // its place in the game's HandIK list: [0] right, [1] left
    bridge::Slot grip, trigger, low, high, asleep, at, turn;   // low / high: X / Y on the left, A / B on the right
    const wchar_t* wrist;
    bool right() const { return hand == 1; }
};

inline constexpr Side LEFT{"left", 0, 1, bridge::S_L_GRIP, bridge::S_L_TRIGGER, bridge::S_L_X, bridge::S_L_Y, bridge::S_LEFT_ASLEEP, bridge::S_LEFT_AT, bridge::S_LEFT_TURN, L"L_Hand"};
inline constexpr Side RIGHT{"right", 1, 0, bridge::S_R_GRIP, bridge::S_R_TRIGGER, bridge::S_R_A, bridge::S_R_B, bridge::S_RIGHT_ASLEEP, bridge::S_RIGHT_AT, bridge::S_RIGHT_TURN, L"R_Hand"};

// the hand that holds the gun, and the other one
constexpr const Side& holder(bool gun_in_left) { return gun_in_left ? LEFT : RIGHT; }
constexpr const Side& worker(bool gun_in_left) { return gun_in_left ? RIGHT : LEFT; }

// the mirror across x = 0 of a place (V: x y z) and of a turn (Q: x y z w). Done twice it is what it was; a pose of one thing
// in another's frame may be mirrored whole (place and turn), and poses mirrored one by one still fit together
template <class V> constexpr V mirrored_place(V v) { v.x = -v.x; return v; }
template <class Q> constexpr Q mirrored_turn(Q q) { q.y = -q.y; q.z = -q.z; return q; }

} // namespace vr8::sides
