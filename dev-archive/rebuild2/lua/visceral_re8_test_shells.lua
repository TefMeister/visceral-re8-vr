-- visceral_re8_test_shells.lua -- TEST ONLY (2026-12-19, RE8-207; Tefa: "you do need to summon some shotgun ammo to do the
-- hands putting shells into the weapon"): in the throwaway modding saves, while the M1897 is in the case and NO shotgun
-- shells are carried, 20 are given (checked every 3 s). Remove this file from files.txt to stop it (board row RE8-207).
local GUN, SHELL, GIVE = 2838037082, 1731811000, 20
local last = 0
re.on_frame(function()
    local now = os.clock()
    if now - last < 3.0 then return end
    last = now
    pcall(function()
        local im = sdk.get_managed_singleton("app.InventoryManager")
        local inv = im and im:call("get_activeInventory")
        if not inv or not inv:call("hasItem", GUN, false, false) then return end
        if inv:call("getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)", SHELL, false, false) > 0 then return end
        local core = im:call("createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", SHELL, GIVE, 0, 0)
        local work = core and core:call("get_work")
        if work then
            inv:call("addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", work, false, false, false)
            log.info("[visceral-re8] test shells: " .. GIVE .. " shotgun shells given (none were carried)")
        end
    end)
end)
