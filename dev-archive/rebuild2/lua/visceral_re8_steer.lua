-- visceral_re8_steer.lua -- rebuild 2 (2026-12-27, RE8-346): THE LEFT HAND STEERS EVERY LONG GUN.
--
-- Tefa, 2026-12-27: "by default the long guns are steered with the left hand when hand is docked on the front of the weapon,
-- so something has maybe broken it? but anyway, left hand must steer all long weapons."
-- What was there before: praydog's own two-handed dock (RE8VR.cpp update_hand_ik: the right hand is turned so that the
-- animation's grip line meets the real hand line) is switched off by the plugin while a gun is in hand (nodock.h, so our grip
-- zones place the left hand), and b178's replacement (re8_vrz_begone_grip.lua, design item 30) was never moved over. Measured
-- on b322: 10 cm of left hand, 0.07 deg of gun (tools/sim/steerround.py).
--
-- WHO DECIDES: the plugin (native/src/steer.h). Through the bridge it hands over "on" and the SOCKET: where the docked left
-- hand's target sits in the right hand target's frame (leftgrip's hold, as glided and as carried by a pump). On only for a
-- LONG gun with the left hand docked on its FRONT or its seated MAGAZINE (LG held; Tefa 2026-12-27: "left hand on the long
-- weapon mag must still steer the weapon ... only taking the mag out makes the right hand steer the gun"); never a pistol, never while the app's puppet has a hand, the
-- right hand works the bolt, or the game's own reload plays.
--
-- HOW: the turn is the shortest one that takes the socket's line (right hand -> socket) onto the real line (right hand ->
-- left controller's hand point): no roll invented, the right wrist keeps its roll (b178's sum, worn from 2026-09-21).
-- Everything is worked out in the TRACKING space, so no camera is needed: praydog builds the hand as
--      rot = C * Rc * Qoff          pos = cam + C * (Pc - Phmd) + C * Rc * Poff
-- and a turn T in the tracking space is C * T * C^-1 in the world, so the hand turned by it is C * T * Rc * Qoff: the
-- offset for this one solve is     Qoff' = Rc^-1 * T * Rc * Qoff     (the place is untouched: the gun turns about the hand).
-- As the smoothing does (visceral_re8_smooth.lua), the offset is swapped right before praydog's solve and put back right
-- after it; the smoothing's swap is laid on first and ours over it, so the right hand's number steadies the pivot and
-- THE LEFT HAND'S NUMBER (smooth.txt "left", RE8-344) steadies the left controller the gun is pointed at.
-- The turn grows in and fades out over EASE_S, so the gun swings to the hand and back, it never jumps (Tefa 2026-10-25:
-- "the weapon teleports to the left hand").
--
-- The sums (M.arc, M.turn, M.offset, M.part) touch nothing of the game: tools/steertest.lua runs THIS file with no game.
-- Switch "steer" in off.txt (the plugin then never says on). [the sums tested with no game 2026-12-27]

local M = {}

M.EASE_S = 0.15          -- the turn grows in / fades out over this (b178's STEER_EASE_S)
M.MIN_SOCKET_M = 0.05    -- a socket nearer the right hand than this gives no line to steer by (a pistol is never steered: the plugin)
M.MIN_HANDS_M = 0.12     -- the real hands nearer than this: the line between them means nothing, the last turn stands

local function qmul(a, b)
    return { x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
             z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z }
end
local function qconj(q) return { x = -q.x, y = -q.y, z = -q.z, w = q.w } end
local function qnorm(q)
    local n = math.sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w)
    if n < 1e-9 then return { x = 0, y = 0, z = 0, w = 1 } end
    return { x = q.x / n, y = q.y / n, z = q.z / n, w = q.w / n }
end
local function qrot(q, v)
    local tx, ty, tz = 2 * (q.y * v.z - q.z * v.y), 2 * (q.z * v.x - q.x * v.z), 2 * (q.x * v.y - q.y * v.x)
    return { x = v.x + q.w * tx + (q.y * tz - q.z * ty), y = v.y + q.w * ty + (q.z * tx - q.x * tz), z = v.z + q.w * tz + (q.x * ty - q.y * tx) }
end
local function len(v) return math.sqrt(v.x * v.x + v.y * v.y + v.z * v.z) end
local function finite(...)
    for _, v in ipairs({ ... }) do if v ~= v or v == math.huge or v == -math.huge then return false end end
    return true
end
M.qmul, M.qconj, M.qnorm, M.qrot = qmul, qconj, qnorm, qrot

-- the shortest turn taking direction a onto direction b (any lengths); nil when one has no length; opposite: no turn
-- (refused rather than flipping the gun)
function M.arc(a, b)
    local la, lb = len(a), len(b)
    if la < 1e-6 or lb < 1e-6 then return nil end
    local ax, ay, az, bx, by, bz = a.x / la, a.y / la, a.z / la, b.x / lb, b.y / lb, b.z / lb
    local d = ax * bx + ay * by + az * bz
    if d < -0.9999 then return { x = 0, y = 0, z = 0, w = 1 } end
    return qnorm({ x = ay * bz - az * by, y = az * bx - ax * bz, z = ax * by - ay * bx, w = 1 + d })
end

-- the turn (tracking space) that points the gun at the left hand. rc, pc: the right controller's turn and place; qoff,
-- poff: the right hand's offsets as they stand; lp: the left hand's point (its controller's place plus its turned
-- offset); socket: the docked left hand's target in the right hand target's frame. nil = nothing to steer by.
function M.turn(rc, pc, qoff, poff, lp, socket)
    if len(socket) < M.MIN_SOCKET_M then return nil end
    local rt = qnorm(qmul(rc, qoff))
    local o = qrot(rc, poff)
    local hand = { x = lp.x - (pc.x + o.x), y = lp.y - (pc.y + o.y), z = lp.z - (pc.z + o.z) }
    if len(hand) < M.MIN_HANDS_M then return nil end
    local t = M.arc(qrot(rt, socket), hand)
    if t == nil or not finite(t.x, t.y, t.z, t.w) then return nil end
    return t
end

-- k of the way (0..1) from no turn to q, the short way round (a normalised lerp: plenty over EASE_S)
function M.part(q, k)
    if k >= 1 then return q end
    if k <= 0 then return { x = 0, y = 0, z = 0, w = 1 } end
    local w, x, y, z = q.w, q.x, q.y, q.z
    if w < 0 then w, x, y, z = -w, -x, -y, -z end
    return qnorm({ x = x * k, y = y * k, z = z * k, w = 1 + (w - 1) * k })
end
function M.ease(t) if t <= 0 then return 0 elseif t >= 1 then return 1 end return t * t * (3 - 2 * t) end

-- the right hand's turn offset that makes praydog's formula give the hand turned by t
function M.offset(rc, qoff, t)
    rc = qnorm(rc)
    return qnorm(qmul(qmul(qmul(qconj(rc), t), rc), qoff))
end

-- ---- the game's half: nothing below runs outside the game ---------------------------------------------------------------
if rawget(_G, "sdk") == nil or rawget(_G, "re") == nil then return M end

local frame, stepped_frame, last_clock = 0, -1, nil
local weight = 0.0               -- 0..1: how much of the turn is laid on (grows while on, fades when off)
local turn = nil                 -- the last turn worked out (kept through the fade-out)
local left_state = nil           -- the left controller's filter (the smoothing file's One Euro), made on first use
local held = nil                 -- the turn offset as it stood before this solve (put back right after it)
local told, fails = nil, 0
local worst_deg, report_at = 0.0, 0.0

