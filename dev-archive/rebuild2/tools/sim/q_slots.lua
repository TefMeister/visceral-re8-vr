-- q_slots.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): what sits in the four quick slots (holsters.h: Up, Right, Down, Left). Reads only.
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local td, out = sdk.find_type_definition("app.QuickSlotName"), {}
local name = { [97158149] = "LEMI", [2735256250] = "M1911", [2838037082] = "M1897", [241847407] = "SYG-12", [4186049118] = "F2" }
local spot = { Up = "right shoulder", Right = "right hip", Down = "left hip", Left = "left shoulder" }
for _, n in ipairs({ "Up", "Right", "Down", "Left" }) do
    local slot = td:get_field(n):get_data(nil)
    local ok, it = pcall(function() return inv:call("getItemFromQuickSlot", slot, false) end)
    if ok and it and not it:get_type_definition():is_a("app.ItemCore") then it = it:get_field("<Item>k__BackingField") or it:get_field("Item") or it end
    local id = ok and it and it:call("get_work"):call("get_itemID")
    out[#out + 1] = spot[n] .. ": " .. (id and (name[id] or tostring(id)) or (ok and "empty" or "could not be asked"))
end
return table.concat(out, ", ")
