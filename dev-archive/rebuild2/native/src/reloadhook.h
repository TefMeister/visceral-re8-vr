// reloadhook.h -- part of reload.cpp, split off unchanged on 2026-12-24 (move only; reload.cpp had reached 799 of the 800
// lines the build allows): the hook on the game's own reload request, skipped for a gun that is reloaded by hand.
#pragma once

namespace vr8::reloadhook {

void place();          // once: the hooks on tryReload / requestReload
void block(bool on);   // every frame: is the gun in hand one of ours (the game's own reload is skipped)
unsigned blocked();    // how many requests were skipped so far

} // namespace vr8::reloadhook
