-- steertest.lua -- rebuild 2 (2026-12-27, RE8-346): runs the SHIPPED lua/visceral_re8_steer.lua's sums outside the game.
--   lua dev-archive/rebuild2/tools/steertest.lua
-- Exit code 1 when a check fails. Every expected value is worked out here another way (angles by atan / acos on the
-- built hand, with a camera turn put in), not by the file under test.
local here = (arg and arg[0] or ""):gsub("\\", "/"):match("^(.*)/[^/]*$") or "."
local M = dofile(here .. "/../lua/visceral_re8_steer.lua")

local checks, fails = 0, 0
local function check(ok, what) checks = checks + 1 if not ok then fails = fails + 1 print("FAIL " .. what) end end
local function axis_q(ax, ay, az, rad) local s = math.sin(rad / 2) return { x = ax * s, y = ay * s, z = az * s, w = math.cos(rad / 2) } end
local function add(a, b) return { x = a.x + b.x, y = a.y + b.y, z = a.z + b.z } end
local function sub(a, b) return { x = a.x - b.x, y = a.y - b.y, z = a.z - b.z } end
local function len(v) return math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z) end
local function ang(a, b) local d = (a.x * b.x + a.y * b.y + a.z * b.z) / (len(a) * len(b)) return math.deg(math.acos(math.max(-1, math.min(1, d)))) end
local function qang(a, b) local d = math.abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) return math.deg(2 * math.acos(math.min(1, d))) end

-- praydog's formula (RE8VR.cpp update_hand_ik), with a camera: the hand's turn and place in the world
local function hand(C, cam, hmd, rc, pc, qoff, poff)
    local rot = M.qnorm(M.qmul(M.qmul(C, rc), qoff))
    local pos = add(add(cam, M.qrot(C, sub(pc, hmd))), M.qrot(M.qmul(C, rc), poff))
    return rot, pos
end

-- one worn-like case: the F2's kept front hold (44 cm ahead of the right hand's target), an odd camera, odd offsets
local C = M.qnorm({ x = 0.1, y = 0.6, z = -0.05, w = 0.78 })
local cam, hmd = { x = 12, y = 1.6, z = -40 }, { x = 0.02, y = 1.65, z = 0.05 }
local rc = M.qnorm({ x = 0.3, y = -0.2, z = 0.15, w = 0.9 })
local pc = { x = 0.2, y = 1.3, z = -0.3 }
local qoff, poff = M.qnorm({ x = -0.05, y = 0.93, z = 0.36, w = 0.02 }), { x = 0.04, y = 0.07, z = 0.02 }
local socket = { x = -0.43777, y = -0.09161, z = 0.09322 }
local loff = { x = -0.025, y = 0.045, z = 0.155 }
local lq = M.qnorm({ x = 0.1, y = 0.2, z = 0.3, w = 0.9 })

local function left_point(lp) return add(lp, M.qrot(lq, loff)) end   -- the tracking space
local function left_world(lp) return add(add(cam, M.qrot(C, sub(lp, hmd))), M.qrot(M.qmul(C, lq), loff)) end

