-- q_shotrec.lua -- TEST ONLY, through probe.py (2026-12-29, F-725): every joint of the gun in hand, its own local place and turn, each frame for
-- SECS seconds, as the GAME has it (read after the game's motion, before the mod's joint writer), with the gun's own clip (layer 0) and the
-- body's upper layer. Written to visceral_re8/shotrec.tsv. Run it, then pull the trigger.
local SECS, WHEN = 3.0 --[[SECS]], "LateUpdateBehavior"   -- "EndRendering" = as DRAWN, with the mod's own writes in
local v = rawget(_G, "re8vr"); local player = v and v.player; if not player then return "no player" end
local gun
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdater" }) do
    local ok, up = pcall(function() return player:call("getComponent(System.Type)", sdk.typeof(t)) end)
    if ok and up and not gun then
        local pg = up:call("get_playerGun"); local w = pg and pg:call("get_equipWeaponObject")
        gun = w and (w:get_field("<owner>k__BackingField") or w:call("get_GameObject"))
    end
end
if not gun then return "no gun" end
local list, names = {}, {}
for _, j in ipairs(gun:call("get_Transform"):call("get_Joints"):get_elements()) do list[#list + 1] = j:add_ref(); names[#names + 1] = j:call("get_Name") end
local function layer(go, i) local ok, l = pcall(function() return go:call("getComponent(System.Type)", sdk.typeof("via.motion.Motion")):call("getLayer", i) end); return ok and l or nil end
local function clip(l) if not l then return "-\t-" end local ok, s = pcall(function() return string.format("%d\t%.1f", l:call("get_MotionID"), l:call("get_Frame")) end); return ok and s or "-\t-" end
local rec = { rows = {}, t0 = os.clock(), done = false }
_G.shotrec = rec
re.on_application_entry(WHEN, function()
    if rec.done or _G.shotrec ~= rec then return end
    local t = os.clock() - rec.t0
    if t > SECS then
        rec.done = true
        local f = io.open("visceral_re8/shotrec.tsv", "w")
        f:write("t\tgunclip\tgunframe\tbodyclip\tbodyframe"); for _, n in ipairs(names) do f:write("\t" .. n) end f:write("\n")
        f:write(table.concat(rec.rows, "\n")); f:close(); return
    end
    local r = { string.format("%.4f", t), clip(layer(gun, 0)), clip(layer(player, 1)) }
    for _, j in ipairs(list) do
        local p, q = j:call("get_LocalPosition"), j:call("get_LocalRotation")
        r[#r + 1] = string.format("%.5f %.5f %.5f %.5f %.5f %.5f %.5f", p.x, p.y, p.z, q.x, q.y, q.z, q.w)
    end
    rec.rows[#rec.rows + 1] = table.concat(r, "\t")
end)
return "recording " .. #names .. " joints of " .. gun:call("get_Name") .. ": " .. table.concat(names, " ")
