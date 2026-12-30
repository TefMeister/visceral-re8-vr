-- q_spare_fire.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): one shot from a carried gun WANT along its own muzzle, the way HOW says, with
-- the rounds, the timer's word and the gun's own motion (layer 0: which clip, which frame) before and after. HOW: "look" = no shot, reads only;
-- "shoot" = shoot() alone; "start" = shootStart(), shoot(), shootEnd(). Then run it again with "look": is a clip playing now?
local WANT, HOW = 2735256250, "look"
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local go = w:get_field("Mesh"):call("get_GameObject"); local out = {}
local motion = go:call("getComponent(System.Type)", sdk.typeof("via.motion.Motion"))
local function say(when)
    local clip = "no motion"
    if motion then
        local l = motion:call("getLayer", 0)
        clip = l and string.format("clip %s frame %.1f of %.1f speed %.2f", tostring(l:call("get_MotionID")), l:call("get_Frame"), l:call("get_EndFrame"), l:call("get_Speed")) or "no layer 0"
    end
    local function ask(m) local ok, r = pcall(function() return w:call(m) end); return ok and tostring(r) or "-" end
    out[#out + 1] = string.format("%s: rounds %s | shootable %s ready %s (timer %s, trigger back %s, sequence %s) shootable time %s | %s | updating %s", when, tostring(w:call("get_work"):call("get_includeStackSize")),
        ask("get_isShootable"), ask("get_readyShoot"), tostring(w:get_field("readyShootByTimer")), tostring(w:get_field("readyShootByTriggerBack")), tostring(w:get_field("readyShootBySequence")), ask("get_shootableTime"), clip, tostring(go:call("get_UpdateSelf")))
end
say("before")
if HOW ~= "look" then
    local mj = w:get_field("MuzzleJoint"); if not mj then return "no muzzle joint" end
    local p, d = mj:call("get_Position"), mj:call("get_AxisZ")
    local ray = ValueType.new(sdk.find_type_definition("via.Ray")); ray:set_field("from", p + d * 0.02); ray:set_field("dir", d)
    if HOW == "start" then out[#out + 1] = "shootStart: " .. tostring(pcall(function() w:call("shootStart") end)) end
    local ok, r = pcall(function() return w:call("shoot(via.Ray, System.Boolean, System.Boolean, System.Boolean)", ray, false, false, false) end)
    out[#out + 1] = "shoot: " .. (ok and "called" or "threw") .. ", gave " .. tostring(r and type(r) == "userdata" and r:call("get_Name") or r)
    if HOW == "start" then out[#out + 1] = "shootEnd: " .. tostring(pcall(function() w:call("shootEnd") end)) end
    say("after")
end
return table.concat(out, "\n")
