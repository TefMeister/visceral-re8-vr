-- visceral_re8_smooth.lua -- rebuild 2 (2026-12-26, RE8-227): HAND SMOOTHING, GUNS ONLY, NEVER MELEE. The port of b178's
-- visceral_re8_hand_smooth.lua, written again to rebuild 2's rules (the reader's note of 2026-12-22, RE8-227).
--
-- Tefa, 2026-11-01: "is there a way to add some smoothing to the motion controls ... to reduce the hand shakyness".
-- Tefa, 2026-11-02: "hand smoothing must always be off for melee weapons in any game, only option for guns. smooth melee
-- feels so bad in vr".
--
-- WHO DECIDES: the plugin (native/src/smoothgate.h). It hands over ONE number through the bridge, the gun hand's strength,
-- 0 = raw: no gun in hand (the knife, a bomb, bare hands, a menu), the app or the robot's puppet owns a hand, a film, a
-- controller asleep, or the part switched off. This file never asks what is in the hand: it filters and applies.
--
-- HOW (b178's one trick, kept): praydog's hand solve builds the hand from the controller (turn Rc, place Pc) and two
-- offsets in re8_vr.lua's table:      rot = C * Rc * Qoff      pos = cam + C * (Pc - Phmd) + C * Rc * Poff
-- Right before a solve the two offsets are swapped for ones that give the hand of a SMOOTHED controller (Rs, Ps):
--      Qoff' = Rc^-1 * Rs * Qoff          Poff' = Rc^-1 * ((Ps - Pc) + Rs * Poff)
-- so everything after it (the grip, the reload, the muzzle, the bullet) sees the steadier hand.
-- NEW IN REBUILD 2: right AFTER the solve the offsets are put back. Nobody else ever sees ours, so the aim script
-- (visceral_re8_aim.lua), which treats any value it did not write as "the base now", cannot pile them up.
-- In rebuild 2 a left hand on the gun is placed by the plugin in the gun's own frame and rides the smoothed gun: nothing here
-- touches it. A FREE left hand is raw (the torch lesson of b134: "the left hand feels a bit sluggish") unless the player has
-- switched "bare hands" on (2026-12-29, RE8-359, Tefa: "melee, throwables and also bare hands, all with a saparate on/off"):
-- then the plugin hands over a second number and the left hand's own two offsets are swapped the same way, by the same code.
--
-- THE FILTER: One Euro (Casiez, Roussel, Vogel 2012) on the controller's place and turn, in the tracking space. Its
-- numbers are b178's, as Tefa wore them. The speed is the CONTROLLER's own (b178's first build took it from the gap to the
-- smoothed hand, and every strength came out alike).
--
-- The sums (M.new, M.step, M.offsets) touch nothing of the game: tools/smoothtest.lua runs THIS file with no game.
-- Switch "handsmooth" in off.txt (the plugin then hands over 0). [the sums tested with no game 2026-12-26; never run in the game]

local M = {}

M.CUTOFF_TOP_HZ, M.CUTOFF_STEP = 12.0, 0.65   -- the cut-off when still = 12 Hz * 0.65 ^ strength (4 = 2.1 Hz)
M.BETA_ROT, M.BETA_POS, M.BETA_STEP = 6.0, 20.0, 0.8   -- the cut-off's rise with the speed, each strength step keeps 0.8 of it
M.D_CUTOFF_HZ = 1.0                           -- the speed estimate's own cut-off
M.SNAP_M, M.SNAP_RAD = 0.5, 1.0               -- a bigger jump in one frame (recentre, tracking lost): taken as it is
M.DT_MIN, M.DT_MAX = 1.0 / 500.0, 0.1

-- plain sums on {x, y, z} and {x, y, z, w}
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
local function qangle(a, b)   -- the turn from a to b, radians
    local d = math.abs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w)
    if d > 1 then d = 1 end
    return 2 * math.acos(d)
end
local function dist(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2) end
local function alpha(cutoff, dt) return 1.0 / (1.0 + (1.0 / (2.0 * math.pi * cutoff)) / dt) end
local function finite(...)
    for _, v in ipairs({ ... }) do if v ~= v or v == math.huge or v == -math.huge then return false end end
    return true
end
M.qmul, M.qconj, M.qnorm, M.qrot, M.qangle = qmul, qconj, qnorm, qrot, qangle

function M.new() return { have = false } end

