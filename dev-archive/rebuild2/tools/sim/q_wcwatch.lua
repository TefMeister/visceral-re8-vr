-- q_wcwatch.lua -- TEST ONLY, through probe.py (2026-12-29, the knife out of empty hands): every call that gives or takes a weapon, with
-- the frame it came in, kept in _G.wcwatch. Run it once to place the listeners; run it again to read (and empty) the list.
if _G.wcwatch then local s = table.concat(_G.wcwatch, "\n"); _G.wcwatch = {}; return "calls since the last look:\n" .. s end
_G.wcwatch = {}; _G.wcframe = 0
re.on_frame(function() _G.wcframe = _G.wcframe + 1 end)
local td, placed = sdk.find_type_definition("app.PlayerWeaponChange"), {}
for _, n in ipairs({ "removeWeapon", "removeWeaponWithNoAction", "processRemoveWeapon", "offEquipAllWeapon", "equipWeapon", "requestUseItem", "tryUseItem",
                     "onOwnerTaskStarted", "processOnOwnerDelegateStarted", "resetEventInfo", "set_RequestedItem", "set_requestedDelObject", "requestCancelUseItem" }) do
    local m = td:get_method(n)
    if m then
        placed[#placed + 1] = n
        sdk.hook(m, function(args)
            local a = ""; pcall(function() local o = sdk.to_managed_object(args[3]); a = o and o:get_type_definition():get_name() or tostring(sdk.to_int64(args[3])) end)
            if #_G.wcwatch < 400 then _G.wcwatch[#_G.wcwatch + 1] = _G.wcframe .. " " .. n .. "(" .. a .. ")" end
        end, function(r) return r end)
    end
end
return "listening to " .. table.concat(placed, ", ")
