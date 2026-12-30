-- q_flash_inside.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): HOW "clear" = the gun WANT's flash and smoke containers set to nothing; "look" = are they
-- there; "inside" = callWeaponEffect once from INSIDE the gun's own update (a hook, the game's own thread and moment), the result by the next "look".
local WANT, HOW = 97158149 --[[ID]], "look" --[[HOW]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil; if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local W = rawget(_G, "__flash_inside")
if not W then
    W = { want = 0, said = "-" }; rawset(_G, "__flash_inside", W)
    for _, n in ipairs({ "update", "lateUpdate" }) do
        sdk.hook(sdk.find_type_definition("app.WeaponGunCore"):get_method(n), function(args)
            if W.want == 0 or W.moment ~= n or sdk.to_int64(args[2]) ~= W.want then return end
            W.want = 0; local g = sdk.to_managed_object(args[2]); local ok, e = pcall(function() g:call("callWeaponEffect") end); W.said = n .. ": " .. (ok and "went" or "ERROR")
        end, function(r) return r end)
    end
end
if HOW == "clear" then w:call("set_muzzleEffectContainer", nil); w:call("set_smokeEffectContainer", nil); W.said = "-"
elseif HOW == "update" or HOW == "lateUpdate" then W.moment = HOW; W.want = w:get_address() end
return "FLASH " .. HOW .. ": flash " .. (w:call("get_muzzleEffectContainer") and "made" or "nil") .. ", smoke " .. (w:call("get_smokeEffectContainer") and "made" or "nil") .. ", inside " .. W.said
