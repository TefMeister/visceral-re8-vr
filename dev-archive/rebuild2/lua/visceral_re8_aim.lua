-- visceral_re8_aim.lua -- rebuild 2 (2026-12-11, RE8-113 V3, the Weapon tab of Enhanced VR Presence): THE WEAPON IN THE
-- RIGHT HAND, aimed, moved and sized per weapon. Tefa, 2026-12-11: "can you now build the other tabs into the app".
--
-- WHY A SCRIPT (the native plugin is the default, PREFERENCES "C++ OR LUA"): praydog's VR mode places the right hand, and so
-- the gun, at the controller turned by re8vr.right_hand_rotation_offset and moved by re8vr.right_hand_position_offset. Those
-- live in re8_vr.lua's own table; only a script can set them.
--
-- WHAT (the knowledge of b178's visceral_re8_zones.lua, 2026-10-25 and 2026-12-08, ported; that file is not installed):
--   zones.json "aim" (per gun "3046", over "default"): pitch / yaw / roll in degrees about the controller's axes, x / y / z
--   in cm (z forward), size in percent (0 = the size the game made it, -50 half, +50 one and a half). The VR mode's own
--   offsets are kept and every change is laid over them, so nothing piles up; an all-zero aim puts them back exactly. When
--   re8_vr.lua sets its offsets again (OpenXR came up late, its VISCERAL lines of 2026-11-26), the new ones are kept as the base.
--   The size is the weapon object's own local scale, so the hands are never scaled; a weapon never sized here is left alone.
local TAG = "[visceral-re8 aim]"
local FILE = "visceral_re8/zones.json"
local RELOAD_EVERY_S = 0.25
local SIZE_MIN, SIZE_MAX = -50, 50

local cfg, last_load = {}, -100
local base_rot, base_pos = nil, nil        -- the VR mode's own offsets
local set_rot, set_pos = nil, nil          -- what this script last put in (to notice the VR mode setting them again)
local applied = nil
local size_xf, size_applied = nil, nil

local function now() return os.clock() end
local function load()
    local ok, t = pcall(json.load_file, FILE)
    if ok and type(t) == "table" then cfg = t end
end

local function weapon_go()
    local v = rawget(_G, "re8vr")
    if not v or not v.weapon then return nil end
    -- in Village the weapon's object is its owner field (re8_vr.lua update_muzzle_data: get_GameObject is RE7's);
    -- found live 2026-12-11: get_GameObject gave nothing, so the gun read as 0
    local go
    pcall(function() go = v.weapon:get_field("<owner>k__BackingField") end)
    if not go then pcall(function() go = v.weapon:call("get_GameObject") end) end
    return go
end
-- "ri3046_Inventory" -> 3046, the number zones.json keys the gun by
local function gun_number(go)
    local name
    pcall(function() name = go:call("get_Name") end)
    local n = name and tonumber(string.match(name, "ri(%d+)")) or nil
    return n or 0
end
local function aim_for(gun)
    local g = cfg[tostring(gun)]
    local a = type(g) == "table" and g.aim or nil
    if type(a) ~= "table" then local d = cfg["default"]; a = type(d) == "table" and d.aim or nil end
    return type(a) == "table" and a or {}
end
local function axis_q(ax, ay, az, deg)
    local h = math.rad(deg or 0) / 2
    local s = math.sin(h)
    return Quaternion.new(math.cos(h), ax * s, ay * s, az * s)
end
local function same_q(a, b) return a and b and math.abs(a.w - b.w) + math.abs(a.x - b.x) + math.abs(a.y - b.y) + math.abs(a.z - b.z) < 1e-5 end
local function same_p(a, b) return a and b and math.abs(a.x - b.x) + math.abs(a.y - b.y) + math.abs(a.z - b.z) < 1e-6 end

local function aim_tick(gun)
    local v = rawget(_G, "re8vr")
    if not v then return end
    local q, p = v.right_hand_rotation_offset, v.right_hand_position_offset
    if not q or not p then return end
    -- the offsets as they stand are not ours: the VR mode set them (at load, or again later): they are the base now
    if not base_rot or not (same_q(q, set_rot) and same_p(p, set_pos)) then
        base_rot = Quaternion.new(q.w, q.x, q.y, q.z)
        base_pos = Vector4f.new(p.x, p.y, p.z, p.w)
        applied = nil
        log.info(TAG .. " the VR mode's right-hand offsets taken as the base")
    end
    local a = aim_for(gun)
    local pi, ya, ro = tonumber(a.pitch) or 0, tonumber(a.yaw) or 0, tonumber(a.roll) or 0
    local x, u, f = tonumber(a.x) or 0, tonumber(a.y) or 0, tonumber(a.z) or 0
    local key = string.format("%d %.2f %.2f %.2f %.2f %.2f %.2f", gun, pi, ya, ro, x, u, f)
    if key == applied then return end
    applied = key
    local extra = (axis_q(0, 1, 0, ya) * axis_q(1, 0, 0, pi) * axis_q(0, 0, 1, ro)):normalized()
    set_rot = (extra * base_rot):normalized()
    set_pos = Vector4f.new(base_pos.x + x / 100, base_pos.y + u / 100, base_pos.z - f / 100, base_pos.w)
    v.right_hand_rotation_offset = set_rot
    v.right_hand_position_offset = set_pos
    log.info(TAG .. string.format(" weapon %d: turned %.1f / %.1f / %.1f deg (pitch / yaw / roll), moved %.1f / %.1f / %.1f cm (right / up / forward)", gun, pi, ya, ro, x, u, f))
end

local function size_tick(go, gun)
    local size = tonumber(aim_for(gun).size) or 0
    if size < SIZE_MIN then size = SIZE_MIN elseif size > SIZE_MAX then size = SIZE_MAX end
    local xf
    pcall(function() xf = go:call("get_Transform") end)
    if not xf then size_xf, size_applied = nil, nil; return end
    local addr = xf:get_address()
    if addr == size_xf and size == size_applied then return end
    if addr ~= size_xf and size == 0 then size_xf, size_applied = addr, 0; return end   -- never sized here: left alone
    local s = 1 + size / 100
    local ok = pcall(function() xf:call("set_LocalScale", Vector3f.new(s, s, s)) end)
    size_xf, size_applied = addr, size
    log.info(TAG .. string.format(" weapon %d: size %+d%% (scale %.2f)%s", gun, size, s, ok and "" or " - COULD NOT SET"))
end

re.on_pre_application_entry("UpdateBehavior", function()
    if now() - last_load > RELOAD_EVERY_S then last_load = now(); load() end
    local go = weapon_go()
    local gun = go and gun_number(go) or 0
    pcall(aim_tick, gun)
    if go and gun > 0 then pcall(size_tick, go, gun) end
end)

re.on_script_reset(function()   -- the VR mode's own offsets and the weapon's own size back
    local v = rawget(_G, "re8vr")
    if v and base_rot then pcall(function() v.right_hand_rotation_offset = base_rot; v.right_hand_position_offset = base_pos end) end
    if size_applied and size_applied ~= 0 then
        local go = weapon_go()
        if go then pcall(function() go:call("get_Transform"):call("set_LocalScale", Vector3f.new(1, 1, 1)) end) end
    end
end)
log.info(TAG .. " loaded: zones.json \"aim\" sets the weapon in the right hand (Enhanced VR Presence, the Weapon tab)")
