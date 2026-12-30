// gunpick.h -- rebuild 2 (2026-12-17, RE8-174; Tefa: "under weapons tab i can choose what weapon to have in my hand"):
// THE GUN IN HAND, PICKED FROM THE APP.
//
// Enhanced VR Presence's Weapon tab sends the command "gun:<item id>" (evp.json "cmd" with a new "cmd_seq"; puppet.cpp
// hands it here). The route is the one tools/sim/q_gun.lua proved (2026-12-14, every gun of RE8-140's survey):
//   1. app.InventoryManager (singleton) -> get_activeInventory
//   2. the case has no such item (hasItem(id, false, false)): createItemCore(UInt32, Int32, UInt32, Int32)(id, 1, 0, 0) ->
//      get_work -> addItem(app.ItemCore.InstanceWork, Boolean, Boolean, Boolean)(work, false, false, false)
//   3. findItems(id, false, false) -> get_Item(0), unwrapped to app.ItemCore (<Item>k__BackingField) when it is a wrapper
//   4. the player's app.PlayerUpdaterFPS (else app.PlayerUpdaterPl2001FPS) -> get_playerWeaponChange ->
//      set_RequestedItem(item), then equipWeapon(item, true) (the old holster script's own call)
// It asks the game's own weapon change; it never puts a gun in the hand itself. One log line per step taken.
// "guns" for the state file: which of the 12 known guns the case holds, looked at once a second at most.
// pick() runs in puppet::frame's command step and ASKS the request gate (RULE 5, gate.h: an item and equip request is
// made only there, on the main thread, never without a player); the steps above run when the gate makes it. Switch "gunpick" in off.txt.
// [NOT built into the mod; syntax-checked only in a scratch folder, 2026-12-17]
#pragma once
#include "base.h"

#include <cstdint>
#include <string>
#include <vector>

namespace vr8::gunpick {
// the app's command text after "gun:" (a decimal item id); true = a good id, asked of the gate
bool pick(const std::string& id_text);
// 2026-12-17 (RE8-160 step B, the holsters): the same route for an item someone else found. Call ONLY from a request the
// gate makes. item: an app.ItemCore (or a wrapper with one in <Item>k__BackingField); who: for the log line.
// true = the weapon change was asked (set_RequestedItem, then equipWeapon(item, true)).
bool equip_item(MO* item, const char* who);
// RE8-220: the gun in hand put away (the weapon change's removeWeaponWithNoAction). ONLY from a request the gate makes.
bool put_away(const char* who);
MO* active_inventory();
bool player_set_up();                  // 2026-12-30 (spare.cpp): the updater's own isSetupFinished; before it, get_equipController throws (a load: 30 s of error lines)
MO* player_part(const char* getter);   // 2026-12-29 (medhand.h): a part of the player's updater: "get_playerWeaponChange", "get_equipController"; nullptr = none
MO* player_status();            // 2026-12-25 (RE8-270, heal.h): app.IPlayerStatus of the player, for its yes / no questions; nullptr when not in play
MO* item_in_case(uint32_t id);  // 2026-12-25 (RE8-246): the item of that number as an app.ItemCore, nullptr = the case holds none (a read)
const char* name_of_item(uint32_t id);   // "LEMI" ... for the 12 known guns, else "an item"      // app.InventoryManager -> get_activeInventory, nullptr when not in play
// a method by full signature or bare name + parameter count, up the parents; false when missing or it threw
bool call(MO* o, const char* name, std::vector<void*> args, MO** ptr = nullptr, void* out = nullptr, size_t size = 0);
MO* as_item_core(MO* item);  // the app.ItemCore inside a wrapper (findItems, a quick slot), else the object itself
// once a second at most: which known guns the case holds (UpdateBehavior pre)
void frame();
// for evp_state.json: ,"guns":[97158149, ...] (the item ids owned, as last looked at)
std::string state_json();
} // namespace vr8::gunpick
