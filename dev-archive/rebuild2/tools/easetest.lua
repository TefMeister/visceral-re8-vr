-- easetest.lua -- rebuild 2 (2026-11-29, RE8-098): runs the SHIPPED lua/visceral_re8_ease.lua, outside the game,
-- against the slide's start as the walk recorder wrote it (dev-archive/recon/2026-11-29-slide-start/).
--
--   lua dev-archive/rebuild2/tools/easetest.lua        from the repo's top folder, or from anywhere (it finds itself)
--
-- The model, and it is a model: the neck behind the eyes, with the ease, = what was recorded (the loader's zero
-- from the first picture of the scene) + the share of the body's place still standing x what the snap took away
-- (the distance right before, less the first pictures after). Level only, one run, the body's own motion taken as
-- unchanged by where it stands. It says how LONG the ease has to be; how it looks is the headset's.
-- Exit code 1 when a check fails.

local here = (arg and arg[0] or ""):gsub("\\", "/"):match("^(.*)/[^/]*$") or "."
local E = dofile(here .. "/../lua/visceral_re8_ease.lua")

local rows = {}
for line in io.lines(here .. "/../../recon/2026-11-29-slide-start/slide-start.csv") do
    local t, dt, flags, neck = line:match("^([%d%.]+),([%d%.]+),(%d+),(-?[%d%.]+)")
    if t then rows[#rows + 1] = { t = tonumber(t) / 1000.0, flags = tonumber(flags), neck = tonumber(neck) * 100.0 } end
end
assert(#rows > 400, "the recorded slide is missing")

-- the scene's first picture: the one the neck drops on (the flag column is written one picture late)
local first
for i = 2, #rows do
    if rows[i - 1].neck - rows[i].neck > 8.0 then first = i break end
end
assert(first, "no drop found in the recording")
-- what the snap takes: the drop on that ONE picture (the hip moves 16 cm in the player's space on the same picture
-- and then stays: that is the body's place going). The second drop two pictures later (7.5 cm) is not the body:
-- the hip does not move there; it is the view (the loader's 8 cm camera offset leaves with the camera's type).
local before, after = rows[first - 1].neck, rows[first].neck
local taken = before - after

local failed = 0
local function check(what, ok, got)
    print((ok and "ok    " or "FAIL  ") .. what .. (got and ("  [" .. got .. "]") or ""))
    if not ok then failed = failed + 1 end
end

-- the slide's start replayed with one hold and one ease length; gives the nearest the neck comes and the biggest
-- one-picture move
local function replay(hold_s, start_s)
    E.reset()
    E.hold_s, E.start_s = hold_s, start_s
    local nearest, step, last = 1e9, 0.0, nil
    local low, high = 1.0, 0.0
    for i = first - 15, first + 110 do
        local share = E.step(i >= first, rows[i].t)
        low, high = math.min(low, share), math.max(high, share)
        local neck = rows[i].neck + (i >= first and share * taken or 0.0)
        if i >= first then
            nearest = math.min(nearest, neck)
            if last then step = math.max(step, math.abs(neck - last)) end
        end
        last = neck
    end
    return nearest, step, low, high
end

print(string.format("the recording: %.1f cm behind the eyes before, %.1f cm on the scene's first picture: the body's place going takes %.1f cm", before, after, taken))
local hop = rows[first + 1].neck - rows[first + 2].neck      -- the view's own hop, two pictures in (the camera glide's)
print(string.format("               two pictures later the view hops %.1f cm (not the body: the hip stays)", hop))

local n0, s0 = replay(0.0, 0.0)
check("hold 0, ease 0 = the snap as recorded: the neck in front of the eyes", n0 < 0.0, string.format("nearest %.1f cm, biggest one-picture move %.1f cm", n0, s0))
local n3 = replay(0.0, 0.3)
check("no hold, ease 0.3 s (the first thought): the body still ends up under the eyes", n3 < 3.0, string.format("nearest %.1f cm", n3))
local n12 = replay(0.0, 1.2)
check("no hold, ease 1.2 s: still within 10 cm, so an ease alone is not it", n12 < 10.0, string.format("nearest %.1f cm", n12))
local nb, sb, low, high = replay(0.35, 0.5)
check("hold 0.35 s, ease 0.5 s (the built-in numbers): the neck never nearer than 10 cm", nb >= 10.0, string.format("nearest %.1f cm", nb))
check("the built-in numbers: no one-picture move bigger than the view's own hop", sb <= hop + 0.5, string.format("%.1f cm against the hop's %.1f cm", sb, hop))
check("the built-in numbers: the share stays between 0 and 1 and ends at 0", low == 0.0 and high <= 1.0, string.format("%.3f to %.3f", low, high))
for _, p in ipairs({ { 0.2, 0.5 }, { 0.3, 0.4 }, { 0.35, 0.3 }, { 0.35, 0.8 }, { 0.5, 0.5 } }) do
    local n, st = replay(p[1], p[2])
    print(string.format("      hold %.2f s, ease %.1f s: nearest %.1f cm, biggest one-picture move %.1f cm", p[1], p[2], n, st))
end

-- the way back: play again after the scene, the share grows to 1 and never goes down
E.reset()
E.hold_s, E.start_s, E.back_s = 0.35, 0.5, 0.3
local t = 0.0
for _ = 1, 30 do t = t + 0.014 E.step(false, t) end
for _ = 1, 200 do t = t + 0.014 E.step(true, t) end
local share, up, prev, pictures = 0.0, true, 0.0, 0
repeat
    t = t + 0.014
    share = E.step(false, t)
    if share < prev then up = false end
    prev, pictures = share, pictures + 1
until share >= 1.0 or pictures > 500
check("the way back: up to all of it in about 0.3 s, never down", up and pictures >= 20 and pictures <= 24, pictures .. " pictures")

-- a scene with nothing placed right before it (a load): no ease, the loader's zero at once
E.reset()
local first_share = E.step(true, 100.0)
check("a scene with no play before it: nothing is held or eased", first_share == 0.0, tostring(first_share))
E.reset()
t = 0.0
for _ = 1, 30 do t = t + 0.014 E.step(false, t) end
local late = E.step(true, t + 2.0)
check("a scene two seconds after the last placing: nothing is held or eased", late == 0.0, tostring(late))
-- a scene cut short: play comes back half way through the ease, the share turns round without a jump
E.reset()
E.hold_s, E.start_s, E.back_s = 0.35, 0.5, 0.3
t = 0.0
for _ = 1, 30 do t = t + 0.014 E.step(false, t) end
local a
for _ = 1, 45 do t = t + 0.014 a = E.step(true, t) end
t = t + 0.014
local b = E.step(false, t)
check("a scene cut short: half way, and no jump when it turns round", a > 0.2 and a < 0.8 and math.abs(b - a) < 0.12 and b > a, string.format("%.3f -> %.3f", a, b))
-- a scene shorter than the hold (a blink of an event): the place never moves
E.reset()
t = 0.0
for _ = 1, 30 do t = t + 0.014 E.step(false, t) end
local least = 1.0
for _ = 1, 15 do t = t + 0.014 least = math.min(least, (E.step(true, t))) end
check("a scene shorter than the hold: the body's place never moves", least == 1.0, tostring(least))
-- all lengths 0: the snap both ways, as before this file
E.reset()
E.hold_s, E.start_s, E.back_s = 0.0, 0.0, 0.0
t = 0.0
for _ = 1, 5 do t = t + 0.014 E.step(false, t) end
t = t + 0.014
local off_in = E.step(true, t)
t = t + 0.014
local off_out = E.step(false, t)
check("all lengths 0: off, the snap as before", off_in == 0.0 and off_out == 1.0, off_in .. " / " .. off_out)

print(failed == 0 and "EASE TEST: all passed" or ("EASE TEST: " .. failed .. " FAILED"))
os.exit(failed == 0 and 0 or 1)
