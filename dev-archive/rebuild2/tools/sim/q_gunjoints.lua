-- q_gunjoints.lua -- TEST ONLY, run through probe.py (2026-12-19, RE8-198): every joint of the gun in hand, its place and
-- turn in the GUN's own frame (the gun transform's axes, metres), plus the gun mesh's local box if the mesh says it.
local v = rawget(_G, "re8vr")
local player = v and v.player
if not player then return "no player" end
local gun = nil
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdater" }) do
    local ok, up = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and up and not gun then
        local pg = up:call("get_playerGun")
        local w = pg and pg:call("get_equipWeaponObject")
        local go = w and (w:get_field("<owner>k__BackingField") or w:call("get_GameObject"))
        gun = go
    end
end
if not gun then return "no gun" end
local tf = gun:call("get_Transform")
local gp, gq = tf:call("get_Position"), tf:call("get_Rotation")
local inv = gq:conjugate()
local out = { "gun " .. gun:call("get_Name") .. string.format(" at %.4f %.4f %.4f q %.4f %.4f %.4f %.4f", gp.x, gp.y, gp.z, gq.x, gq.y, gq.z, gq.w) }
local joints = tf:call("get_Joints")
local n = joints and joints:call("get_Count") or (joints and #joints) or 0
local list = joints and joints:get_elements() or {}
for _, j in ipairs(list) do
    local p, q = j:call("get_Position"), j:call("get_Rotation")
    local d = p - gp
    local l = inv * d
    local lq = inv * q
    local par = j:call("get_Parent")
    out[#out + 1] = string.format("%-18s local %7.1f %7.1f %7.1f mm  turn %.3f %.3f %.3f %.3f  parent %s", j:call("get_Name"), l.x * 1000, l.y * 1000, l.z * 1000,
        lq.x, lq.y, lq.z, lq.w, par and par:call("get_Name") or "-")
end
return table.concat(out, "\n")
