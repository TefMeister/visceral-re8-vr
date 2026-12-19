-- q_give.lua -- TEST ONLY (2026-12-19): give COUNT of item ID into the case (the route of q_gun.lua), say the carried total.
-- probe.py swaps ID and COUNT in. Used for the M1897's shells (item 1731811000) in the throwaway Church save.
local ID, COUNT = 0 --[[ID]], 0 --[[COUNT]]
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory")
if not inv then return "no inventory" end
local core = im:call("createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", ID, COUNT, 0, 0)
local work = core and core:call("get_work")
if not work then return "could not make the item" end
inv:call("addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", work, false, false, false)
return "carried now " .. tostring(inv:call("getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)", ID, false, false))
