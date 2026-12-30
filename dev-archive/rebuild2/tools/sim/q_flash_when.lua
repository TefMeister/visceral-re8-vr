-- q_flash_when.lua -- TEST ONLY, run through probe.py twice (2026-12-30, RE8-273): the carried gun WANT's own callWeaponEffect (flash and smoke, no bullet) asked once at
-- each of these moments of a frame, 0.3 s apart. First run arms it, a run 4 s later prints: went or the error.
local WANT = 97158149 --[[ID]]
local W = rawget(_G, "__flash_when")
local MOMENTS = { "UpdateBehavior pre", "UpdateBehavior post", "UpdateMotion pre", "UpdateMotion post", "LateUpdateBehavior pre", "LateUpdateBehavior post", "PrepareRendering pre", "PrepareRendering post", "UpdateHID post" }
local function gun()
    local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return nil end
    local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil; if not w then return nil end
    if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
    return w
end
if not W then
    W = { i = 0, l = {}, t = 0 }; rawset(_G, "__flash_when", W)
    local function at(tag)
        if W.i < 1 or W.i > #MOMENTS or MOMENTS[W.i] ~= tag or os.clock() < W.t then return end
        local ok, e = pcall(function() return W.gun:call("callWeaponEffect") end); local c = W.gun:get_field("<muzzleEffectContainer>k__BackingField")
        W.l[#W.l + 1] = string.format("MOMENT %-26s %s, flash container %s", tag, ok and "went" or ("ERROR " .. tostring(e):sub(1, 120)), c and "yes" or "nil"); W.i = W.i + 1; W.t = os.clock() + 0.3
    end
    for _, e in ipairs({ "UpdateHID", "UpdateBehavior", "UpdateMotion", "LateUpdateBehavior", "PrepareRendering" }) do
        re.on_pre_application_entry(e, function() at(e .. " pre") end); re.on_application_entry(e, function() at(e .. " post") end)
    end
end
if W.i > #MOMENTS then W.i = 0; local out = table.concat(W.l, "\n"); W.l = {}; return out end
W.gun = gun(); if not W.gun then return "not carried" end
W.i = 1; W.t = 0; return "armed"
