-- q_main_left.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-274): THE GAME'S OWN RIGHT-HAND GUN HUNG ON THE LEFT HAND. The game keeps it as its right-hand
-- weapon (its shooting, rounds, reload stay the game's); only its body's parent joint goes from R_Wep to L_Wep, its place mirrored (x,y,z -> -x,y,z; turn
-- x,y,z,w -> x,-y,-z,w). HOW = "look" | "left" | "right". "left" and "right" change the running game until the gun is changed or the game closes.
local HOW = "look" --[[HOW]]
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local w = v.weapon; if not w then return "no weapon in the right hand" end
local tf, ptf = w:get_field("Mesh"):call("get_GameObject"):call("get_Transform"), player:call("get_Transform")
local function far(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2) * 100 end
local function look(tag)
    local p, lp, lq, m = tf:call("get_Position"), tf:call("get_LocalPosition"), tf:call("get_LocalRotation"), w:get_field("MuzzleJoint"); local d = m and m:call("get_AxisZ")
    return string.format("%s: %s on joint '%s', place %.1f %.1f %.1f cm, turn %.3f %.3f %.3f %.3f; %.1f cm from the left hand, %.1f from the right; barrel %s; rounds %s", tag,
        tf:call("get_GameObject"):call("get_Name"), tostring(tf:call("get_ParentJoint")), lp.x * 100, lp.y * 100, lp.z * 100, lq.x, lq.y, lq.z, lq.w,
        far(p, ptf:call("getJointByName", "L_Hand"):call("get_Position")), far(p, ptf:call("getJointByName", "R_Hand"):call("get_Position")),
        d and string.format("%.2f,%.2f,%.2f", d.x, d.y, d.z) or "-", tostring(w:call("get_work"):call("get_includeStackSize")))
end
local out = { look("before") }
local want = HOW == "left" and "L_Wep" or HOW == "right" and "R_Wep" or nil
if want and tostring(tf:call("get_ParentJoint")) ~= want then
    local lp, lq = tf:call("get_LocalPosition"), tf:call("get_LocalRotation")
    tf:call("set_ParentJoint", want)
    tf:call("set_LocalPosition", Vector3f.new(-lp.x, lp.y, lp.z)); tf:call("set_LocalRotation", Quaternion.new(lq.w, lq.x, -lq.y, -lq.z))
    out[#out + 1] = look("after")
end
return table.concat(out, "\n")
