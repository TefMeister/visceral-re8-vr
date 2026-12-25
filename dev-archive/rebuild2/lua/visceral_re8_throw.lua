-- visceral_re8_throw.lua -- rebuild 2 (2026-12-25, RE8-262): WHAT THROWS A BOMB.
--
-- Tefa, 2026-12-25: "RG takes it out, RT held and released mid throw throws it."
--   the right GRIP     only draws a throwable and puts it back at its holster (native/src/holsters.cpp): with one in hand it is
--                      never the game's aim and never the throw
--   the right TRIGGER  held = the arm is wound up (the game is handed its aim button, what the grip gave it until b310, so
--                      the throw itself runs exactly as it did), let go = the throw, with the hand's own speed at that moment
-- The trigger itself is never handed to the game while a throwable is in hand.
--
-- A press only counts when it BEGAN with this throwable in the hand and no screen of the game open: a trigger still held from
-- the gun before it, or let go behind the case, throws nothing.
--
-- This file is the rule only: it reads and writes nothing of the game. re8_vr.lua asks it twice a frame: step() where the
-- pad is made up, take() in the throwable's own late update. So it runs outside the game too: tools/throwtest.lua.

local T = { state = "none", of = nil, let_go_at = nil }
_G.__visceral_throw = T

T.KEEP_S = 0.25      -- a release not used by the throwable's update within this long is dropped (a screen came up, a hitch)

-- bomb: a number that says which throwable is in the hand (its address), nil = none; down: the right trigger; closed: the hands
-- are not the player's or a screen is open. Hands back true while the arm is wound up.
function T.step(bomb, down, closed, now)
    if bomb == nil or closed then
        T.state, T.of, T.let_go_at = "none", nil, nil
        return false
    end
    if T.of ~= bomb then T.state, T.of, T.let_go_at = "none", bomb, nil end
    if T.state == "none" then
        if not down then T.state = "ready" end
    elseif T.state == "ready" then
        if down then T.state = "held" end
    elseif not down then
        T.state, T.let_go_at = "ready", now
    end
    return T.state == "held"
end

-- true once for each release: this throwable is thrown now
function T.take(bomb, now)
    local at = T.let_go_at
    if at == nil or bomb == nil or bomb ~= T.of then return false end
    T.let_go_at = nil
    return now - at <= T.KEEP_S
end

-- one of the game's own screens is up, or the Duke's shop: a trigger let go behind it throws nothing (seen 2026-12-25: with the shop up
-- the bomb flew). The same two answers native/src/ready.cpp goes by; the shop's own flag, since its wall is a model and no drawn screen.
function T.screen_open()
    local ok, up = pcall(function()
        local gui = sdk.get_managed_singleton("app.GUIManager")
        return gui ~= nil and (gui:get_field("exclusiveArrayLastIndex") > 0 or gui:call("get_isEnableShopEventFlow") == true)
    end)
    return ok and up or false
end

-- the throwable in the hand as that number, nil = none (the game's own type says what is one: bombs and mines)
function T.address_of(weapon)
    if weapon == nil then return nil end
    local ok, at = pcall(function()
        if not weapon:get_type_definition():is_a("app.WeaponThrowableCore") then return nil end
        return weapon:get_address()
    end)
    return ok and at or nil
end

if log ~= nil then log.info("[visceral-re8-throw] loaded: a throwable is thrown by the right trigger, let go") end
return T
