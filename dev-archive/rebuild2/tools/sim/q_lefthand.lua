-- q_lefthand.lua -- TEST ONLY (2026-12-19, RE8-200): the left hand's joints as drawn, in the gun's own frame (mm), and the
-- wrist's turn in the gun's frame: where the hand really sits on the gun, for placing it by numbers.
local v = rawget(_G, "re8vr"); local p = v and v.player; if not p then return "no player" end
local gun = nil
for _, t in ipairs({ "app.PlayerUpdaterFPS", "app.PlayerUpdater" }) do
  local ok, up = pcall(function() return p:call("getComponent(System.Type)", sdk.typeof(t)) end)
  if ok and up and not gun then local pg = up:call("get_playerGun"); local w = pg and pg:call("get_equipWeaponObject"); gun = w and (w:get_field("<owner>k__BackingField") or w:call("get_GameObject")) end
end
if not gun then return "no gun" end
local gt = gun:call("get_Transform"); local gp, gq = gt:call("get_Position"), gt:call("get_Rotation"); local inv = gq:conjugate()
local tf = p:call("get_Transform"); local out = {}
for _, n in ipairs({ "L_Hand", "L_IndexF1", "L_IndexF2", "L_IndexF3", "L_MiddleF1", "L_MiddleF2", "L_MiddleF3", "L_Thumb1", "L_Thumb2", "L_Thumb3" }) do
  local j = tf:call("getJointByName", n)
  if j then
    local l = inv * (j:call("get_Position") - gp)
    local s = string.format("%-11s %7.1f %7.1f %7.1f", n, l.x * 1000, l.y * 1000, l.z * 1000)
    if n == "L_Hand" then local q = inv * j:call("get_Rotation"); s = s .. string.format("   turn in gun %.4f %.4f %.4f %.4f", q.x, q.y, q.z, q.w) end
    out[#out + 1] = s
  end
end
return table.concat(out, "\n")
