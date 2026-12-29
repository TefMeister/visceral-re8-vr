// switches.h -- rebuild 2, RULE 10: every part has its switch in off.txt, so a fault is halved in two launches.
// reframework/data/visceral_re8/off.txt: part names, one per line or space-separated; "#" starts a comment word.
// Read once, at the first question. No file = everything on. Never shipped with a file in place.
#pragma once

namespace vr8::switches {

bool off(const char* part);
void live();           // 2026-12-29, TEST ONLY: off-live.txt, read again every second while it is there: a part off and on with the game running (a part that
                       // hooked something at the start keeps its hook). Main thread, on_update.
const char* all();     // every name in off.txt, space-separated ("" = none): the recorders stamp their files with it

} // namespace vr8::switches
