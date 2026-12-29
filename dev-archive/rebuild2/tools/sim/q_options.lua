-- q_options.lua -- TEST ONLY, through probe.py (2026-12-29, RE8-343): the game's own options, each with its value now, its default and what it can be
local om = sdk.get_managed_singleton("app.GameOptionManager"); if not om then return "no option manager" end
local names = {}
for _, f in ipairs(sdk.find_type_definition("app.GameOptionDefineNames"):get_fields()) do
    if f:is_static() then local ok, v = pcall(function() return f:get_data(nil) end); if ok and v then names[v] = f:get_name() end end
end
local units = om:get_field("SaveData"):get_field("AllUnits"); local out = {}
local e = units:get_field("_entries") or units:get_field("entries"); local n = units:call("get_Count")
for i = 0, (e and e:get_size() or 0) - 1 do
    local r = e[i]; local ok, k, u = pcall(function() return r:get_field("key"), r:get_field("value") end)
    if ok and u then
        local vals = {}
        pcall(function() local d = u:get_field("<valueDict>k__BackingField"); local de = d:get_field("_entries") or d:get_field("entries")
            for j = 0, de:get_size() - 1 do local x = de[j]; local kk, vv = x:get_field("key"), x:get_field("value"); if vv then vals[#vals + 1] = tostring(kk) .. "=" .. tostring(type(vv) == "userdata" and vv:call("ToString") or vv) end end end)
        out[#out + 1] = string.format("%-28s %d value %s default %s ini [%s] %s {%s}", names[k] or "?", k, tostring(u:get_field("Value")), tostring(u:get_field("<defaultValue>k__BackingField")),
            tostring(u:get_field("<iniGroupName>k__BackingField")), tostring(u:get_field("<iniEntryName>k__BackingField")), table.concat(vals, " "))
    end
end
table.sort(out)
return n .. " options\n" .. table.concat(out, "\n")
