-- throwtest.lua -- rebuild 2 (2026-12-25, RE8-262): runs the SHIPPED lua/visceral_re8_throw.lua outside the game: who throws a bomb.
--   lua dev-archive/rebuild2/tools/throwtest.lua        from anywhere (it finds itself). Exit code 1 when a check fails.

local here = (arg and arg[0] or ""):gsub("\\", "/"):match("^(.*)/[^/]*$") or "."
local T = dofile(here .. "/../lua/visceral_re8_throw.lua")

local bad, n, now = 0, 0, 100.0
local FRAME = 1.0 / 72.0
local function check(ok, what)
    n = n + 1
    if not ok then bad = bad + 1; print("FAILED: " .. what) end
end
-- one frame as re8_vr.lua runs it: the pad first, then the throwable's own update (which only runs while it is in the hand)
local function frame(bomb, rt, closed)
    now = now + FRAME
    local wound = T.step(bomb, rt, closed or false, now)
    return wound, bomb ~= nil and not closed and T.take(bomb, now)
end
local function frames(count, bomb, rt, closed)
    local wound, thrown = false, 0
    for _ = 1, count do
        local w, t = frame(bomb, rt, closed)
        wound = w
        if t then thrown = thrown + 1 end
    end
    return wound, thrown
end
local function fresh() frames(5, nil, false) end

-- held and let go: wound up all the time it is held, thrown once, on the frame of letting go
fresh(); frames(10, 7, false)
local w, t = frames(20, 7, true); check(w and t == 0, "held: wound up, not thrown")
w, t = frame(7, false); check(not w and t, "let go: thrown on that very frame")
w, t = frames(50, 7, false); check(t == 0, "thrown once, not again")
-- the next one of the same stack: a new press
w, t = frames(10, 7, true); check(w, "the next press winds up again")
w, t = frame(7, false); check(t, "and throws again")
-- nothing pressed: nothing thrown (the grip is not even asked)
fresh(); w, t = frames(200, 7, false); check(not w and t == 0, "nothing pressed, nothing thrown")
-- the trigger still down from the gun before: not a throw
fresh(); frames(10, nil, true); w, t = frames(10, 7, true); check(not w and t == 0, "a trigger held from before does not wind up")
w, t = frames(10, 7, false); check(t == 0, "and letting it go throws nothing")
w = frames(5, 7, true); w, t = frame(7, false); check(t, "the next real press throws")
-- one throwable swapped for another with the trigger down
fresh(); frames(5, 7, false); frames(5, 7, true); w, t = frames(5, 9, true); check(not w and t == 0, "another throwable: a new press is needed")
w, t = frames(5, 9, false); check(t == 0, "and its release throws nothing")
-- a screen opened while it was held, the trigger let go behind it
fresh(); frames(5, 7, false); frames(5, 7, true); frames(5, 7, true, true); frames(5, 7, false, true)
w, t = frames(20, 7, false); check(t == 0, "let go behind a screen: not thrown when the screen closes")
-- the screen opened and closed with the trigger down all the time
fresh(); frames(5, 7, false); frames(5, 7, true); frames(5, 7, true, true); w, t = frames(5, 7, true); check(not w, "still down after the screen: not wound up")
w, t = frames(5, 7, false); check(t == 0, "and not thrown")
-- put away while held, drawn again
fresh(); frames(5, 7, false); frames(5, 7, true); frames(5, nil, true); frames(5, nil, false); w, t = frames(20, 7, false); check(t == 0, "put away while held: the redraw throws nothing")
-- a release nobody took (the throwable's update did not run) goes stale
fresh(); frames(5, 7, false); frames(5, 7, true); T.step(7, false, false, now); now = now + 1.0
check(not T.take(7, now), "a release a second old is dropped")

print(string.format("throwtest: %d checks, %d failed", n, bad))
os.exit(bad == 0 and 0 or 1)
