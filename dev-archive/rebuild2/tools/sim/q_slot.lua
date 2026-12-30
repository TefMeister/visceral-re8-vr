-- q_slot.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the carried gun WANT put into a holster's quick slot (HASH: Up 2032792067 = right shoulder,
-- Right 249966296 = right hip, Down 2311674127 = left hip, Left 4093525667 = left shoulder). A check that took a gun out (q_unslot.lua) puts it back with this.
local WANT, HASH = 0 --[[ID]], 2032792067 --[[HASH]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local was = inv:call("getQuickSlotFromItem", w); inv:call("equipToQuickSlot", HASH, w, false)
return "slot " .. tostring(was) .. " -> " .. tostring(inv:call("getQuickSlotFromItem", w))
