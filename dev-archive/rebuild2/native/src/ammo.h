// ammo.h -- rebuild 2 (2026-12-02, RE8-105 step 4): the rounds of the gun in hand, Village's own model.
//
// Read from b178's player.cpp (the knowledge; written fresh on the checked calls): a gun is an item
// (app.WeaponGunCore); its record (get_work) holds the loaded rounds as includeStackSize, the most it takes as
// getMaxIncludeStackSize; the carried rounds are app.Inventory.getTotalStackSize(bullet item id, false, false); the
// gun's own reload() tops the record up from the carried rounds the game's way (measured in b178, 2026-10-18 on).
// The game's ammo display hears of a change through the gun's own ReloadHandler (a System.Action), fired the way a
// finished reload fires it. [verified-live in b178 on the March build; on the nightly: compile-verified only]
//
// Everything here that CHANGES the game (set_loaded, fill_from_carried, tell_display) must be called from inside a
// request-gate ask (gate.h, rule 5); the readers may be called anywhere on the main thread.
#pragma once

#include "base.h"

#include <cstdint>

namespace vr8::ammo {

int loaded();               // rounds in the gun in hand; -1 = not known
int capacity();             // the most it takes; -1 = not known
int carried();              // rounds of its kind carried; -1 = not known
int loaded_in(MO* gun);     // 2026-12-25 (RE8-246, cardnums.h): the same two of ANY gun of the case, by its item (app.WeaponGunCore)
int carried_for(MO* gun);
bool set_loaded(int rounds);
int fill_from_carried();    // the game's own reload(): returns how many rounds went in
int load_from_carried(int n);   // 2026-12-19 (RE8-207): the game's reload(int): n rounds from the carried ones (a shell by hand: 1)
uint32_t bullet();              // 2026-12-24: the item number of the rounds the gun in hand takes; 0 = none, or not known
int carried_of(uint32_t id);    // rounds of that kind carried; -1 = not known
// 2026-12-24 (shape B, RE8-223): an item of `n` rounds of kind `id` made the game's own way and put into the case
enum class Added { OK, NOT_MADE, REFUSED };
Added add_rounds(uint32_t id, int n, int* made_says = nullptr);
// n rounds of kind `id` ONTO the carried ammo: how many the carried count REALLY went up by (the caller keeps the rest)
int give_to_carried(uint32_t id, int n);
void tell_display();        // the ammo counter is brought up to date

} // namespace vr8::ammo
