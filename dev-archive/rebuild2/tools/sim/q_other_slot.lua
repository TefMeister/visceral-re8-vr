-- q_other_slot.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): what the equip controller's "other weapon" slots hold; HOW = "look" or "clear"
-- (slot SLOT set to nothing: the game leaves a weapon in it that the right hand took over, and then refuses to equip it there again).
local HOW, SLOT = "look", 1
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local up; for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do local ok, u = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end); if ok and u and not up then up = u end end
local eq = up:call("get_equipController"); local arr = eq:get_field("EquipOtherWeaponSlot"); local out = { arr:get_type_definition():get_full_name() }
if HOW == "clear" then
    local ok, e = pcall(function() arr:call("Set", SLOT, nil) end); out[#out + 1] = "Set: " .. tostring(ok) .. " " .. tostring(e or "")
end
local n = 0; pcall(function() n = arr:call("get_Length") end)
for i = 0, math.max(4, n - 1) do
    local ok, w = pcall(function() return arr:call("Get", i) end)
    out[#out + 1] = i .. "=" .. (ok and (w and w:get_field("Mesh"):call("get_GameObject"):call("get_Name") or "nothing") or "?")
end
return table.concat(out, " | ")
