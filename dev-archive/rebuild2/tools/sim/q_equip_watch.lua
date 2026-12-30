-- q_equip_watch.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): every equip / off call of the game on WEAPONS and on the equip controller, in
-- order, with the time and the weapon. First run = the watchers are put on (they only read and stay until the game closes); later runs = the list since.
local W = rawget(_G, "__equip_watch")
if not W then
    W = { l = {} }; rawset(_G, "__equip_watch", W)
    local put = {}
    local function name(p) local ok, o = pcall(sdk.to_managed_object, p); if not ok or not o then return "-" end
        local ok2, n = pcall(function() local m = o:get_field("Mesh"); return m and m:call("get_GameObject"):call("get_Name") end); return ok2 and n or o:get_type_definition():get_name() end
    local function watch(tn, m, arg)
        for _, meth in ipairs(sdk.find_type_definition(tn):get_methods()) do
            if meth:get_name() == m then
                local np = meth:get_num_params()
                local ok = pcall(sdk.hook, meth, function(args)
                    if #W.l < 400 then W.l[#W.l + 1] = string.format("%.3f %s.%s/%d %s", os.clock(), tn:sub(5), m, np, arg and name(args[arg]) or "") end
                end, function(r) return r end)
                put[#put + 1] = m .. "/" .. np .. (ok and "" or " REFUSED")
            end
        end
    end
    for _, m in ipairs({ "onEquip", "offEquip", "set_isEquip" }) do watch("app.WeaponCore", m, 2) end
    for _, m in ipairs({ "equipWeapon", "offEquipWeapon", "offEquipWeaponOther", "disconnectEquipOtherObject", "equipWeaponRight", "equipWeaponLeft", "changeWeapon", "switchEquipHandLtoR", "switchEquipHandRtoL" }) do watch("app.EquipController", m) end
    watch("app.EquipController", "equipWeaponOther")
    return "watching: " .. table.concat(put, ", ")
end
local out = table.concat(W.l, "\n"); W.l = {}; return out == "" and "nothing" or out
