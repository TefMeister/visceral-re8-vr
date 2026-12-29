-- q_hudunits.lua -- READ ONLY, through probe.py (2026-12-29, RE8-343): the 22 HUD screens, and whether the option "HUD: off" hides each
local gm = sdk.get_managed_singleton("app.GUIManager"); local d
for _, f in ipairs(gm:get_type_definition():get_fields()) do if f:get_type():get_full_name():find("GUIManagerData") then d = f:get_data(gm) end end
local l = d:get_field("HudUnits"); local out = {}; local n = l:call("get_Count")
local ut = l:call("get_Item", 0):get_type_definition(); local names = {}
for _, f in ipairs(ut:get_fields()) do names[#names + 1] = f:get_name() .. ":" .. f:get_type():get_full_name() end
out[1] = ut:get_full_name() .. " { " .. table.concat(names, ", ") .. " }"
for i = 0, n - 1 do local u = l:call("get_Item", i); local s = {}
  for _, f in ipairs(ut:get_fields()) do if not f:is_static() then local ok, v = pcall(function() return f:get_data(u) end)
    if ok and type(v) == "userdata" then local t = tostring(v); pcall(function() t = v:get_type_definition():get_full_name() end); pcall(function() local c = v:call("get_Count"); if c then t = t .. " n=" .. c; if c > 0 then local parts = {}; for k = 0, c - 1 do local e = v:call("get_Item", k); local es = tostring(e); pcall(function() es = e:call("ToString()") end); if type(e) == "number" then local ok2, r = pcall(function() return gm:call("isOptionHUDTarget", e) end); es = es .. "(" .. tostring(ok2 and r) .. ")" end; parts[#parts + 1] = es end; t = t .. " [" .. table.concat(parts, " ") .. "]" end end end); v = t
    elseif type(v) == "number" then local ok2, r = pcall(function() return gm:call("isOptionHUDTarget", v) end); v = tostring(v) .. (ok2 and r and " HIDDEN BY THE OPTION" or "") end
    s[#s + 1] = f:get_name() .. "=" .. tostring(v) end end
  out[#out + 1] = i .. " " .. table.concat(s, ", ") end
return table.concat(out, "\n")
