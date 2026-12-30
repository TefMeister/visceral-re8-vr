-- q_gun_rules.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): per carried gun what the game says about its trigger, and where the game's shot code lies
-- (addresses in the running exe, for reading it off disk). Reads only.
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local out = {}
for _, g in ipairs({ { "LEMI", 97158149 }, { "M1911", 2735256250 }, { "SYG-12", 241847407 }, { "M1897", 2838037082 }, { "F2", 4186049118 } }) do
    local list = inv:call("findItems", g[2], false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
    if w then
        if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
        local l = { g[1] }
        for _, m in ipairs({ "enableFullAuto", "get_isShootable", "get_readyShoot", "get_usingBulletIndex", "get_requestedUsingBulletIndex", "get_equipHand", "get_shootableTime", "get_isEnableVanishEmptyPartsDisp", "get_isAttachmentSpecialItem" }) do
            local ok, v = pcall(function() return w:call(m) end); if ok and type(v) == "userdata" then local o2, n = pcall(function() return v:call("get_value") end); v = o2 and n or "object" end
            l[#l + 1] = m:gsub("get_", "") .. "=" .. (ok and tostring(v) or "?")
        end
        for _, f in ipairs({ "_VfxMuzzleFlashCustom", "_EPVExpertGunSmokeCustom", "ObjectEffectManager", "switchVanishEmptyPartsDisp" }) do local v = w:get_field(f); l[#l + 1] = f .. "=" .. (v and "yes" or "nil") end
        out[#out + 1] = table.concat(l, " ")
    end
end
local td = sdk.find_type_definition("app.WeaponGunCore")
for _, m in ipairs({ "shoot", "shootEvent", "shootCommon", "callWeaponEffect", "vibrationController", "execSwitchVanishEmptyPartsDisp", "updateMotionStackSizeRate" }) do
    local meth = td:get_method(m); out[#out + 1] = "ADDR " .. m .. " " .. (meth and tostring(meth:get_function()) or "none")
end
return table.concat(out, "\n")
