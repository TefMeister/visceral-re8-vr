-- visceral_re8_aim.lua -- rebuild 2 (2026-12-11, RE8-113 V3, the Weapon tab of Enhanced VR Presence): THE WEAPON IN THE
-- RIGHT HAND, aimed, moved and sized per weapon. Tefa, 2026-12-11: "can you now build the other tabs into the app".
--
-- WHY A SCRIPT (the native plugin is the default, PREFERENCES "C++ OR LUA"): praydog's VR mode places the right hand, and so
-- the gun, at the controller turned by re8vr.right_hand_rotation_offset and moved by re8vr.right_hand_position_offset. Those
-- live in re8_vr.lua's own table; only a script can set them.
--
-- THE GUN'S OWN AXES (RE8-127, 2026-12-14, Tefa at the monitor: "Roll left/right is reversed, move down/up and back forward
-- are swapped"): REFramework's RE8VR.cpp places the hand at (camera * controller) * rotation_offset, moved by
-- (camera * controller) * position_offset, so the old script turned and moved the gun along the CONTROLLER's axes. The game
-- holds the gun about a quarter turn against them: measured 2026-12-14 with the robot's hold (evp_state.json gun_w before /
-- after MOVE UP 5 cm, then MOVE FORWARD 5 cm): controller up = the gun's back (-4.96 cm along its barrel), controller forward
-- = the gun's up (+4.87 cm); the hand's rotation times the inverse of the offset gave the measured controller frame exactly.
-- So now every slider works in the gun's own frame (x left, y up, z along the barrel): the gun's place in the hand M (the hand
-- joint R_Hand to the weapon's transform, read live once per gun) gives the gun in the controller frame, base * M; the new
-- offset is base * M * E * M^-1 (E: the turn about the gun's own axes), and the move is (offset * M) applied to it.
-- The file's numbers are unchanged (Weapon Poser's, shared with the Darkness port): + pitch up, + yaw LEFT, + roll LEFT,
-- + x right, + y up, + z forward.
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
-- RE8-149 (2026-12-14, Tefa: the Weapon tab "very laggy"): the app also writes the weapon in hand's numbers alone into
-- aim_live.json; read 30 times a second, it wins over zones.json for that weapon (both are written together)
local LIVE_FILE = "visceral_re8/aim_live.json"
local LIVE_EVERY_S = 1 / 30
local live, last_live = nil, -100
local SIZE_MIN, SIZE_MAX = -50, 50

local cfg, last_load = {}, -100
local base_rot, base_pos = nil, nil        -- the VR mode's own offsets
local set_rot, set_pos = nil, nil          -- what this script last put in (to notice the VR mode setting them again)
local applied = nil
local size_xf, size_applied = nil, nil
-- the gun's place against the hand (R_Hand), per gun: read live the first time it is needed with the gun in hand.
-- FALLBACK_B: the LEMI's measured frame in the controller's (2026-12-14), used until a live reading comes in
local grip_m, grip_gun = nil, nil
local FALLBACK_B = { x = -0.1000, y = 0.7394, z = -0.6643, w = -0.0437 }

local function now() return os.clock() end
local function load_live()
    local ok, t = pcall(json.load_file, LIVE_FILE)
    if ok and type(t) == "table" and type(t.aim) == "table" then live = t end
end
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
    -- 2026-12-25: a thrown bomb's object is gone some frames before re8vr.weapon is: asking it for its name fills the log with errors
    local there = true
    if go then pcall(function() there = go:call("get_Valid") end) end
    return there ~= false and go or nil
end
-- "ri3046_Inventory" -> 3046, the number zones.json keys the gun by
local function gun_number(go)
    local name
    pcall(function() name = go:call("get_Name") end)
    local n = name and tonumber(string.match(name, "ri(%d+)")) or nil
    return n or 0
end
local function aim_for(gun)
    if live and tonumber(live.gun) == gun then return live.aim end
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

-- the gun's place against the hand: hand^-1 * gun (both world), steady while the gun is held
local function read_grip(go)
    local v = rawget(_G, "re8vr")
    local xf = v and v.transform
    if not xf or not go then return nil end
    local hq, gq
    pcall(function() hq = xf:call("getJointByName", "R_Hand"):call("get_Rotation") end)
    pcall(function() gq = go:call("get_Transform"):call("get_Rotation") end)
    if not hq or not gq then return nil end
    return (hq:inverse() * gq):normalized()
end

local function aim_tick(gun, go)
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
    if gun ~= grip_gun then grip_m, grip_gun, applied = nil, gun, nil end
    if not grip_m and gun > 0 then
        grip_m = read_grip(go)
        if grip_m then
            applied = nil
            local b = (base_rot * grip_m):normalized()
            log.info(TAG .. string.format(" weapon %d: its place in the hand read (gun in the controller frame %.4f %.4f %.4f %.4f)", gun, b.x, b.y, b.z, b.w))
        end
    end
    local a = aim_for(gun)
    local pi, ya, ro = tonumber(a.pitch) or 0, tonumber(a.yaw) or 0, tonumber(a.roll) or 0
    local x, u, f = tonumber(a.x) or 0, tonumber(a.y) or 0, tonumber(a.z) or 0
    local key = string.format("%d %.2f %.2f %.2f %.2f %.2f %.2f %s", gun, pi, ya, ro, x, u, f, grip_m and "m" or "-")
    if key == applied then return end
    applied = key
    -- the gun's own axes: x LEFT, y up, z along the barrel. + pitch = muzzle up (about -x), + yaw = left (about +y),
    -- + roll = left (the top goes left: about -z)
    local e = (axis_q(0, 1, 0, ya) * axis_q(1, 0, 0, -pi) * axis_q(0, 0, 1, -ro)):normalized()
    local m = grip_m
    if not m then
        local fb = Quaternion.new(FALLBACK_B.w, FALLBACK_B.x, FALLBACK_B.y, FALLBACK_B.z)
        m = (base_rot:inverse() * fb):normalized()
    end
    set_rot = (base_rot * m * e * m:inverse()):normalized()
    local gun_frame = (set_rot * m):normalized()
    local d = gun_frame * Vector3f.new(-x / 100, u / 100, f / 100)
    set_pos = Vector4f.new(base_pos.x + d.x, base_pos.y + d.y, base_pos.z + d.z, base_pos.w)
    v.right_hand_rotation_offset = set_rot
    v.right_hand_position_offset = set_pos
    log.info(TAG .. string.format(" weapon %d: turned %.1f / %.1f / %.1f deg (pitch up / yaw left / roll left), moved %.1f / %.1f / %.1f cm (right / up / forward), the gun's own axes%s", gun, pi, ya, ro, x, u, f, grip_m and "" or " (the LEMI's measured frame: the hand not read yet)"))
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
    if now() - last_live > LIVE_EVERY_S then last_live = now(); load_live() end
    local go = weapon_go()
    local gun = go and gun_number(go) or 0
    pcall(aim_tick, gun, go)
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
