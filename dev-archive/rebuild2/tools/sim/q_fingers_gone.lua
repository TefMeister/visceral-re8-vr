-- q_fingers_gone.lua -- TEST ONLY (2026-12-16, RE8-164): how does the game take away Ethan's two bitten-off fingers?
-- Found so far: the joints keep full size; every material reads "on". This asks the left hand's mesh for its parts.
local v = rawget(_G, "re8vr")
local player = v and v.player
if not player then return "no player" end
local out = {}
local td = sdk.find_type_definition("via.render.Mesh")
for _, m in ipairs(td:get_methods()) do
    local n = m:get_name()
    if n:find("Parts") or n:find("Enable") or n:find("Lod") then out[#out + 1] = n .. "(" .. m:get_num_params() .. ")" end
end
local tr = player:call("get_Transform")
local child = tr:call("get_Child")
while child do
    local go = child:call("get_GameObject")
    if go:call("get_Name") == "pl1000HandL" then
        local c = go:call("getComponent(System.Type)", sdk.typeof("via.render.Mesh"))
        local line = "parts:"
        for i = 0, 15 do
            local ok, r = pcall(function() return c:call("getPartsEnable", i) end)
            line = line .. " " .. i .. "=" .. tostring(ok and r)
        end
        out[#out + 1] = line
        local pe = c:call("get_PartsEnable")
        if pe then
            local ok, n = pcall(function() return pe:call("get_Count") end)
            out[#out + 1] = "PartsEnable type " .. pe:get_type_definition():get_full_name() .. " count " .. tostring(ok and n)
            if ok and n then
                local l2 = "bits:"
                for i = 0, math.min(n, 64) - 1 do l2 = l2 .. " " .. tostring(pe:call("get_Item", i)) end
                out[#out + 1] = l2
            end
        end
    end
    child = child:call("get_Next")
end
return table.concat(out, "\n")
