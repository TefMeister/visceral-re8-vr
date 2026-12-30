-- q_items.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273 step 0): does every carried gun already have its own object, drawn or
-- not, before it was ever in the hand? One line per gun: its object, whether it is drawn, equipped, equipped once, managed. Reads only.
local v = rawget(_G, "re8vr"); local player = v and v.player
if not player then return "no player" end
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local up
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdaterPl2001FPS" }) do
    local ok, u = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and u and not up then up = u end
end
local eq = up and up:call("get_equipController"); if not eq then return "no equip controller" end
local managed, mw = {}, eq:get_field("ManagedWeapons")
for i = 0, (mw and mw:call("get_Count") or 0) - 1 do local w = mw:call("get_Item", i); if w then managed[w:get_address()] = true end end
local out = { "managed: " .. tostring(mw and mw:call("get_Count")) }
for _, g in ipairs({ { "LEMI", 97158149 }, { "M1911", 2735256250 }, { "V61", 1157345091 }, { "SYG-12", 241847407 }, { "F2", 4186049118 }, { "M1897", 2838037082 } }) do
    local list = inv:call("findItems", g[2], false, false)
    local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
    if not w then out[#out + 1] = g[1] .. ": not carried"
    else
        if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
        local function ask(m) local ok, r = pcall(function() return w:call(m) end); return ok and tostring(r) or "threw" end
        -- the item is no component: its object hangs on its reference container (app.WeaponReferenceContainer)
        local ok, go, why = false, nil, ""
        for _, f in ipairs({ "weaponRefContainer", "Mesh", "<selfReference>k__BackingField" }) do
            if not go then
                local ok1, r = pcall(function() local c = w:get_field(f); return c and c:call("get_GameObject") end)
                if ok1 and r then ok, go = true, r; why = why .. f .. " yes " else why = why .. f .. (ok1 and " nil " or (" threw " .. tostring(r):sub(1, 60) .. " ")) end
            end
        end
        if ok and go then pcall(function() local tf = go:call("get_Transform"); local par = tf:call("get_Parent"); folder = (par and par:call("get_GameObject"):call("get_Name") or "none") .. " @" .. tostring(tf:call("get_ParentJoint")) end) end
        local n, draw, up_, folder = "NO OBJECT", "-", "-", "-"
        if ok and go then n = go:call("get_Name"); draw = tostring(go:call("get_DrawSelf")); up_ = tostring(go:call("get_UpdateSelf")) end
        out[#out + 1] = g[1] .. ": " .. w:get_type_definition():get_full_name() .. ", object " .. n .. ", draw " .. draw .. ", update " .. up_ .. ", equip " .. ask("get_isEquip")
            .. ", once " .. ask("get_isEquippedOnce") .. ", managed " .. tostring(managed[w:get_address()] == true) .. ", under " .. folder .. " [" .. why .. "]"
    end
end
return table.concat(out, "\n")
