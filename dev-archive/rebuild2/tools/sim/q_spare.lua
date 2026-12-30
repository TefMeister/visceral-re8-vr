-- q_spare.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273, look P1): give item WANT when the case has none, then ask the
-- equip controller for it as an "other" weapon: equipWeaponOther(id, PARAM, slot SLOT). Says what the controller holds after.
local WANT, PARAM, SLOT, MODE = 2735256250, "RevolverHandGunLefty", 1, "other"
local v = rawget(_G, "re8vr"); local player = v and v.player
if not player then return "no player" end
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local gave = "had it"
if not inv:call("hasItem", WANT, false, false) then
    local core = im:call("createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", WANT, 1, 0, 0)
    local work = core and core:call("get_work"); if not work then return "could not make the item" end
    inv:call("addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", work, false, false, false)
    gave = "given"
end
local up
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do
    local ok, u = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and u and not up then up = u end
end
local eq = up and up:call("get_equipController"); if not eq then return "no equip controller" end
local slot = sdk.find_type_definition("app.EquipSlot"):get_field("Slot0" .. SLOT):get_data(nil)
if not slot then return "no slot object" end
local ok, err
if MODE == "other" then
    ok, err = pcall(function() eq:call("equipWeaponOther(System.UInt32, System.String, app.EquipSlot)", WANT, PARAM, slot) end)
elseif MODE == "off" then
    ok, err = pcall(function() eq:call("offEquipWeaponOther(app.EquipSlot)", slot) end)
elseif MODE == "hand" then
    ok, err = pcall(function() eq:call("equipWeapon(System.UInt32, app.EquipSlot)", WANT, slot) end)
end
return gave .. "; " .. MODE .. " " .. PARAM .. " slot " .. SLOT .. ": " .. (ok and "called" or ("threw: " .. tostring(err)))
