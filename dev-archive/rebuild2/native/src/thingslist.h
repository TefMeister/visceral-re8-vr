// thingslist.h -- rebuild 2 (2026-12-25, RE8-270): THE THINGS BESIDES THE GUNS a hand can take off the body: the knife, the bombs, the
// mine, the med drink. Names and numbers only, no game in it, so native/tests/holstertest.cpp runs over the shipped list.
//
// One thing is several items of the game: the same bomb, mine or bottle stands there two or three times under other numbers (which copy the
// case holds is asked in play, things.cpp). An item's number is murmur3-32 of its name "riNNNN" (UTF-16, seed 0xFFFFFFFF): the test works
// every number out again from its name. Which name is which thing: read from the prefabs' models and the game's own texts [measured
// 2026-12-25, files; note engine-research/inbox/2026-12-25-reader-re8-270-med-drink-bombs-counts-and-the-heal-call.md].
#pragma once
#include <cstdint>
#include <cstring>

namespace vr8::things {

enum class Thing : int { NONE = -1, KNIFE = 0, PIPEBOMB, MINE, FLASH, GRENADE, MED, COUNT };
constexpr const char* NAME[(int)Thing::COUNT] = {"knife", "pipebomb", "mine", "flash", "grenade", "med"};   // second_items.txt's words

struct Copy { Thing thing; uint32_t id; const char* object; };   // object: how the thing in the hand is called, up to its first "_"
constexpr Copy COPIES[] = {
    {Thing::KNIFE, 2292458104u, "ri3022"},    {Thing::KNIFE, 2236906984u, "ri3034"},    {Thing::KNIFE, 905053000u, "ri3112"},   // every melee
    {Thing::KNIFE, 489184312u, "ri3123"},                                                                                      // weapon there is
    {Thing::PIPEBOMB, 1042576120u, "ri3044"}, {Thing::PIPEBOMB, 3652020516u, "ri3096"}, {Thing::PIPEBOMB, 2385340303u, "ri3149"},
    {Thing::MINE, 3213662355u, "ri3051"},     {Thing::MINE, 4246276207u, "ri3095"},
    {Thing::FLASH, 1131327709u, "ri3058"},    {Thing::FLASH, 1839283402u, "ri3132"},
    {Thing::GRENADE, 1617108900u, "ri3118"},  {Thing::GRENADE, 1535584369u, "ri3131"},
    {Thing::MED, 1429493426u, "ri1020"},      {Thing::MED, 941205456u, "ri1022"},       // the heal button's own four, in its order
    {Thing::MED, 1213926402u, "ri1038"},      {Thing::MED, 1656426112u, "ri1039"},
};

constexpr const char* name(Thing t) { return t > Thing::NONE && t < Thing::COUNT ? NAME[(int)t] : "none"; }
// a throwable is wound up by the game's aim and thrown when aim is let go (holsters.h, RE8-260): the grip that draws one is never aim
constexpr bool throwable(Thing t) { return t == Thing::PIPEBOMB || t == Thing::MINE || t == Thing::FLASH || t == Thing::GRENADE; }

inline bool by_name(const char* word, Thing& out) {   // false = no such word; "none" is one
    if (std::strcmp(word, "none") == 0) { out = Thing::NONE; return true; }
    for (int i = 0; i < (int)Thing::COUNT; ++i) if (std::strcmp(word, NAME[i]) == 0) { out = (Thing)i; return true; }
    return false;
}
inline Thing of_item(uint32_t id) {
    for (const Copy& c : COPIES) if (c.id == id) return c.thing;
    return Thing::NONE;
}
inline const Copy* of_object(const char* object) {   // "ri3044_Inventory" -> the pipe bomb's first copy; nullptr = none of these
    for (const Copy& c : COPIES) if (std::strncmp(object, c.object, std::strlen(c.object)) == 0) return &c;
    return nullptr;
}
constexpr uint32_t first_item(Thing t) {             // the copy whose number stands for the thing (its card), 0 = none
    for (const Copy& c : COPIES) if (c.thing == t) return c.id;
    return 0;
}

} // namespace vr8::things
