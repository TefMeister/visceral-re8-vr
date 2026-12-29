-- q_itemmesh.lua -- TEST ONLY, through probe.py (2026-12-29, F-728): which model an item of the case is drawn with (the med drink's
-- bottle for the hand). probe.py's caller swaps the ID in. Says every via.render.Mesh under the item's own object: mesh and material path.
local ID = 0 --[[ID]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local list = inv:call("findItems", ID, false, false)
if not list or list:call("get_Count") == 0 then return "none in the case" end
local item = list:call("get_Item", 0)
local out = { "item " .. item:get_type_definition():get_full_name() }
local go
for _, how in ipairs({ function() return item:get_field("<owner>k__BackingField") end, function() return item:call("get_GameObject") end, function() return item:call("get_owner") end }) do
    local ok, g = pcall(how); if ok and g and not go then go = g end
end
if not go then return table.concat(out, "\n") .. "\nno object of its own" end
out[#out + 1] = "object " .. tostring(go:call("get_Name"))
local function look(g, depth)
    local ok, m = pcall(function() return g:call("getComponent(System.Type)", sdk.typeof("via.render.Mesh")) end)
    if ok and m then
        local function path(n) local o, r = pcall(function() local h = m:call(n); return h and h:call("get_ResourcePath") end); return o and tostring(r) or "?" end
        out[#out + 1] = string.rep("  ", depth) .. g:call("get_Name") .. " mesh " .. path("getMesh") .. " mat " .. path("get_Material")
    end
    if depth > 3 then return end
    local c = g:call("get_Transform"):call("get_Child"); local n = 0
    while c and n < 20 do look(c:call("get_GameObject"), depth + 1); c = c:call("get_Next"); n = n + 1 end
end
look(go, 0)
return table.concat(out, "\n")