-- one frame of the filter: the controller's place p {x,y,z} and turn q {x,y,z,w}, the strength 0..10, the seconds since the
-- last frame. Returns the smoothed place and turn (the same tables are kept in the state: copy before changing them).
function M.step(s, p, q, strength, dt)
    q = qnorm(q)
    if not finite(p.x, p.y, p.z, q.x, q.y, q.z, q.w, dt) then s.have = false return p, q end
    if dt < M.DT_MIN then dt = M.DT_MIN elseif dt > M.DT_MAX then dt = M.DT_MAX end
    if not s.have then
        s.have, s.p, s.q, s.raw_p, s.raw_q, s.vp, s.vq = true, { x = p.x, y = p.y, z = p.z }, q, p, q, 0.0, 0.0
        return s.p, s.q
    end
    local moved, turned = dist(p, s.raw_p), qangle(s.raw_q, q)
    if moved > M.SNAP_M or turned > M.SNAP_RAD or dist(p, s.p) > M.SNAP_M or qangle(s.q, q) > M.SNAP_RAD then
        s.p, s.q, s.raw_p, s.raw_q, s.vp, s.vq = { x = p.x, y = p.y, z = p.z }, q, p, q, 0.0, 0.0
        return s.p, s.q
    end
    -- the controller's own speed, eased
    local ad = alpha(M.D_CUTOFF_HZ, dt)
    s.vp = s.vp + (moved / dt - s.vp) * ad
    s.vq = s.vq + (turned / dt - s.vq) * ad
    s.raw_p, s.raw_q = p, q
    local keep = M.BETA_STEP ^ strength
    local still = M.CUTOFF_TOP_HZ * M.CUTOFF_STEP ^ strength
    local ap = alpha(still + M.BETA_POS * keep * s.vp, dt)
    local aq = alpha(still + M.BETA_ROT * keep * s.vq, dt)
    s.p = { x = s.p.x + (p.x - s.p.x) * ap, y = s.p.y + (p.y - s.p.y) * ap, z = s.p.z + (p.z - s.p.z) * ap }
    local b = q
    if s.q.x * q.x + s.q.y * q.y + s.q.z * q.z + s.q.w * q.w < 0 then b = { x = -q.x, y = -q.y, z = -q.z, w = -q.w } end   -- the short way round
    s.q = qnorm({ x = s.q.x + (b.x - s.q.x) * aq, y = s.q.y + (b.y - s.q.y) * aq, z = s.q.z + (b.z - s.q.z) * aq, w = s.q.w + (b.w - s.q.w) * aq })
    return s.p, s.q
end

-- the two offsets that make praydog's formula give the smoothed controller's hand, from the live controller (rc, pc),
-- the smoothed one (rs, ps) and the offsets as they stand (qoff, poff)
function M.offsets(rc, pc, rs, ps, qoff, poff)
    local inv = qconj(qnorm(rc))
    local q = qnorm(qmul(qmul(inv, rs), qoff))
    local r = qrot(rs, poff)
    local p = qrot(inv, { x = (ps.x - pc.x) + r.x, y = (ps.y - pc.y) + r.y, z = (ps.z - pc.z) + r.z })
    return q, p
end

-- ---- the game's half: nothing below runs outside the game ---------------------------------------------------------------
if rawget(_G, "sdk") == nil or rawget(_G, "re") == nil then return M end

local frame = 0
re.on_frame(function() frame = frame + 1 end)

-- one hand's worth: which controller, which two offsets of praydog's table, which of the plugin's numbers; and its filter
local function hand(name, list_at, rot, pos, number)
    return { name = name, list_at = list_at, rot = rot, pos = pos, number = number, state = M.new(), stepped_frame = -1, last_clock = nil,
             held_q = nil, held_p = nil,          -- the offsets as they stood before this solve (put back right after it)
             told = nil, fails = 0, put_back_checked = false, sum_raw = 0.0, sum_smooth = 0.0, n_sum = 0, report_at = 0.0, prev_raw = nil, prev_smooth = nil }
end
local RIGHT = hand("the right hand", 2, "right_hand_rotation_offset", "right_hand_position_offset", "__visceral_smooth_r")
local LEFT = hand("the free left hand", 1, "left_hand_rotation_offset", "left_hand_position_offset", "__visceral_smooth_free_l")

local function strength_now(h)
    -- a left hand that steers a long gun is that part's (visceral_re8_steer.lua reads the left hand's offset and has its own filter)
    if h == LEFT then local st = rawget(_G, "__visceral_steer") if type(st) == "table" and st.on == true then return 0 end end
    local v = rawget(_G, h.number)
    if type(v) ~= "number" or v ~= v or v <= 0 then return 0 end
    return v > 10 and 10 or v
end

-- the offsets as they stood
local function put_back(h)
    if h.held_q == nil then return end
    local v = rawget(_G, "re8vr")
    if v ~= nil then
        v[h.rot], v[h.pos] = h.held_q, h.held_p
        if not h.put_back_checked then   -- once a run: read back what was put back (the b319 fault would have shown here)
            h.put_back_checked = true
            local p = v[h.pos]
            local off = math.abs(p.x - h.held_p.x) + math.abs(p.y - h.held_p.y) + math.abs(p.z - h.held_p.z)
            if off < 1e-6 then log.info("[visceral_re8] smooth: " .. h.name .. ": the put-back holds (the VR mode's offsets read back as they stood)")
            else h.fails = 3 log.info(string.format("[visceral_re8] smooth: FAILED: %s: the put-back does not hold (%.6f off): off for this run", h.name, off)) end
        end
    end
    h.held_q, h.held_p = nil, nil
