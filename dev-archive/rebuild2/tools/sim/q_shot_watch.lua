-- q_shot_watch.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): what the game itself does around a shot, counted per gun: first run =
-- the counters are put on (reads only, they stay until the game closes); every later run = the counts since the last one, then zero.
-- Fire once from the right hand, run it; fire the spare, run it: the difference is what a left-hand shot still misses.
local W = rawget(_G, "__shot_watch")
if not W then
    W = { n = {}, order = 0 }; rawset(_G, "__shot_watch", W)
    local td, put = sdk.find_type_definition("app.WeaponGunCore"), {}
    for _, m in ipairs({ "shootStart", "shoot", "shootEnd", "shootCommon", "shootEvent", "shootEventCreateShell", "shootNoneBullet", "callWeaponEffect", "callMuzzleEffect", "callSmokeEffect",
        "createBullet", "createBulletImple", "expendBullet", "vibrationController", "requestIdleMotion", "reload" }) do
        local meth = td:get_method(m)
        if meth then
            local ok = pcall(sdk.hook, meth, function(args)
                local a = sdk.to_int64(args[2]); W.n[a] = W.n[a] or {}
                if not W.n[a][m] then W.order = W.order + 1; W.n[a][m] = { 0, W.order } end
                W.n[a][m][1] = W.n[a][m][1] + 1
            end, function(r) return r end)
            put[#put + 1] = m .. (ok and "" or " REFUSED")
        else put[#put + 1] = m .. " NOT FOUND" end
    end
    return "counters on: " .. table.concat(put, ", ")
end
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local name, rounds = {}, {}
for n, id in pairs({ LEMI = 97158149, M1911 = 2735256250, ["SYG-12"] = 241847407, M1897 = 2838037082, F2 = 4186049118 }) do
    local list = inv:call("findItems", id, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
    if w then
        if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
        name[w:get_address()] = n; rounds[#rounds + 1] = n .. " " .. tostring(w:call("get_work"):call("get_includeStackSize"))
    end
end
local out = { "rounds in the guns: " .. table.concat(rounds, ", ") }
for a, ms in pairs(W.n) do
    local l = {}; for m, c in pairs(ms) do l[#l + 1] = { c[2], m .. " x" .. c[1] } end
    table.sort(l, function(x, y) return x[1] < y[1] end); for i = 1, #l do l[i] = l[i][2] end
    out[#out + 1] = (name[a] or string.format("gun %x", a)) .. ": " .. table.concat(l, ", ")
end
W.n, W.order = {}, 0
if #out == 1 then out[2] = "nothing was fired" end
return table.concat(out, "\n")
