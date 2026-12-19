-- q_hands_draw.lua -- TEST ONLY (2026-12-19, RE8-198): Ethan's two hand meshes drawn or not (DRAW = true / false), so the
-- gun's collision shapes can be measured where the hands cover the gun. probe.py swaps DRAW in.
local DRAW = true --[[DRAW]]
local v = rawget(_G, "re8vr"); local p = v and v.player; if not p then return "no player" end
local tf = p:call("get_Transform"); local c = tf:call("get_Child"); local n, done = 0, {}
while c and n < 80 do
  local go = c:call("get_GameObject"); local nm = go:call("get_Name")
  if nm == "pl1000HandR" or nm == "pl1000HandL" then
    go:call("set_DrawSelf", DRAW); done[#done+1] = nm .. "=" .. tostring(go:call("get_DrawSelf"))   -- the mesh's DrawDefault did not hide it
  end
  c = c:call("get_Next"); n = n + 1
end
return table.concat(done, " ")
