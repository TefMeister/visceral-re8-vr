-- q_freespot.lua -- TEST ONLY, run through probe.py (2026-12-30): whatever sits in one quick slot (= holster; holsters.h: Up, Right, Down, Left) taken out of it. A gun
-- a check before this one was given moves into the first free slot by the game's own doing: the F2 sat in the left hip when the pipe bomb was to go there (RT-081).
local SPOT = "Down" --[[SPOT]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local slot = sdk.find_type_definition("app.QuickSlotName"):get_field(SPOT):get_data(nil)
local it = inv:call("getItemFromQuickSlot", slot, false); if not it then return "FREE " .. SPOT .. ": was empty" end
if not it:get_type_definition():is_a("app.ItemCore") then it = it:get_field("<Item>k__BackingField") or it:get_field("Item") or it end
local id = it:call("get_work"):call("get_itemID"); inv:call("unequipFromQuickSlot", it)
return "FREE " .. SPOT .. ": " .. tostring(id) .. " taken out, now " .. (inv:call("getItemFromQuickSlot", slot, false) and "STILL FULL" or "empty")
