-- q_effects.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the gun WANT's effect manager (muzzle flash, smoke): every field, lists with their length.
-- HOW "look" | "startup" (the gun's own startupEffect first).
local WANT, HOW = 97158149 --[[ID]], "look" --[[HOW]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil; if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local out = {}
if HOW == "startup" then local ok, r = pcall(function() return w:call("startupEffect") end); out[1] = "startupEffect: " .. tostring(ok) .. " " .. tostring(r) end
local m = w:get_field("ObjectEffectManager"); if not m then return "no effect manager" end
local td = m:get_type_definition()
while td and td:get_full_name() ~= "via.Component" and td:get_full_name() ~= "System.Object" do
    for _, f in ipairs(td:get_fields()) do
        if not f:is_static() then
            local ok, v = pcall(function() return f:get_data(m) end); local s = tostring(v)
            if type(v) == "userdata" then
                local o1, n = pcall(function() return v:call("get_Count") end); if not (o1 and n) then o1, n = pcall(function() return v:call("get_Length") end) end
                local o2, t = pcall(function() return v:get_type_definition():get_full_name() end); s = (o2 and t:sub(-60) or "value") .. (o1 and n and (" [" .. tostring(n) .. "]") or "")
            end
            out[#out + 1] = f:get_name() .. " = " .. (ok and s or "?")
        end
    end
    td = td:get_parent_type()
end
for _, n in ipairs({ "NormalMuzzleEffID", "CustomizedMuzzleEffID", "NormalSmokeEffID" }) do
    local e = w:get_field(n); local l = {}
    if e then for _, f in ipairs(e:get_type_definition():get_fields()) do if not f:is_static() then l[#l + 1] = f:get_name() .. "=" .. tostring(f:get_data(e)) end end end
    out[#out + 1] = n .. ": " .. table.concat(l, " ")
end
return table.concat(out, "\n")
