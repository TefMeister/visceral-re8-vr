-- q_ballmat.lua -- TEST ONLY, through probe.py (2026-12-14, RE8-136): every variable and texture of the zone spheres'
-- material as the running game has it, for the first ball that is drawn; and what the mesh component offers that
-- could make it see-through.
local out = {}
for i = 0, 23 do
    local go = P.find("visceral_re8_ball_" .. i)
    local mesh = go and P.comp(go, "via.render.Mesh")
    if mesh then
        local mats = mesh:call("get_MaterialNum")
        local n = mats and mats > 0 and mesh:call("getMaterialVariableNum", 0) or 0
        out[#out + 1] = string.format("ball %d: materials %s, variables %s, drawn %s", i, tostring(mats), tostring(n), tostring(go:call("get_DrawSelf")))
        if n > 0 and not P.keep.ballmat_done then
            P.keep.ballmat_done = true
            out[#out + 1] = "  material: " .. tostring(mesh:call("getMaterialName", 0))
            for v = 0, n - 1 do
                local name, t, val = mesh:call("getMaterialVariableName", 0, v), mesh:call("getMaterialVariableType", 0, v), "?"
                pcall(function()
                    if t == 1 then val = string.format("%.3f", mesh:call("getMaterialFloat", 0, v))
                    else local f = mesh:call("getMaterialFloat4", 0, v); val = string.format("%.3f %.3f %.3f %.3f", f.x, f.y, f.z, f.w) end
                end)
                out[#out + 1] = string.format("  var %d %s (type %s) = %s", v, tostring(name), tostring(t), val)
            end
            local tn = mesh:call("getMaterialTextureNum", 0) or 0
            for v = 0, tn - 1 do out[#out + 1] = "  texture " .. v .. " " .. tostring(mesh:call("getMaterialTextureName", 0, v)) end
            local props = P.props(mesh, "via.render.Mesh")
            local keys = {}
            for k in pairs(props) do keys[#keys + 1] = k end
            table.sort(keys)
            local parts = {}
            for _, k in ipairs(keys) do parts[#parts + 1] = k .. "=" .. props[k] end
            out[#out + 1] = "  mesh: " .. table.concat(parts, " ")
        end
    end
end
P.keep.ballmat_done = nil
return #out > 0 and table.concat(out, "\n") or "no ball object found"
