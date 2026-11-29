-- visceral_re8_ease.lua -- rebuild 2 (2026-11-29, RE8-098): the body's place is held and then eased out when a
-- scene starts, and eased back in when it ends, instead of snapping.
--
-- Tefa, the slide down the hill in the prologue, b193: "the 4-5 frame body seen from behind came back at the
-- sliding part of the introduction, right when it throws the view, instead of moving it smoothly like after a
-- vault". Measured (walk file 2026-11-29 23:22, n=1; the cut-out: dev-archive/recon/2026-11-29-slide-start/):
--   the picture the slide's event starts, the neck goes from 18.8 to 5.6 cm behind the eyes (the hip moves 16 cm
--   in the player's own space on that picture: the body's place going);
--   two pictures later another 7.5 cm (the hip does not move: that one is the VIEW; the bridge's camera glide
--   takes it, see B.camera_pre there), leaving the neck 1 cm IN FRONT of the eyes;
--   it stays there for 0.38 s, then the event's own move takes it to 44 cm behind within 0.35 s.
-- Why the first [read, RE8VR.cpp update_body_ik]: while the loader's cutscene flag is up it sets the leg solver's
-- centre offset (what places the body under the headset) to zero, at once.
--
-- What this file is: the sum only. It keeps ONE number, how much of the body's place still stands (1 = all of it,
-- as in play; 0 = none, the loader's zero), moves it with time, and hands back the share to use. It touches
-- nothing of the game: the bridge (visceral_re8_bridge.lua, event_ease) reads the offset and writes the share of
-- it. So this file also runs outside the game: tools/easetest.lua runs THIS file against the recorded slide.
--
-- The numbers (bodyplace.json, read by the bridge every few seconds):
--   "event_hold_s"       how long the place stands in full after a scene starts. 0.35.
--   "event_ease_s"       how long it then takes to go. 0.5. BOTH 0 = off, the snap as before.
--                        Why a hold: an ease from the first picture (the first thought, 0.3 s) only moves the same
--                        view to a third of a second later, and even 1.2 s leaves the neck within 9 cm: the body
--                        has to stay back until the event's own move starts [verified-numerically 2026-11-29,
--                        tools/easetest.lua, on the one recorded slide].
--   "event_ease_back_s"  how long it takes to come back when the scene ends. 0 = off. 0.3: a first number, the
--                        recorded end is small (16 -> 5.6 -> 13 cm) and says nothing about what is right.
-- NOT established: all of it in the headset; that 0.35 s suits any scene but this slide. Never run in the game.

local E = { hold_s = 0.35, start_s = 0.5, back_s = 0.3, k = 1.0 }
_G.__visceral_re8_ease = E

local GAP_S = 0.25               -- no call for this long: whatever was being eased is over
local last_t, last_play_t, was_scene, scene_t = nil, nil, false, nil

local function shape(k)          -- slow at both ends
    if k <= 0.0 then return 0.0 end
    if k >= 1.0 then return 1.0 end
    return k * k * (3.0 - 2.0 * k)
end

-- Once per picture, from the bridge's camera step. in_scene: a real scene runs (the loader has just zeroed the
-- body's place); false: play (the bridge has just placed the body). now: seconds.
-- Gives back: the share of the body's place to use (0..1), and true on the picture a scene begins.
function E.step(in_scene, now)
    local gap = last_t and (now - last_t) or 0.0
    local dt = last_t and math.min(0.1, math.max(0.0005, gap)) or 0.011
    last_t = now
    local began = in_scene and not was_scene
    was_scene = in_scene
    if gap > GAP_S then E.k = in_scene and 0.0 or 1.0 end
    if in_scene then
        if began then
            scene_t = now
            -- nothing was placed right before (a load, the headset just put on): there is nothing to ease from
            if last_play_t == nil or now - last_play_t > GAP_S then E.k = 0.0 end
        end
        if E.hold_s <= 0.0 and E.start_s <= 0.0 then
            E.k = 0.0
        elseif scene_t == nil or now - scene_t >= E.hold_s then
            if E.start_s <= 0.0 then E.k = 0.0 else E.k = math.max(0.0, E.k - dt / E.start_s) end
        end
    else
        if E.back_s <= 0.0 then E.k = 1.0 else E.k = math.min(1.0, E.k + dt / E.back_s) end
        last_play_t = now
    end
    return shape(E.k), began
end

-- for the test: as if the script had just started
function E.reset()
    E.k, last_t, last_play_t, was_scene, scene_t = 1.0, nil, nil, false, nil
end

if log ~= nil then log.info("[visceral-re8-ease] loaded") end
return E