-- 1. the hand exactly where the socket is: no turn
do
    local rt = M.qnorm(M.qmul(rc, qoff))
    local at_socket = sub(add(add(pc, M.qrot(rc, poff)), M.qrot(rt, socket)), M.qrot(lq, loff))   -- the controller place whose hand point is the socket
    local t = M.turn(rc, pc, qoff, poff, left_point(at_socket), socket)
    check(t ~= nil and qang(t, { x = 0, y = 0, z = 0, w = 1 }) < 1e-3, "the left hand on the socket: the gun does not turn")
    -- 2. the left controller 10 cm to the side of it (steerround.py's move): the socket's line then MEETS the hand's line,
    --    in the WORLD, through praydog's own formula with the swapped offset
    for _, d in ipairs({ { x = 0.10, y = 0, z = 0 }, { x = 0, y = 0.10, z = 0 }, { x = -0.07, y = 0.05, z = 0.12 } }) do
        local lp = add(at_socket, d)
        local t2 = M.turn(rc, pc, qoff, poff, left_point(lp), socket)
        check(t2 ~= nil, "a moved hand gives a turn")
        local q2 = M.offset(rc, qoff, t2)
        local rot0, pos0 = hand(C, cam, hmd, rc, pc, qoff, poff)
        local rot, pos = hand(C, cam, hmd, rc, pc, q2, poff)
        check(len(sub(pos, pos0)) < 1e-6, "the right hand's place is untouched (the gun turns about the hand)")
        local line_gun = M.qrot(rot, socket)
        local line_hand = sub(left_world(lp), pos)
        check(ang(line_gun, line_hand) < 0.01, string.format("the socket's line meets the left hand's line in the world (off by %.4f deg)", ang(line_gun, line_hand)))
        -- how far the gun turned = the angle between the old socket line and the hand line (worked out from the geometry)
        local want = ang(M.qrot(rot0, socket), line_hand)
        check(math.abs(qang(rot0, rot) - want) < 0.01, string.format("the gun turned %.2f deg, the angle between the two lines is %.2f", qang(rot0, rot), want))
        check(want > 2 and want < 40, string.format("10 cm or so of hand at 44 cm is a turn of some degrees (%.1f)", want))
        -- no roll invented: the turn's axis is square to both lines
        local tw = M.qmul(M.qmul(C, t2), M.qconj(C))
        local axis = { x = tw.x, y = tw.y, z = tw.z }
        check(math.abs(ang(axis, line_hand) - 90) < 0.05 and math.abs(ang(axis, M.qrot(rot0, socket)) - 90) < 0.05, "the turn's axis is square to both lines: no roll about the barrel")
    end
end

-- 3. a socket too near the right hand (a pistol's support hand, 6 cm) never steers; hands too near each other: nothing
check(M.turn(rc, pc, qoff, poff, { x = 0.5, y = 1.2, z = -0.5 }, { x = 0.02, y = -0.03, z = 0.02 }) == nil, "a 4 cm socket gives no turn (no line to steer by)")
do
    local o = M.qrot(rc, poff)
    check(M.turn(rc, pc, qoff, poff, { x = pc.x + o.x + 0.05, y = pc.y + o.y, z = pc.z + o.z }, socket) == nil, "the left hand 5 cm from the right: no turn worked out (the last one stands)")
end

-- 4. arc: a quarter turn; opposite lines are refused; a line with no length gives nothing
do
    local q = M.arc({ x = 1, y = 0, z = 0 }, { x = 0, y = 0, z = 3 })
    local r = M.qrot(q, { x = 1, y = 0, z = 0 })
    check(math.abs(r.x) < 1e-6 and math.abs(r.z - 1) < 1e-6, "arc takes x onto z")
    check(qang(M.arc({ x = 1, y = 0, z = 0 }, { x = -1, y = 0, z = 0 }), { x = 0, y = 0, z = 0, w = 1 }) < 1e-6, "opposite lines: no turn (the gun is never flipped)")
    check(M.arc({ x = 0, y = 0, z = 0 }, { x = 1, y = 0, z = 0 }) == nil, "a line with no length: nothing")
end

-- 5. the ease: part(q, 0) = no turn, part(q, 1) = q, half way about half the angle; ease is flat at both ends
do
    local q = axis_q(0, 1, 0, math.rad(20))
    check(qang(M.part(q, 0), { x = 0, y = 0, z = 0, w = 1 }) < 1e-3 and qang(M.part(q, 1), q) < 1e-3, "the turn's share: none at 0, all at 1")
    local half = qang(M.part(q, 0.5), { x = 0, y = 0, z = 0, w = 1 })
    check(math.abs(half - 10) < 0.1, string.format("half the share is half the angle (%.2f of 20 deg)", half))
    local nq = { x = -q.x, y = -q.y, z = -q.z, w = -q.w }
    check(qang(M.part(nq, 0.5), M.part(q, 0.5)) < 1e-4, "the same turn written the other way round eases the same (the short way)")
    check(M.ease(0) == 0 and M.ease(1) == 1 and math.abs(M.ease(0.5) - 0.5) < 1e-9 and M.ease(0.1) < 0.1, "the ease starts and ends flat")
end

-- 6. no turn in: the offset as it stood
check(qang(M.offset(rc, qoff, { x = 0, y = 0, z = 0, w = 1 }), qoff) < 1e-4, "no turn: the offset as it stood")

print(string.format("steertest: %d checks, %d failed", checks, fails))
os.exit(fails == 0 and 0 or 1)
