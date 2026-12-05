-- visceral_re8_origin.lua -- rebuild 2 (2026-11-26): the standing height right from the start (design item 11).
--
-- Tefa (2026-11-26, the bare base): "ethan's hands now sit lower than they should be, that got fixed in our old
-- build, with the menus that start too low and need a meta button recenter".
--
-- Why it happens (read from REFramework's src/mods/VR.cpp and measured on b178, 2026-10-25): REFramework takes the
-- headset's position at launch as the standing origin. With the headset on a desk or a sitting head at launch,
-- everything sits low. The headset's own recenter lifts the picture but REFramework keeps its old origin, so the
-- body and the hands then disagree with the view. REFramework's "Set Standing Origin" does
-- set_standing_origin(get_position(0)); this does the same by itself.
--
-- Written fresh for rebuild 2 with the b178 file (dev-archive/native/lua/visceral_re8_origin.lua) as the reference:
-- the three moments are the same, the menu and the options-window parts are not carried over yet.
--   1. the first frame the headset is active with the controllers in use (title screens included);
--   2. the headset's position jumping JUMP_M in one frame (a system recenter: a head never does that);
--   3. once per player object, SETTLE_S after gameplay starts with the headset worn (it has moved in the last 2 s).
--
-- Rule set (design 2026-11-25d section 5): no joint, no object, no request, no hook. It calls REFramework's own VR
-- functions only. Stays Lua: the calls it needs are on REFramework's Lua "vrmod", not in the plugin API.

local TAG = "[visceral-re8-origin]"
local SETTLE_S = 3.0          -- seconds of worn gameplay before the per-load set
local WORN_MOVE_M = 0.02      -- the headset moved this much: a head wears it
local WORN_WINDOW_S = 2.0     -- ... within this long
local JUMP_M = 0.25           -- one-frame jump that can only be a system recenter

if reframework:get_game_name() ~= "re8" then return end

local function safe(f, ...)
    local ok, v = pcall(f, ...)
    if ok then return v end
    return nil
end

-- 2026-11-30 (b195): the per-load set never LOWERS the standing height. Tefa, after the slide on b194: "ethan seems
-- to be above ground just a little when walking and only very slightly when still". The log: the per-load set after
-- the slide (a new player object) took the headset 16 cm lower than the set before it (-0.16 against -0.01: the
-- head bent or crouched right after the slide), and from then on the walk file has the feet and the hip 12 to 15 cm
-- higher than before it and than on b193 [measured 2026-11-30, n=1 run]. So a per-load set keeps the old height when
-- the head is more than LOWER_OK_M below it (a crouch); it may raise it (sat down at launch, stood up later). The
-- first set and a system recenter (the jump) take the height as it is: the room's frame has changed then.
local LOWER_OK_M = 0.05
local set_y = nil               -- the height of the last set, in the headset's own frame

local function set_now(why, keep_height)
    local p = safe(function() return vrmod:get_position(0) end)
    if p == nil then
        log.info(TAG .. " NOT set (" .. why .. "): the headset's position could not be read")
        return
    end
    if keep_height and set_y ~= nil and p.y < set_y - LOWER_OK_M then
        local low = (set_y - p.y) * 100.0
        local ok = pcall(function() p.y = set_y end)
        log.info(string.format("%s %s: the head is %.0f cm below the standing height (a crouch?): %s", TAG, why, low,
            ok and "the height is kept, only the place is set" or "the height could not be kept"))
    end
    set_y = p.y
    local ok = pcall(function() vrmod:set_standing_origin(p) end)
    if not ok then
        log.info(TAG .. " NOT set (" .. why .. "): set_standing_origin failed")
        return
    end
    pcall(function() vrmod:recenter_view() end)
    log.info(string.format("%s set (%s): headset at %.2f %.2f %.2f; view recentered", TAG, why, p.x, p.y, p.z))
end

local first_done = false
local prev_pos = nil
local done_for = nil            -- the player object the per-load set was made for
local last_pos, last_move = nil, nil
local since = nil

re.on_frame(function()
    if not safe(function() return vrmod:is_hmd_active() end) then since = nil return end
    local pos = safe(function() return vrmod:get_position(0) end)
    if pos == nil then return end
    local using = safe(function() return vrmod:is_using_controllers() end)

    -- 2026-12-05 (RE8-107, native/src/puppet.h): THE FLY SWITCH. The desktop app flies the simulator's head as a
    -- camera: a flying head is no recenter and no "headset worn", so nothing is set while it flies (first seen the
    -- same day: a 50 cm flight was taken for a system recenter and the view snapped back).
    local vb = rawget(_G, "__visceral_re8_bridge")
    if vb ~= nil and vb.fly ~= nil and safe(vb.fly) == true then prev_pos = pos last_pos = pos since = nil return end

    if prev_pos ~= nil then
        local jump = (pos - prev_pos):length()
        if jump > JUMP_M then set_now(string.format("the headset jumped %.2f m in one frame", jump)) end
    end
    prev_pos = pos

    if not first_done and using then
        first_done = true
        set_now("the headset first active")
    end

    local player = re8vr and re8vr.player
    if player == nil or not using or re8vr.can_use_hands ~= true then since = nil return end
    if done_for == player then return end

    local now = os.clock()
    if last_pos == nil or (pos - last_pos):length() > WORN_MOVE_M then last_pos = pos; last_move = now end
    if last_move == nil or now - last_move > WORN_WINDOW_S then since = nil return end
    since = since or now
    if now - since < SETTLE_S then return end
    done_for = player
    set_now("gameplay started, headset worn", true)
end)

log.info(TAG .. " loaded")
