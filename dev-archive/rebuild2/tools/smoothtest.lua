-- smoothtest.lua -- rebuild 2 (2026-12-26, RE8-227): runs the SHIPPED lua/visceral_re8_smooth.lua's sums outside the game.
--   lua dev-archive/rebuild2/tools/smoothtest.lua
-- Exit code 1 when a check fails. Every expected value is worked out here another way, not by the file under test.
local here = (arg and arg[0] or ""):gsub("\\", "/"):match("^(.*)/[^/]*$") or "."
local M = dofile(here .. "/../lua/visceral_re8_smooth.lua")

local checks, fails = 0, 0
local function check(ok, what) checks = checks + 1 if not ok then fails = fails + 1 print("FAIL " .. what) end end
local function axis_q(ax, ay, az, rad) local s = math.sin(rad / 2) return { x = ax * s, y = ay * s, z = az * s, w = math.cos(rad / 2) } end
local dt = 1.0 / 90.0

-- 1. a hand held still with a tremor (2 mm and 0.5 degrees at 9 Hz, the robot's wobble): strength 4 takes most of it out
local function tremor(strength)
    local s = M.new()
    local raw, smooth, last_raw, last_s = 0, 0, nil, nil
    for i = 0, 900 do
        local t = i * dt
        local w = math.sin(2 * math.pi * 9 * t)
        local p = { x = 0.2 + 0.002 * w, y = 1.4, z = -0.4 }
        local q = axis_q(0, 1, 0, math.rad(0.5) * w)
        local sp, sq = M.step(s, p, q, strength, dt)
        if i > 300 then raw, smooth = raw + M.qangle(last_raw, q), smooth + M.qangle(last_s, sq) end
        last_raw, last_s = q, sq
    end
    return smooth / raw
end
local k0, k4, k10 = tremor(0), tremor(4), tremor(10)
check(k4 < 0.45, string.format("strength 4 leaves under 45 %% of a 9 Hz tremor (it leaves %.0f %%)", k4 * 100))
check(k0 > k4 and k4 > k10, string.format("more strength = less shake: %.2f, %.2f, %.2f at 0, 4, 10 (b178's first build: all alike)", k0, k4, k10))
check(k0 > 0.5, "strength 0 follows the controller closely")

-- 2. a fast move is followed: 30 cm in 0.1 s, then still: within 0.2 s of the stop the smoothed hand is within 1.5 cm
do
    local s = M.new()
    local q = { x = 0, y = 0, z = 0, w = 1 }
    for i = 0, 90 do M.step(s, { x = 0, y = 1.4, z = 0 }, q, 4, dt) end
    local sp
    for i = 1, 9 do sp = M.step(s, { x = 0.3 * i / 9, y = 1.4, z = 0 }, q, 4, dt) end
    for i = 1, 18 do sp = M.step(s, { x = 0.3, y = 1.4, z = 0 }, q, 4, dt) end
    check(math.abs(sp.x - 0.3) < 0.015, string.format("a 30 cm flick: 0.2 s after it stops the hand is %.1f cm short (under 1.5)", (0.3 - sp.x) * 100))
    for i = 1, 90 do sp = M.step(s, { x = 0.3, y = 1.4, z = 0 }, q, 4, dt) end
    check(math.abs(sp.x - 0.3) < 0.001, "... and it settles on the controller, no offset left behind")
end

-- 3. a jump (a recentre, tracking lost) snaps, it does not glide
do
    local s = M.new()
    local q = { x = 0, y = 0, z = 0, w = 1 }
    for i = 0, 30 do M.step(s, { x = 0, y = 1.4, z = 0 }, q, 10, dt) end
    local sp = M.step(s, { x = 1.0, y = 1.4, z = 0 }, q, 10, dt)
    check(sp.x == 1.0, "a metre in one frame: taken as it is")
    local _, sq = M.step(s, { x = 1.0, y = 1.4, z = 0 }, axis_q(0, 1, 0, 2.0), 10, dt)
    check(M.qangle(sq, axis_q(0, 1, 0, 2.0)) < 1e-4, "a turn of 2 rad in one frame: taken as it is")
end

-- 4. not-a-number in: the raw value out, and the filter starts again (never a wild hand)
do
    local s = M.new()
    local q = { x = 0, y = 0, z = 0, w = 1 }
    M.step(s, { x = 0, y = 1, z = 0 }, q, 4, dt)
    local nan = 0 / 0
    M.step(s, { x = nan, y = 1, z = 0 }, q, 4, dt)
    check(s.have == false, "a place that is not a number: the filter forgets")
    local sp = M.step(s, { x = 0.5, y = 1, z = 0 }, q, 4, dt)
    check(sp.x == 0.5, "... and starts again on the next good value")
end

-- 5. THE OFFSETS: praydog's formula with the live controller and OUR offsets = the same formula with the smoothed
--    controller and the offsets as they stood. Checked on the hand it builds, for several turns and places.
do
    local worst_q, worst_p = 0, 0
    for n = 1, 40 do
        local rc = M.qnorm({ x = math.sin(n), y = math.cos(n * 1.3), z = math.sin(n * 0.7), w = 0.5 + math.cos(n) })
        local rs = M.qnorm({ x = math.sin(n + 0.1), y = math.cos(n * 1.3 + 0.05), z = math.sin(n * 0.7), w = 0.5 + math.cos(n) })
        local pc = { x = 0.1 * n, y = 1.2, z = -0.3 }
        local ps = { x = 0.1 * n + 0.004, y = 1.203, z = -0.298 }
        local qoff = M.qnorm({ x = 0.3, y = -0.2, z = 0.1, w = 0.9 })
        local poff = { x = 0.025, y = 0.045, z = 0.155 }
        local q2, p2 = M.offsets(rc, pc, rs, ps, qoff, poff)
        -- the hand (camera turn left out: it multiplies both sides alike): rot = R * Qoff, pos = P + R * Poff
        local got_q, want_q = M.qmul(rc, q2), M.qmul(rs, qoff)
        local a, b = M.qrot(rc, p2), M.qrot(rs, poff)
        local got_p = { x = pc.x + a.x, y = pc.y + a.y, z = pc.z + a.z }
        local want_p = { x = ps.x + b.x, y = ps.y + b.y, z = ps.z + b.z }
        worst_q = math.max(worst_q, M.qangle(got_q, want_q))
        worst_p = math.max(worst_p, math.sqrt((got_p.x - want_p.x) ^ 2 + (got_p.y - want_p.y) ^ 2 + (got_p.z - want_p.z) ^ 2))
    end
    check(worst_q < 1e-5 and worst_p < 1e-6, string.format("the swapped offsets give the smoothed controller's hand (worst %.2g rad, %.2g m over 40 cases)", worst_q, worst_p))
    -- and with nothing smoothed (rs = rc, ps = pc) the offsets come back unchanged
    local rc = M.qnorm({ x = 0.2, y = 0.4, z = -0.1, w = 0.8 })
    local qoff, poff = M.qnorm({ x = 0.3, y = -0.2, z = 0.1, w = 0.9 }), { x = 0.025, y = 0.045, z = 0.155 }
    local q2, p2 = M.offsets(rc, { x = 1, y = 2, z = 3 }, rc, { x = 1, y = 2, z = 3 }, qoff, poff)
    check(M.qangle(q2, qoff) < 1e-5 and math.abs(p2.x - poff.x) + math.abs(p2.y - poff.y) + math.abs(p2.z - poff.z) < 1e-6, "nothing to smooth: the offsets as they stood")
end

-- 6. the still cut-off is b178's: strength 4 = 12 * 0.65^4 = 2.14 Hz
check(math.abs(M.CUTOFF_TOP_HZ * M.CUTOFF_STEP ^ 4 - 2.142) < 0.001, "strength 4 cuts off at 2.1 Hz when still, as Tefa wore it")

-- 7. THE GAME'S HALF, both hands (2026-12-29, RE8-359), with stand-ins for the loader's objects: which hand is swapped when, and that
--    every offset is back after the solve
do
    local on_frame
    local function vec(x, y, z, w) return { x = x, y = y, z = z, w = w } end
    local at = { { x = -0.2, y = 1.2, z = -0.4 }, { x = 0.2, y = 1.2, z = -0.4 } }   -- the controllers: left, right
    rawset(_G, "sdk", {})
    rawset(_G, "re", { on_frame = function(f) on_frame = f end })
    rawset(_G, "log", { info = function() end })
    rawset(_G, "Quaternion", { new = function(w, x, y, z) return vec(x, y, z, w) end })
    rawset(_G, "Vector4f", { new = vec })
    rawset(_G, "vrmod", { get_controllers = function() return { 1, 2 } end, get_position = function(_, i) return at[i] end,
                          get_rotation = function() return { to_quat = function() return vec(0, 0, 0, 1) end } end })
    local base = { right_hand_rotation_offset = vec(0, 0, 0, 1), right_hand_position_offset = vec(0.01, 0.02, 0.03, 0),
                   left_hand_rotation_offset = vec(0, 0, 0, 1), left_hand_position_offset = vec(-0.01, 0.02, 0.03, 0) }
    local v = {}
    for k, q in pairs(base) do v[k] = q end
    rawset(_G, "re8vr", v)
    local G = dofile(here .. "/../lua/visceral_re8_smooth.lua")
    -- the controllers jump 1 cm to the side after a while: a smoothed hand's offset leans back against the jump, a raw one's stays
    local function run(r, l, steer)
        rawset(_G, "__visceral_smooth_r", r) rawset(_G, "__visceral_smooth_free_l", l) rawset(_G, "__visceral_steer", { on = steer == true })
        at[1].x, at[2].x = -0.2, 0.2
        for _ = 1, 5 do on_frame() G.before() G.after() end
        at[1].x, at[2].x = -0.19, 0.21
        on_frame() G.before()
        local right, left = v.right_hand_position_offset.x - 0.01, v.left_hand_position_offset.x + 0.01
        G.after()
        local back = true
        for k, q in pairs(base) do back = back and v[k].x == q.x and v[k].y == q.y and v[k].z == q.z and v[k].w == q.w end
        G.before() G.after()                        -- a second solve in the same frame
        return right < -0.001, left < -0.001, back
    end
    local function same(what, want_r, want_l, ...) local r, l, back = run(...) check(r == want_r and l == want_l, what) check(back, what .. ": both hands' offsets are back after the solve") end
    same("nothing on: both raw", false, false, 0, 0)
    same("the right hand alone", true, false, 6, 0)
    same("the free left hand alone", false, true, 0, 6)
    same("bare hands: both", true, true, 6, 6)
    same("the left hand steers a long gun: its offset is left alone", true, false, 6, 6, true)
    same("off again: both raw", false, false, 0, 0)
end

print(string.format("smoothtest: %d checks, %d failed", checks, fails))
os.exit(fails == 0 and 0 or 1)
