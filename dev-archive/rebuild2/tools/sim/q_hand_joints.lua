-- q_hand_joints.lua -- TEST ONLY, through probe.py (2026-12-31, RE8-170): both hands' finger joints as drawn, in the world, one line each:
-- name x y z  and the joint's own y and z lines in the world (y = about which it spreads, z = about which it bends)
-- Read at LockScene, after every write of ours: the probe itself runs at UpdateMotion, where the joints still hold the game's own pose
-- (seen 2026-12-31: a finger 12 degrees spread read as not spread at all). Two runs a read: this one gives what the last picture had.
local function read()
local v = rawget(_G, "re8vr")
local tf = v and v.transform
if not tf then return "no player" end
local out = {}
for _, s in ipairs({ "L", "R" }) do
    for _, f in ipairs({ "Index", "Middle", "Ring", "Pinky", "Little", "Thumb" }) do
        for b = 1, 3 do
            local j = tf:call("getJointByName", s .. "_" .. f .. "F" .. b)
            if j == nil then j = tf:call("getJointByName", s .. "_" .. f .. b) end
            if j ~= nil then
                local p, q = j:call("get_Position"), j:call("get_Rotation")
                local y, z = q * Vector3f.new(0, 1, 0), q * Vector3f.new(0, 0, 1)
                out[#out + 1] = string.format("%s %s %d %.5f %.5f %.5f %.4f %.4f %.4f %.4f %.4f %.4f", s, f, b, p.x, p.y, p.z, y.x, y.y, y.z, z.x, z.y, z.z)
            end
        end
    end
end
return table.concat(out, "\n")
end
if not P.keep.hand_joints_on then
    P.keep.hand_joints_on = true
    re.on_application_entry("LockScene", function() if P.keep.hand_joints_read then P.keep.hand_joints = P.keep.hand_joints_read() end end)
end
P.keep.hand_joints_read = read
return P.keep.hand_joints or "not yet"
