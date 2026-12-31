-- re8_eyes_the_same.lua -- Resident Evil Village VR: both eyes the same brightness under Single Frame Multipass.
-- From Visceral RE8 (github.com/TefMeister/visceral-re8-vr), cut down to this one job. No other file is needed.
--
-- THE FAULT  Under REFramework's Single Frame Multipass one eye is drawn with the game's automatic brightness (its "eye
--            adaptation") and the other eye without it, so one eye is brighter and has a golden veil over it.
-- THE CURE   Automatic brightness off and one fixed exposure, written every frame: both eyes then get the same number.
--
-- WHERE IT WRITES  via.render.ToneMapping on the main camera's GameObject:  setAutoExposure(2)  +  set_EV(ev)
-- WHEN IT WRITES   right after app.ToneMapController.lateUpdate. That controller writes the game's own values back every
--                  frame, so a value written once is gone the next frame. Keep the hook if you change this file.
--                  To check it, read getAutoExposure at PrepareRendering or later (2 = ours is in). Read at
--                  UpdateMotion it says 0 even while the fix works: the game has just written its own.
--
-- WHAT DOES NOT WORK IN VILLAGE (tried, so nobody has to try again):
--   * setAutoExposure(2) alone: the exposure falls back to the game's fixed base (EV 3 or 4), far too bright outdoors.
--   * get_UseAutoExposure, AutoExposureMinEV / MaxEV (the way it is done in RE2 / RE3): Village's ToneMapping has none.
--   * pinning MinWhitePoint / MaxWhitePoint: that is the level's tone curve, not the adaptation.
--   * get_SnappedRealEV without calcRealEV() before it only gives the base EV, not the adapted one.
--
-- Settings: REFramework menu > Script Generated UI > "RE8: both eyes the same", kept in
-- reframework/data/re8_eyes_the_same.json (read again every two seconds, so it can be edited while the game runs):
--   on       true / false (false = the game's own, to compare)
--   ev       the held exposure. HIGHER = DARKER. 6.4 is what the game itself settled on outdoors
--   grading  "game" = the per-area colour tint left alone, "off" = no tint
local TAG, FILE = "[re8-eyes-the-same]", "re8_eyes_the_same.json"
local AE_ENABLE, AE_DISABLE = 0, 2            -- via.render.ToneMapping's AutoExposure: 0 Enable, 1 FixedEnable, 2 Disable
local cfg = { on = true, ev = 6.4, grading = "game" }
local base_ev, base_go = nil, nil             -- the game's own EV on this camera, read before our first write; put back when off
local wrote, tint_off, writes = false, false, 0

if reframework:get_game_name() ~= "re8" then return end

local function save() pcall(json.dump_file, FILE, cfg) end
local function load_settings()
    local ok, d = pcall(json.load_file, FILE)
    if not ok or type(d) ~= "table" then return false end   -- missing, or being written this very moment: keep what we have
    if type(d.on) == "boolean" then cfg.on = d.on end
    cfg.ev = tonumber(d.ev) or cfg.ev
    if d.grading == "off" or d.grading == "game" then cfg.grading = d.grading end
    return true
end
if not load_settings() then save() end                      -- the first start: a file with the defaults

local function camera_object()
    local cam = sdk.get_primary_camera()
    return cam and cam:call("get_GameObject") or nil
end
local function part(go, type_name) return go:call("getComponent(System.Type)", sdk.typeof(type_name)) end

local function tint(go, enabled)
    local ctl, ldr = part(go, "app.ColorCorrectController"), part(go, "via.render.LDRPostProcess")
    local cc = ldr and ldr:call("get_ColorCorrect") or nil
    if ctl then ctl:call("set_Enabled", enabled) end
    if cc then cc:call("set_Enabled", enabled) end
end

local function apply()
    local go = camera_object()
    if not go then return end
    local tm = part(go, "via.render.ToneMapping")
    if not tm then return end
    local id = go:get_address()
    if id ~= base_go then base_go, base_ev, wrote, tint_off = id, tm:call("get_EV"), false, false end   -- a new camera (a load)
    if cfg.on then
        tm:call("setAutoExposure", AE_DISABLE)
        tm:call("set_EV", cfg.ev)
        wrote, writes = true, writes + 1
    elseif wrote then
        tm:call("setAutoExposure", AE_ENABLE)
        if base_ev then tm:call("set_EV", base_ev) end
        wrote = false
    end
    if cfg.on and cfg.grading == "off" then tint(go, false); tint_off = true
    elseif tint_off then tint(go, true); tint_off = false end
end

local controller = sdk.find_type_definition("app.ToneMapController")
local late_update = controller and controller:get_method("lateUpdate")
if late_update then
    sdk.hook(late_update, function(args) end, function(retval) pcall(apply); return retval end)
    log.info(TAG .. " ready: writing after app.ToneMapController.lateUpdate")
else
    log.warn(TAG .. " app.ToneMapController.lateUpdate was not found: nothing is written")
end

local frame = 0
re.on_frame(function()
    frame = frame + 1
    if frame % 120 == 0 then load_settings() end
end)

re.on_draw_ui(function()
    if not imgui.tree_node("RE8: both eyes the same") then return end
    local c1, on = imgui.checkbox("On (off = the game's own, to compare)", cfg.on)
    if c1 then cfg.on = on; save() end
    local c2, ev = imgui.slider_float("Exposure (higher = darker)", cfg.ev, 0.0, 12.0, "%.2f")
    if c2 then cfg.ev = ev; save() end
    local c3, off = imgui.checkbox("Per-area colour tint off", cfg.grading == "off")
    if c3 then cfg.grading = off and "off" or "game"; save() end
    imgui.text(string.format("the game's own base EV %s, %d frames written", base_ev and string.format("%.2f", base_ev) or "?", writes))
    imgui.tree_pop()
end)
