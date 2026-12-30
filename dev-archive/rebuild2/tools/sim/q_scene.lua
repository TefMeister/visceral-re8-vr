-- q_scene.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): "the game moves the hands now", said to praydog's layer and the mod without a real scene:
-- re8vr.can_use_hands and the bridge's flag of it are set false every frame until HOW = "off"; both write their own again by themselves after that. Prints the spare's drawing too.
local HOW = "look" --[[HOW]]
local v = rawget(_G, "re8vr"); if not v then return "no re8vr" end
local W = rawget(_G, "__scene_on")
if not W then
    local f = json.load_file("visceral_re8/bridge.txt"); local arr = f and sdk.to_managed_object(tonumber(f.a_address)); if not arr then return "the bridge's array not found" end
    W = { on = false }; rawset(_G, "__scene_on", W)
    -- after the bridge has written this frame's flags (UpdateHID pre), before the plugin reads them (UpdateBehavior pre)
    re.on_application_entry("UpdateHID", function() if W.on then v.can_use_hands = false; arr:write_float(0x20 + 4 * 4, 0.0) end end)
end
if HOW == "on" then W.on = true elseif HOW == "off" then W.on = false end
local out = {}
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
for _, g in ipairs({ { "LEMI", 97158149 }, { "M1911", 2735256250 } }) do
    local l = inv and inv:call("findItems", g[2], false, false); local w = l and l:call("get_Count") > 0 and l:call("get_Item", 0) or nil
    if w then
        if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
        local m = w:get_field("Mesh"); local o = m and m:call("get_GameObject"); if o then out[#out + 1] = g[1] .. "=" .. tostring(o:call("get_DrawSelf")) end
    end
end
return "SCENE " .. tostring(W.on) .. " hands " .. tostring(v.can_use_hands) .. " drawn " .. table.concat(out, " ")
