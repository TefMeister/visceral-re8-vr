-- q_spare_motion.lua -- TEST ONLY, run through probe.py (2026-12-30, RE8-273): the gun's OWN clip (slide, hammer) on a carried gun WANT. HOW: "look" = what
-- layer 0 plays, the bank, the switches that let it run, the slide joint's place, the names of app.WeaponCore.MotionID; "request" = the gun's
-- requestMotion(MotionID.<ID>, 0), an object of the game's own; "change" = layer 0's changeMotion(BANK, ID, 0). Then "look" again a moment later.
local WANT, HOW, ID, BANK = 2735256250, "look", "Attack", 0
local im = sdk.get_managed_singleton("app.InventoryManager"); local inv = im and im:call("get_activeInventory"); if not inv then return "no inventory" end
local list = inv:call("findItems", WANT, false, false); local w = list and list:call("get_Count") > 0 and list:call("get_Item", 0) or nil
if not w then return "not carried" end
if not w:get_type_definition():is_a("app.ItemCore") then w = w:get_field("<Item>k__BackingField") or w:get_field("Item") or w end
local go = w:get_field("Mesh"):call("get_GameObject"); local tf = go:call("get_Transform"); local out = {}
local function ask(o, m) local ok, r = pcall(function() return o:call(m) end); return ok and r or nil end
local motion, fsm = ask(w, "get_motion"), ask(w, "get_motionFsm")
local l = motion and motion:call("getLayer", 0)
local s = tf:call("getJointByName", "Slide")
local function say(when)
    local p = s and s:call("get_LocalPosition")
    out[#out + 1] = when .. ": motion " .. tostring(motion ~= nil) .. " on " .. tostring(motion and ask(motion, "get_Enabled")) .. " play " .. tostring(motion and ask(motion, "get_PlayState")) .. ", fsm " .. tostring(fsm ~= nil) .. " on " .. tostring(fsm and ask(fsm, "get_Enabled"))
        .. (l and string.format(" | bank %s clip %s frame %.1f of %.1f speed %.2f", tostring(l:call("get_MotionBankID")), tostring(l:call("get_MotionID")), l:call("get_Frame"), l:call("get_EndFrame"), l:call("get_Speed")) or " | no layer")
        .. (p and string.format(" | slide %.4f %.4f %.4f", p.x, p.y, p.z) or "")
end
say("now")
if HOW == "look" then
    local names = {}
    for _, f in ipairs(sdk.find_type_definition("app.WeaponCore.MotionID"):get_fields()) do if f:is_static() then names[#names + 1] = f:get_name() end end
    out[#out + 1] = "MotionID: " .. table.concat(names, " "):sub(1, 700)
elseif HOW == "request" then out[#out + 1] = "requestMotion: " .. tostring(pcall(function() w:call("requestMotion(app.WeaponCore.MotionID, System.Single)", sdk.find_type_definition("app.WeaponCore.MotionID"):get_field(ID):get_data(nil), 0.0) end))
else out[#out + 1] = "changeMotion: " .. tostring(pcall(function() l:call("changeMotion(System.UInt32, System.UInt32, System.Single)", BANK, ID, 0.0) end)) end
return table.concat(out, "\n")