re.on_frame(function() frame = frame + 1 end)

local function deg_of(q) local w = math.abs(q.w) if w > 1 then w = 1 end return math.deg(2 * math.acos(w)) end

-- right before a hand solve (re8_vr.lua update_hand_ik), AFTER the smoothing's own swap
function M.before()
    held = nil
    local st = rawget(_G, "__visceral_steer")
    local on = type(st) == "table" and st.on == true and fails < 3
    if not on and weight <= 0 then
        if told ~= false then told = false log.info("[visceral_re8] steer: off (no long gun held at its front by the left hand)") end
        turn, left_state = nil, nil
        return
    end
    local ok, err = pcall(function()
        local v = rawget(_G, "re8vr")
        local vrmod = rawget(_G, "vrmod")
        if v == nil or vrmod == nil then return end
        local list = vrmod:get_controllers()
        if list == nil or list[1] == nil or list[2] == nil then return end
        local q0, p0, lo = v.right_hand_rotation_offset, v.right_hand_position_offset, v.left_hand_position_offset
        if q0 == nil or p0 == nil or lo == nil then return end
        local cp, cq = vrmod:get_position(list[2]), vrmod:get_rotation(list[2]):to_quat()
        local pc, rc = { x = cp.x, y = cp.y, z = cp.z }, qnorm({ x = cq.x, y = cq.y, z = cq.z, w = cq.w })
        local qoff = { x = q0.x, y = q0.y, z = q0.z, w = q0.w }
        if stepped_frame ~= frame then   -- once a frame: the weight, the left controller's filter, the turn
            stepped_frame = frame
            local now = os.clock()
            local dt = last_clock and (now - last_clock) or (1.0 / 90.0)
            last_clock = now
            if dt > 0.1 then dt = 0.1 end
            weight = weight + (on and dt or -dt) / M.EASE_S
            if weight > 1 then weight = 1 elseif weight < 0 then weight = 0 end
            if on then
                local lcp, lcq = vrmod:get_position(list[1]), vrmod:get_rotation(list[1]):to_quat()
                local lp, lq = { x = lcp.x, y = lcp.y, z = lcp.z }, qnorm({ x = lcq.x, y = lcq.y, z = lcq.z, w = lcq.w })
                if not (lp.x == 0 and lp.y == 0 and lp.z == 0) and not (pc.x == 0 and pc.y == 0 and pc.z == 0) then   -- asleep: the last turn stands
                    local sm, strength = rawget(_G, "__visceral_re8_smooth"), rawget(_G, "__visceral_smooth_l")
                    if sm ~= nil and type(strength) == "number" and strength > 0 then   -- smooth.txt "left" (RE8-344)
                        if left_state == nil then left_state = sm.new() end
                        local fp, fq = sm.step(left_state, lp, lq, strength > 10 and 10 or strength, dt)
                        lp, lq = { x = fp.x, y = fp.y, z = fp.z }, fq
                    else
                        left_state = nil
                    end
                    local o = qrot(lq, { x = lo.x, y = lo.y, z = lo.z })
                    local t = M.turn(rc, pc, qoff, { x = p0.x, y = p0.y, z = p0.z }, { x = lp.x + o.x, y = lp.y + o.y, z = lp.z + o.z }, st)
                    if t ~= nil then turn = t end
                end
            end
            if turn ~= nil then
                local d = deg_of(turn)
                if d > worst_deg then worst_deg = d end
                if now - report_at > 10.0 then
                    log.info(string.format("[visceral_re8] steer: the gun is turned %.1f deg toward the left hand (up to %.1f in the last 10 s; socket %.3f %.3f %.3f; left smoothing %.1f)",
                        d, worst_deg, st.x or 0, st.y or 0, st.z or 0, tonumber(rawget(_G, "__visceral_smooth_l")) or 0))
                    worst_deg, report_at = 0.0, now
                end
            end
        end
        if turn == nil or weight <= 0 then return end
        local q = M.offset(rc, qoff, M.part(turn, M.ease(weight)))
        -- a COPY: what the VR mode hands out is a view of its own numbers (the smoothing's lesson of 2026-12-26, b319)
        held = Quaternion.new(q0.w, q0.x, q0.y, q0.z)
        v.right_hand_rotation_offset = Quaternion.new(q.w, q.x, q.y, q.z)
        if told ~= true then told = true log.info("[visceral_re8] steer: working: the left hand holds a long gun's front, the gun turns toward it") end
    end)
    if not ok then
        fails = fails + 1
        log.info("[visceral_re8] steer: FAILED (" .. tostring(err) .. ")" .. (fails >= 3 and ": three times: off for this run" or ""))
        M.after()
    end
end

-- right after it, BEFORE the smoothing's put-back: the offset as it stood
function M.after()
    if held == nil then return end
    local v = rawget(_G, "re8vr")
    if v ~= nil then v.right_hand_rotation_offset = held end
    held = nil
end

rawset(_G, "__visceral_re8_steer", M)
log.info("[visceral_re8] steer: loaded (the left hand steers a long gun held at its front; the plugin says when)")
return M
