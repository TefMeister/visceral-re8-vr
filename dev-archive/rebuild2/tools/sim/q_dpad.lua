-- q_dpad.lua -- TEST ONLY, through probe.py (2026-12-29, F-705 / RE8-343): the pad's D-pad pressed for the robot, whose pretend controllers have none.
-- The game's pad update is listened to once; while _G.dpad_until lies ahead, the direction is added to the buttons our re8_vr.lua has just written.
-- WHAT: "LUp" / "LDown" / "LLeft" / "LRight"; SECONDS: how long. Says what the last hold did, then starts the new one.
local WHAT, SECONDS = "LUp" --[[WHAT]], 1.5 --[[S]]
local bit = nil
local td = sdk.find_type_definition("via.hid.GamePadButton")
for _, f in ipairs(td:get_fields()) do if f:is_static() and f:get_name() == WHAT then bit = f:get_data(nil) end end
if not bit then return "no button " .. WHAT end
if not _G.dpad_hooked then
    _G.dpad_hooked = true
    sdk.hook(sdk.find_type_definition("app.HIDPadManager"):get_method("doUpdate"), function(args)
        if not _G.dpad_until or os.clock() > _G.dpad_until then return end
        local man = sdk.to_managed_object(args[2])
        local pad = man:call("get_activePad") or man:call("get_mergedPad")
        local dev = pad and pad:get_field("Device")
        if dev then dev:call("set_Button", dev:call("get_Button") | _G.dpad_bit); _G.dpad_count = (_G.dpad_count or 0) + 1 end
    end, function(r) return r end)
end
local was = _G.dpad_count or 0
_G.dpad_bit = bit; _G.dpad_count = 0; _G.dpad_until = os.clock() + SECONDS
return string.format("DPAD %s (%d) for %.1f s; the hold before this one was written %d times", WHAT, bit, SECONDS, was)
