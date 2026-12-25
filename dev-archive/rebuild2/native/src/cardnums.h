// cardnums.h -- rebuild 2 (2026-12-25, RE8-246): THE AMMO ON THE WEAPON CARDS, live: "10 + 30" under the weapon's name.
//
// Tefa, 2026-12-25: "add the ammo please that's a nice touch"; the same evening: "8 cards in total with long B press - 4 for guns
// and 4 for bomb, mine, knife and med drink". So a card says WHICH ITEM and WHICH KIND OF NUMBER; nothing here knows about quick slots:
//     GUN      rounds in the gun + rounds in the case          COUNT    how many are in the case (bomb, mine, med drink)
//     NONE     no line (the knife)                             BY_ITEM  asked of the item: a gun, a melee weapon (NONE), anything else COUNT
//              (an item the case does not hold has no kind: say COUNT for a card that always stands, it shows 0 then)
//
// HOW: one piece per card, our own flat model visceral/cardnums.mesh with every digit in every place as a mesh part of its own
// (cardnumsmath.h says which; tools/art/number_model.py makes it), made ahead by poolshow while the cards are closed. A number is which parts are
// drawn (via.render.Mesh.setPartsEnable, what pool.cpp shows a magazine with); no material is ever set twice or swapped. The piece gets its
// card's own place, turn and size, AHEAD_M in front of it, so it comes nearer, grows and turns with the card.
// The digits stand on the card's own flat colour (the card's material cannot be see-through) and must have the card's glow: card_files.py --glow
// the same for all. Only on a card of our own picture: the plain tablet has no patch for them.
//
// Reads only: the item by its number out of the case (gunpick.cpp's findItems), its record as ammo.cpp reads the gun in hand. While
// the cards are open every READ_EVERY_S, closed not at all. Switch "cardnums" in off.txt. [compile-verified 2026-12-25; not run]
#pragma once
#include "base.h"
#include "cardnumsmath.h"
#include "poolshow.h"

#include <string>

namespace vr8::cardnums {

constexpr int CARDS = poolshow::NUMBERS;
constexpr float AHEAD_M = 0.0015f;         // in front of the card, or the two flicker through each other
constexpr float READ_EVERY_S = 0.5f;

using cardnumsmath::Kind;
struct Card { uint32_t item = 0; Kind kind = Kind::BY_ITEM; };

void frame(const Card* cards, int n, bool open);   // UpdateBehavior pre, in play, before poolshow::frame(); cards[i] keeps its i while open
// PrepareRendering post, before poolshow::pose(), right after card i's own panel(): the same place, turn and size; toward: to the player
void show(int i, const Vec3& at, const Quat& turn, const Vec3& scale, const Vec3& toward);
std::string state_json();                  // ,"cardnums":{...}

} // namespace vr8::cardnums
