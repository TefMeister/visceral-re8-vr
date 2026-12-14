-- q_gun.lua -- TEST ONLY, run through probe.py (2026-12-14, RE8-140's survey of every gun's moving part): gives the gun
-- with item id WANT when the case has none (createItemCore + addItem, the route of 2026-10-24) and asks the game's own
-- weapon change for it (app.PlayerWeaponChange.set_RequestedItem, KNOWN.md). probe.py swaps WANT in before sending.
local WANT = 0 --[[WANT]]
local im = sdk.get_managed_singleton("app.InventoryManager")
local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local gave = "had it"
if not inv:call("hasItem", WANT, false, false) then
    local core = im:call("createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", WANT, 1, 0, 0)
    local work = core and core:call("get_work")
    if not work then return "could not make the item" end
    inv:call("addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", work, false, false, false)
    gave = "given"
end
local list = inv:call("findItems", WANT, false, false)
local item = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not item then return gave .. ", but not found in the case" end
local tn = item:get_type_definition():get_full_name()
if not item:get_type_definition():is_a("app.ItemCore") then
    item = item:get_field("<Item>k__BackingField") or item:get_field("Item") or item
end
local v = rawget(_G, "re8vr")
local player = v and v.player
if not player then return gave .. ", no player (re8vr.player)" end
local wc = nil
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do
    local ok, up = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and up and not wc then wc = up:call("get_playerWeaponChange") end
end
if not wc then return gave .. ", no weapon change part" end
wc:call("set_RequestedItem", item)
pcall(function() wc:call("equipWeapon", item, true) end)   -- the old holster script's own call (re8_vr_holster.lua native_equip)
return gave .. ", asked the weapon change for it (the list gave a " .. tn .. ")"
