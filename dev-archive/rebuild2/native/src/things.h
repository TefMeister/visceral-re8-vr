// things.h -- rebuild 2 (2026-12-25, RE8-270): is a thing of thingslist.h in the case, and as which item. Reads only.
#pragma once
#include "base.h"
#include "thingslist.h"

namespace vr8::things {

MO* in_case(Thing t, uint32_t* id = nullptr);   // its first copy the case holds, as an app.ItemCore; nullptr = none
int count(Thing t);                             // all its copies together; -1 = the case could not be asked

} // namespace vr8::things
