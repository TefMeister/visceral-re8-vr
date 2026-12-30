-- q_spare_where.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the extra weapon in "other" slot SLOT: is it drawn, where
-- is it, what does it hang on, where is its muzzle, how many rounds. Reads only. FIRE = true also fires it along its muzzle (look P2).
local SLOT, FIRE = 1, false
local v = rawget(_G, "re8vr"); local player = v and v.player
if not player then return "no player" end
local up
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do
    local ok, u = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and u and not up then up = u end
end
local eq = up and up:call("get_equipController"); if not eq then return "no equip controller" end
local w = eq:get_field("EquipOtherWeaponSlot"):call("Get", SLOT)
if not w then return "other slot " .. SLOT .. " is empty" end
local out = {}
local function p3(p) return string.format("%.3f %.3f %.3f", p.x, p.y, p.z) end
local mesh = w:get_field("Mesh")
local go = mesh and mesh:call("get_GameObject")
local tr = go and go:call("get_Transform")
out[#out + 1] = "object: " .. tostring(go and go:call("get_Name")) .. ", drawn " .. tostring(go and go:call("get_DrawSelf")) .. ", mesh on " .. tostring(mesh and mesh:call("get_Enabled"))
if tr then
    out[#out + 1] = "place " .. p3(tr:call("get_Position"))
    local par = tr:call("get_Parent"); local pj = tr:call("get_ParentJoint")
    out[#out + 1] = "hangs on " .. tostring(par and par:call("get_GameObject"):call("get_Name")) .. ", joint " .. tostring(pj)
end
local ptr = player:call("get_Transform")
for _, jn in ipairs({ "L_Wep", "R_Wep", "L_Palm", "R_Palm", "L_Hand", "R_Hand" }) do
    local j = ptr:call("getJointByName", jn)
    if j then out[#out + 1] = "player " .. jn .. " " .. p3(j:call("get_Position")) end
end
local mj = w:get_field("MuzzleJoint")
out[#out + 1] = "muzzle joint " .. tostring(mj ~= nil)
pcall(function() out[#out + 1] = "equipHand " .. tostring(w:call("get_equipHand"):get_field("Value")) end)
pcall(function() out[#out + 1] = "rounds: usable " .. tostring(w:call("get_usableBulletNum")) .. ", shootable " .. tostring(w:call("get_isShootable")) .. ", ready " .. tostring(w:call("get_readyShoot")) end)
if FIRE and mj then
    local pos = mj:call("get_Position"); local dir = mj:call("get_AxisZ")
    out[#out + 1] = "muzzle " .. p3(pos) .. " dir " .. p3(dir)
    local ray = ValueType.new(sdk.find_type_definition("via.Ray"))
    ray:set_field("from", pos); ray:set_field("dir", dir)
    local ok, err = pcall(function() return w:call("shoot(via.Ray, System.Boolean, System.Boolean, System.Boolean)", ray, false, false, false) end)
    out[#out + 1] = "shoot: " .. (ok and ("called, gave " .. tostring(err)) or ("threw: " .. tostring(err)))
    pcall(function() out[#out + 1] = "rounds after: usable " .. tostring(w:call("get_usableBulletNum")) end)
end
return table.concat(out, "\n")
