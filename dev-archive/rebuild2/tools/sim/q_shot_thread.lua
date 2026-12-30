-- q_shot_thread.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): on which thread the game makes a gun's update and its own shot. First run arms the watch
-- (hooks that only note), every later run prints and clears it.
local W = rawget(_G, "__shot_thread")
if not W then
    W = { main = 0, up = {}, shot = {}, inside = {} }; rawset(_G, "__shot_thread", W)
    re.on_pre_application_entry("UpdateBehavior", function() W.main = thread.get_id(); W.phase = "UpdateBehavior" end)
    re.on_application_entry("UpdateBehavior", function() W.phase = "after UpdateBehavior" end)
    re.on_pre_application_entry("LateUpdateBehavior", function() W.phase = "LateUpdateBehavior" end)
    re.on_application_entry("LateUpdateBehavior", function() W.phase = "after LateUpdateBehavior" end)
    local td = sdk.find_type_definition("app.WeaponGunCore")
    local function name(a) local ok, n = pcall(function() return sdk.to_managed_object(a):get_field("Mesh"):call("get_GameObject"):call("get_Name") end); return ok and tostring(n):sub(1, 6) or "?" end
    sdk.hook(td:get_method("update"), function(args)
        local id = thread.get_id(); W.inside[id] = sdk.to_int64(args[2]); thread.get_hook_storage().id = id
        local k = name(args[2]) .. (id == W.main and " main" or " helper"); W.up[k] = (W.up[k] or 0) + 1
    end, function(r) W.inside[thread.get_hook_storage().id] = nil; return r end)
    for _, m in ipairs({ "shoot", "createBullet", "callWeaponEffect", "shootEnd" }) do
        sdk.hook(td:get_method(m), function(args)
            local id = thread.get_id(); local i = W.inside[id]
            if #W.shot < 60 then W.shot[#W.shot + 1] = string.format("%s of %s on %s thread, in %s, %s", m, name(args[2]), id == W.main and "the main" or "a helper", tostring(W.phase), i == nil and "outside any gun's update" or i == sdk.to_int64(args[2]) and "inside its own update" or "inside another gun's update") end
        end, function(r) return r end)
    end
    return "armed"
end
local out = {}
for k, n in pairs(W.up) do out[#out + 1] = "UPDATES " .. k .. ": " .. n end
table.sort(out); for _, l in ipairs(W.shot) do out[#out + 1] = "SHOT " .. l end
W.up, W.shot = {}, {}
return table.concat(out, "\n")
