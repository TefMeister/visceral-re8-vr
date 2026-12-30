-- q_shot_place.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): inside which per-frame update of the player's own parts does the game make its shot.
-- First run arms (hooks that only note), every later run prints and clears.
local W = rawget(_G, "__shot_place")
local WHERE = { { "app.PlayerUpdaterFPS", "update" }, { "app.PlayerGun", "update" }, { "app.PlayerGunFPS", "update" }, { "app.PlayerUpdaterFPS", "lateUpdate" } }
if not W then
    W = { main = 0, inside = {}, shot = {}, runs = {} }; rawset(_G, "__shot_place", W)
    re.on_pre_application_entry("UpdateBehavior", function() W.main = thread.get_id() end)
    local said = {}
    for _, p in ipairs(WHERE) do
        local td = sdk.find_type_definition(p[1]); local m = td and td:get_method(p[2]); local tag = p[1]:sub(5) .. "." .. p[2]; said[#said + 1] = tag .. (m and " watched" or " not there")
        if m then sdk.hook(m, function() local id = thread.get_id(); W.inside[id] = W.inside[id] or {}; W.inside[id][tag] = true; thread.get_hook_storage()["id_" .. tag] = id; local k = tag .. (id == W.main and " main" or " helper"); W.runs[k] = (W.runs[k] or 0) + 1 end,
            function(r) local id = thread.get_hook_storage()["id_" .. tag]; if id and W.inside[id] then W.inside[id][tag] = nil end; return r end) end
    end
    for _, m in ipairs({ "shoot", "shootEnd" }) do
        sdk.hook(sdk.find_type_definition("app.WeaponGunCore"):get_method(m), function()
            local l = {}; for k in pairs(W.inside[thread.get_id()] or {}) do l[#l + 1] = k end; table.sort(l)
            if #W.shot < 40 then W.shot[#W.shot + 1] = m .. " inside: " .. (#l > 0 and table.concat(l, " + ") or "none of these") end
        end, function(r) return r end)
    end
    return "PLACE " .. table.concat(said, ", ")
end
local out = {}; for k, n in pairs(W.runs) do out[#out + 1] = "RUNS " .. k .. " " .. n end; table.sort(out); for _, l in ipairs(W.shot) do out[#out + 1] = "SHOT " .. l end
W.runs, W.shot = {}, {}; return table.concat(out, "\n")
