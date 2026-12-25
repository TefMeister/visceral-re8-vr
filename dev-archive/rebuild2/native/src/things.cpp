// things.cpp -- see things.h
#include "things.h"

#include "ammo.h"
#include "gunpick.h"

namespace vr8::things {

MO* in_case(Thing t, uint32_t* id) {
    if (id != nullptr) *id = 0;
    for (const Copy& c : COPIES) {
        if (c.thing != t) continue;
        MO* item = gunpick::item_in_case(c.id);
        if (!is_managed(item)) continue;
        if (id != nullptr) *id = c.id;
        return item;
    }
    return nullptr;
}

int count(Thing t) {
    int all = -1;
    for (const Copy& c : COPIES) {
        if (c.thing != t) continue;
        const int n = ammo::carried_of(c.id);   // the game's own count of every stack of that number (getTotalStackSize)
        if (n >= 0) all = (all < 0 ? 0 : all) + n;
    }
    return all;
}

} // namespace vr8::things