end

local function lay_on(h)
    h.held_q, h.held_p = nil, nil
    local state, strength = h.state, strength_now(h)
    if strength <= 0 or h.fails >= 3 then
        if h.told == true or (h.told == nil and h == RIGHT) then h.told = false log.info("[visceral_re8] smooth: " .. h.name .. ": paused (the plugin says raw)") end
        state.have = false
        return
    end
    local ok, err = pcall(function()
        local v = rawget(_G, "re8vr")
        local vrmod = rawget(_G, "vrmod")
        if v == nil or vrmod == nil then return end
        local list = vrmod:get_controllers()
        if list == nil or list[h.list_at] == nil then state.have = false return end
        local cp, cq = vrmod:get_position(list[h.list_at]), vrmod:get_rotation(list[h.list_at]):to_quat()
        local pc, rc = { x = cp.x, y = cp.y, z = cp.z }, qnorm({ x = cq.x, y = cq.y, z = cq.z, w = cq.w })
        if pc.x == 0 and pc.y == 0 and pc.z == 0 then state.have = false return end   -- asleep: never glide toward the origin
        if h.stepped_frame ~= frame then   -- the filter steps once a frame; the offsets are laid on at every solve
            h.stepped_frame = frame
            local now = os.clock()
            local dt = h.last_clock and (now - h.last_clock) or (1.0 / 90.0)
            h.last_clock = now
            M.step(state, pc, rc, strength, dt)
            -- the proof line: the frame-to-frame turn of the controller against the smoothed one, while the hand is nearly still
            if h.prev_raw ~= nil and state.have then
                local a = qangle(h.prev_raw, rc)
                if a / math.max(dt, 0.001) < 0.35 then h.sum_raw, h.sum_smooth, h.n_sum = h.sum_raw + a, h.sum_smooth + qangle(h.prev_smooth, state.q), h.n_sum + 1 end
            end
            h.prev_raw, h.prev_smooth = rc, state.q
            if now - h.report_at > 10.0 then
                if h.n_sum > 50 and h.sum_raw > 0 then
                    log.info(string.format("[visceral_re8] smooth: %s: strength %.1f: the controller turned %.4f deg a frame while held still, the smoothed hand %.4f: %.0f %% of the shake taken out (%d frames)",
                        h.name, strength, math.deg(h.sum_raw / h.n_sum), math.deg(h.sum_smooth / h.n_sum), (1.0 - h.sum_smooth / h.sum_raw) * 100.0, h.n_sum))
                end
                h.sum_raw, h.sum_smooth, h.n_sum, h.report_at = 0.0, 0.0, 0, now
            end
        end
        if not state.have then return end
        local q0, p0 = v[h.rot], v[h.pos]
        if q0 == nil or p0 == nil then return end
        local q, p = M.offsets(rc, pc, state.q, state.p, { x = q0.x, y = q0.y, z = q0.z, w = q0.w }, { x = p0.x, y = p0.y, z = p0.z })
        -- COPIES: what the VR mode hands out is a view of its own numbers, not a copy; kept as it came, the put-back wrote the
        -- swapped offsets over themselves and the aim script took them for a new base every frame (seen 2026-12-26, b319: the
        -- gun hand a metre off after 15 minutes)
        h.held_q, h.held_p = Quaternion.new(q0.w, q0.x, q0.y, q0.z), Vector4f.new(p0.x, p0.y, p0.z, p0.w)
        v[h.rot] = Quaternion.new(q.w, q.x, q.y, q.z)
        v[h.pos] = Vector4f.new(p.x, p.y, p.z, p0.w)
        if h.told ~= true then h.told = true log.info(string.format("[visceral_re8] smooth: %s: working, strength %.1f", h.name, strength)) end
    end)
    if not ok then
        h.fails = h.fails + 1
        log.info("[visceral_re8] smooth: FAILED: " .. h.name .. " (" .. tostring(err) .. ")" .. (h.fails >= 3 and ": three times: off for this run" or ""))
        put_back(h)
    end
end

-- right before a hand solve (re8_vr.lua update_hand_ik), and right after it
function M.before() lay_on(RIGHT) lay_on(LEFT) end
function M.after() put_back(LEFT) put_back(RIGHT) end

rawset(_G, "__visceral_re8_smooth", M)
log.info("[visceral_re8] smooth: loaded (the hands' smoothing; the plugin says when)")
return M
