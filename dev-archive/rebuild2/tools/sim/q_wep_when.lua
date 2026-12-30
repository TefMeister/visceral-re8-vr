-- q_wep_when.lua -- TEST ONLY, run through probe.py twice (2026-12-30, RE8-273): where the left hand's weapon joint and the gun on it stand at each moment of a
-- frame. First run arms it for 3 frames, second run prints. Reads only.
local W = rawget(_G, "__wep_when")
if not W then
    W = { left = 0, l = {} }; rawset(_G, "__wep_when", W)
    local function look(tag)
        if W.left <= 0 then return end
        local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return end
        local tf = player:call("get_Transform"); local j, h = tf:call("getJointByName", "L_Wep"), tf:call("getJointByName", "L_Hand")
        local p, wp, hp = j:call("get_LocalPosition"), j:call("get_Position"), h:call("get_Position")
        local g = W.gun and W.gun:call("get_Position"); local d = g and math.sqrt((g.x - hp.x) ^ 2 + (g.y - hp.y) ^ 2 + (g.z - hp.z) ^ 2) or -1
        W.l[#W.l + 1] = string.format("%-26s joint local %.1f %.1f %.1f, %.1f cm from the hand; the gun %.1f cm", tag, p.x * 100, p.y * 100, p.z * 100, math.sqrt((wp.x - hp.x) ^ 2 + (wp.y - hp.y) ^ 2 + (wp.z - hp.z) ^ 2) * 100, d * 100)
    end
    for _, e in ipairs({ "UpdateBehavior", "UpdateMotion", "LateUpdateBehavior", "PrepareRendering", "LockScene", "BeginRendering", "EndRendering" }) do
        re.on_pre_application_entry(e, function() look(e .. " pre") end)
        re.on_application_entry(e, function() look(e .. " post"); if e == "EndRendering" then W.left = W.left - 1 end end)
    end
end
if #W.l > 0 then local out = table.concat(W.l, "\n"); W.l = {}; return out end
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
local list = inv:call("findItems", 2735256250, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0)
W.gun = w and w:get_field("Mesh"):call("get_GameObject"):call("get_Transform"); W.left = 3
return "armed"
