-- q_hudtargets.lua -- READ ONLY, through probe.py (2026-12-29, RE8-343): which screens the game's own option "HUD: off" hides
local gm = sdk.get_managed_singleton("app.GUIManager"); local td = gm:get_type_definition(); local out = {}
local function walk(t, o, tag)
  while t do for _, f in ipairs(t:get_fields()) do local n = f:get_name(); if n:lower():find("hud") then local ok, v = pcall(function() return f:get_data(o) end)
    local s = tostring(v); if ok and type(v) == "userdata" then pcall(function() s = v:get_type_definition():get_full_name() .. " n=" .. tostring(v:call("get_Count")) end) end
    out[#out + 1] = tag .. n .. ":" .. f:get_type():get_full_name() .. "=" .. s end end t = t:get_parent_type() end end
walk(td, gm, "GM."); 
for _, f in ipairs(td:get_fields()) do if f:get_type():get_full_name():find("GUIManagerData") then local d = f:get_data(gm); if d then walk(d:get_type_definition(), d, "DATA."); _G.guidata = d end end end
for _, m in ipairs(td:get_methods()) do local n = m:get_name(); if n:find("OptionH") or n:lower():find("hud") then out[#out + 1] = "M " .. n .. "/" .. m:get_num_params() end end
local ids = sdk.find_type_definition("app.GUIDefine.Type") or sdk.find_type_definition("app.GUIType")
out[#out + 1] = "ids type " .. tostring(ids and ids:get_full_name())
return table.concat(out, "\n")
