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

namespace vr8::gunpick {
// the app's command text after "gun:" (a decimal item id); true = a good id, asked of the gate
bool pick(const std::string& id_text);
// once a second at most: which known guns the case holds (UpdateBehavior pre)
void frame();
// for evp_state.json: ,"guns":[97158149, ...] (the item ids owned, as last looked at)
std::string state_json();
} // namespace vr8::gunpick
