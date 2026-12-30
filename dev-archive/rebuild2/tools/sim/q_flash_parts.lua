-- q_flash_parts.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the gun WANT: its effect asked in parts, each through the effect manager itself
-- (requestEffect(id, parent, externalIndex, ...)): which of flash and smoke breaks, and does another way of asking work.
local WANT = 97158149 --[[ID]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil; if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local out = {}
local function try(tag, f) local ok, r = pcall(f); out[#out + 1] = "PART " .. tag .. ": " .. (ok and ("went, " .. (r and "a container" or "nil")) or "ERROR " .. tostring(r):sub(1, 90)) end
local cu = {}; for _, f in ipairs(w:get_type_definition():get_fields()) do local n = f:get_name(); if n:find("[Mm]uzzle") or n:find("[Ss]moke") or n:find("IsShoot") then local ok, v = pcall(function() return f:get_data(w) end); cu[#cu + 1] = n .. "=" .. (ok and (type(v) == "userdata" and "object" or tostring(v)) or "?") end end
out[#out + 1] = table.concat(cu, " ")
w:call("set_muzzleEffectContainer", nil); w:call("set_smokeEffectContainer", nil)
try("the gun's own call", function() w:call("callWeaponEffect") end)
out[#out + 1] = "after it: flash " .. (w:call("get_muzzleEffectContainer") and "made" or "nil") .. ", smoke " .. (w:call("get_smokeEffectContainer") and "made" or "nil")
local m, sig = w:get_field("ObjectEffectManager"), "requestEffect(via.effect.script.EffectID, via.GameObject, System.Int32, "
for _, meth in ipairs(m:get_type_definition():get_methods()) do
    if meth:get_name() == "requestEffect" then local ps = {}; for _, p in ipairs(meth:get_param_types()) do ps[#ps + 1] = p:get_full_name() end; out[#out + 1] = "FORM " .. table.concat(ps, ", ") end
end
for _, n in ipairs({ "NormalMuzzleEffID", "NormalSmokeEffID" }) do
    for _, meth in ipairs(m:get_type_definition():get_methods()) do
        if meth:get_name() == "requestEffect" and meth:get_num_params() == 4 and meth:get_param_types()[2]:get_full_name() == "via.GameObject" then
            try(n .. ", no parent, -1", function() return meth:call(m, w:get_field(n), nil, -1, nil) end)
            try(n .. ", the gun as parent, -1", function() return meth:call(m, w:get_field(n), w:get_field("Mesh"):call("get_GameObject"), -1, nil) end)
        end
    end
end
return table.concat(out, "\n")
