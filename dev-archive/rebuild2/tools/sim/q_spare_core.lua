-- q_spare_core.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273 step 0): the carried gun WANT mounted as the "other" weapon by the
-- form of the call that takes the weapon itself: equipWeaponOther(app.WeaponCore, System.String, app.EquipSlot). The case has none: one is given.
-- A gun that was never in the right hand is the point of it. MODE "off" takes it away again.
local WANT, PARAM, SLOT, MODE = 2735256250, "ri3008_Lefty", 1, "other"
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
local list = inv:call("findItems", WANT, false, false)
local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not w then return gave .. "; not in the case after that" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local before = "once " .. tostring(w:call("get_isEquippedOnce")) .. ", equip " .. tostring(w:call("get_isEquip"))
local ok, err
if MODE == "off" then ok, err = pcall(function() eq:call("offEquipWeaponOther(app.EquipSlot)", slot) end)
else ok, err = pcall(function() eq:call("equipWeaponOther(app.WeaponCore, System.String, app.EquipSlot)", w, PARAM, slot) end) end
local mesh = w:get_field("Mesh"); local go = mesh and mesh:call("get_GameObject"); local where = "no object"
if go then
    local tf = go:call("get_Transform"); local par = tf:call("get_Parent"); local p, a = tf:call("get_LocalPosition"), tf:call("get_LocalEulerAngle")
    where = string.format("%s draw %s under %s joint %s local %.3f %.3f %.3f / %.3f %.3f %.3f", go:call("get_Name"), tostring(go:call("get_DrawSelf")),
        par and par:call("get_GameObject"):call("get_Name") or "none", tostring(tf:call("get_ParentJoint")), p.x, p.y, p.z, a.x, a.y, a.z)
end
return gave .. "; before: " .. before .. "; " .. MODE .. " " .. PARAM .. " slot " .. SLOT .. ": " .. (ok and "called" or ("threw: " .. tostring(err))) .. "\n" .. where
