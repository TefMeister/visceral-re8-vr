-- q_load.lua -- TEST ONLY, through probe.py (2026-12-29): the gun in hand gets N rounds in it (the gun's own reload(Int32), out of the carried
-- shells: ammo.cpp's load_from_carried; setting the record's number by hand left the shotgun frozen in its after-shot motion, 2026-12-29). For the pump guns: since F-724 an empty one no longer loads itself on a dry trigger, and the robot relied on that.
local N = 0 --[[N]]
local up = re8vr.updater
local pg = up and up:call("get_playerGun"); local w = pg and pg:call("get_equipWeaponObject")
if not w then return "no gun" end
local work = w:call("get_work") or w:get_field("<work>k__BackingField")
if not work then return "no item record" end
local was = work:call("get_includeStackSize"); if N == 0 then work:call("set_includeStackSize", 0) else w:call("reload(System.Int32)", N) end
return "LOADED " .. tostring(was) .. " -> " .. tostring(work:call("get_includeStackSize"))
