-- q_two_guns.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): one line each for the LEMI and the M1911: drawn or not, equipped, what it
-- hangs on, how far its body is from each hand's joint, where its barrel points (the muzzle joint's z), the rounds in it. Reads only.
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local ptf, out = player:call("get_Transform"), {}
local function far(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2) * 100 end
for _, g in ipairs({ { "LEMI", 97158149 }, { "M1911", 2735256250 } }) do
    local list = inv:call("findItems", g[2], false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
    if not w then out[#out + 1] = g[1] .. "|carried=no"
    else
        if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
        local go = w:get_field("Mesh"):call("get_GameObject"); local tf = go:call("get_Transform"); local p = tf:call("get_Position"); local m = w:get_field("MuzzleJoint")
        local d = m and m:call("get_AxisZ"); local par = tf:call("get_Parent")
        out[#out + 1] = string.format("%s|carried=yes|draw=%s|equip=%s|once=%s|on=%s|left_cm=%.1f|right_cm=%.1f|dir=%s|rounds=%s", g[1], tostring(go:call("get_DrawSelf")), tostring(w:call("get_isEquip")),
            tostring(w:call("get_isEquippedOnce")), par and par:call("get_GameObject"):call("get_Name") or "none", far(p, ptf:call("getJointByName", "L_Hand"):call("get_Position")),
            far(p, ptf:call("getJointByName", "R_Hand"):call("get_Position")), d and string.format("%.4f,%.4f,%.4f", d.x, d.y, d.z) or "-", tostring(w:call("get_work"):call("get_includeStackSize")))
    end
end
return table.concat(out, "\n")
