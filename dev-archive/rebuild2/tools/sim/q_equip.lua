-- q_equip.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): what the equip controller holds: the right and left
-- weapon, the managed weapons, the "other" slots, the left-hand flags. Reads only.
local v = rawget(_G, "re8vr"); local player = v and v.player
if not player then return "no player" end
local up
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do
    local ok, u = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and u and not up then up = u end
end
if not up then return "no updater" end
local eq = up:call("get_equipController"); if not eq then return "no equip controller" end
local out = {}
local function name(w)
    if not w then return "none" end
    local ok, go = pcall(function() return w:call("get_GameObject") end)
    local n = ok and go and go:call("get_Name") or "?"
    return n .. " (" .. w:get_type_definition():get_full_name() .. ")"
end
out[#out + 1] = "right: " .. name(eq:call("get_equipWeaponRight")) .. " id " .. tostring(eq:call("get_equipWeaponIdRight"))
out[#out + 1] = "left: " .. name(eq:call("get_equipWeaponLeft")) .. " id " .. tostring(eq:call("get_equipWeaponIdLeft"))
local mw = eq:get_field("ManagedWeapons")
local n = mw and mw:call("get_Count") or -1
out[#out + 1] = "managed weapons: " .. tostring(n)
for i = 0, math.min(n, 30) - 1 do
    local w = mw:call("get_Item", i)
    local hand = "?"
    pcall(function() local h = w:call("get_equipHand"); hand = tostring(h and h:get_field("mValue") or h) end)
    local eqd = "?"; pcall(function() eqd = tostring(w:call("get_isEquip")) end)
    local draw = "?"; pcall(function() draw = tostring(w:call("get_GameObject"):call("get_DrawSelf")) end)
    out[#out + 1] = "  " .. i .. " " .. name(w) .. " equip " .. eqd .. " draw " .. draw
end
local other = eq:get_field("EquipOtherWeaponSlot")
if other then
    local ok, len = pcall(function() return other:call("get_Length") end)
    out[#out + 1] = "other slots: " .. tostring(ok and len or "?") .. " " .. other:get_type_definition():get_full_name()
    if ok then for i = 0, len - 1 do local w = other:call("Get", i); out[#out + 1] = "  other " .. i .. " " .. name(w) end end
else out[#out + 1] = "other slots: nil" end
local st = up:call("get_playerStatus")
if st then
    out[#out + 1] = "isUseLeftHandWeapon " .. tostring(st:call("get_isUseLeftHandWeapon")) .. ", isUseLeftHandSequence " .. tostring(st:call("get_isUseLeftHandSequence"))
else out[#out + 1] = "no player status" end
local cfg = eq:get_field("EquipWeaponConfigData"); local wu = cfg and cfg:get_field("WeaponUnits")
out[#out + 1] = "weapon units in the settings: " .. tostring(wu and wu:call("get_Count"))
return table.concat(out, "\n")
