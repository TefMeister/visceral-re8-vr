-- q_wep_joint.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the hands' weapon joints: what they hang on and where they sit against it (the
-- base is 0 0 0 / 0 0 0 1 on both sides). A right-hand gun's own body motion may move the LEFT one: the spare hangs on it. Reads only.
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local tf, out = player:call("get_Transform"), {}
for _, n in ipairs({ "L_Wep", "R_Wep", "L_Palm" }) do
    local j = tf:call("getJointByName", n); local p, q, par = j:call("get_LocalPosition"), j:call("get_LocalRotation"), j:call("get_Parent")
    out[#out + 1] = string.format("%s on %s: %.1f %.1f %.1f cm, turn %.3f %.3f %.3f %.3f", n, par and par:call("get_Name") or "-", p.x * 100, p.y * 100, p.z * 100, q.x, q.y, q.z, q.w)
end
return table.concat(out, " | ")
