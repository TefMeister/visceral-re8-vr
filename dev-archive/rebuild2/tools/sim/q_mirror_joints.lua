-- q_mirror_joints.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273 / RE8-274): the rest place and turn of the arm and finger joints, left
-- and right, as the skeleton has them (get_BaseLocalRotation / get_BaseLocalPosition): by which flip is one hand the other's mirror? Reads only.
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local tf = player:call("get_Transform"); local out = {}
for _, n in ipairs({ "UpperArm", "Forearm", "Hand", "Palm", "Wep", "IndexF1", "IndexF2", "IndexF3", "MiddleF1", "MiddleF2", "RingF1", "PinkyF1", "Thumb1", "Thumb2", "Thumb3" }) do
    for _, s in ipairs({ "L_", "R_" }) do
        local j = tf:call("getJointByName", s .. n)
        if j then
            local ok, q = pcall(function() return j:call("get_BaseLocalRotation") end); local ok2, p = pcall(function() return j:call("get_BaseLocalPosition") end)
            out[#out + 1] = s .. n .. " " .. (ok and q and string.format("%.5f %.5f %.5f %.5f", q.x, q.y, q.z, q.w) or "-") .. " " .. (ok2 and p and string.format("%.5f %.5f %.5f", p.x, p.y, p.z) or "-")
        else out[#out + 1] = s .. n .. " none" end
    end
end
return table.concat(out, "\n")
