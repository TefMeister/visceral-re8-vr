-- q_unslot.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the carried gun WANT taken out of its quick slot (= its holster). A gun that is
-- given or picked up goes into the first free slot by the game's own doing, and a gun in a holster is not the spare (sparerule.h).
local WANT = 0 --[[ID]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local was = inv:call("getQuickSlotFromItem", w); inv:call("unequipFromQuickSlot", w)
return "slot " .. tostring(was) .. " -> " .. tostring(inv:call("getQuickSlotFromItem", w))
