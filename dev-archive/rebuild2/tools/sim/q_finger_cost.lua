-- q_finger_cost.lua (probe.py file): RE8-164's first measurement (2026-12-16). Do the engine's sphere tests answer in
-- Village, and what do 30 of them cost? For each of the 30 finger joints: a small ball swept 2 m straight down from the
-- joint (castSphere: the floor must stop it) and the nearest surface to a 10 cm ball at the joint (closestSphere).
-- Times REPS rounds of each with the engine's clock; compares with the same number of plain rays. Changes nothing.
local REPS = 200
local LAYER = rawget(_G, "__visceral_wall_layer") or 0
local sys = sdk.get_native_singleton("via.physics.System")
local td = sdk.find_type_definition("via.physics.System")
local m_sphere = td:get_method("castSphere(via.Sphere, via.vec3, via.vec3, via.physics.FilterInfo, via.physics.ShapeCastResult)")
local m_closest = td:get_method("closestSphere(via.Sphere, System.UInt32, via.physics.FilterInfo, via.physics.ShapeClosestResult)")
local m_ray = td:get_method("castRay(via.physics.CastRayQuery, via.physics.CastRayResult)")
local out = { "methods: castSphere " .. tostring(m_sphere ~= nil) .. ", closestSphere " .. tostring(m_closest ~= nil) .. ", castRay " .. tostring(m_ray ~= nil) }
if not (m_sphere and m_closest and m_ray) then return table.concat(out, " | ") end

local player = re8vr and re8vr.player or nil
if not player then return "no player (re8vr.player)" end
local tf = player:call("get_Transform")
local names = {}
for _, side in ipairs({ "L_", "R_" }) do
  for _, f in ipairs({ "IndexF1", "IndexF2", "IndexF3", "MiddleF1", "MiddleF2", "MiddleF3", "RingF1", "RingF2", "RingF3", "PinkyF1", "PinkyF2", "PinkyF3", "Thumb1", "Thumb2", "Thumb3" }) do names[#names + 1] = side .. f end
end
local pts = {}
for _, n in ipairs(names) do local j = tf:call("getJointByName", n); if j then pts[#pts + 1] = j:call("get_Position") end end
out[#out + 1] = #pts .. " finger joints found"

local filter = sdk.create_instance("via.physics.FilterInfo"):add_ref()
filter:call("set_Group", 0); filter:call("set_MaskBits", 0xFFFFFFFF & ~1); filter:call("set_Layer", LAYER)
local cast_res = sdk.create_instance("via.physics.ShapeCastResult"):add_ref()
local close_res = sdk.create_instance("via.physics.ShapeClosestResult"):add_ref()
local function ball(p, r)
  local s = ValueType.new(sdk.find_type_definition("via.Sphere"))
  s:write_float(0x0, 0.0); s:write_float(0x4, 0.0); s:write_float(0x8, 0.0); s:write_float(0xc, r)   -- the ball's middle is an OFFSET from the path (q_finger_hits.lua)
  return s
end

-- one round first, guarded: does each call answer at all, and with what
local p0 = pts[3]
local ok1, e1 = pcall(function()
  cast_res:call("clear")
  m_sphere:call(sys, ball(p0, 0.008), p0, Vector3f.new(p0.x, p0.y - 2.0, p0.z), filter, cast_res)
end)
local n1 = ok1 and (cast_res:call("get_NumContactPoints") or 0) or -1
out[#out + 1] = "castSphere: " .. (ok1 and ("answered, " .. n1 .. " contact(s)") or ("FAILED " .. tostring(e1)))
if ok1 and n1 > 0 then
  local c = cast_res:call("getContactPoint(System.UInt32)", 0)
  local cp = c:get_field("Position"); local cn = c:get_field("Normal")
  out[#out + 1] = string.format("the ball stopped %.1f cm under the fingertip (normal %.2f %.2f %.2f)", (p0.y - cp.y) * 100, cn.x, cn.y, cn.z)
end
local ok2, e2 = pcall(function()
  close_res:call("clear")
  local s = ball(p0, 0.10); s:write_float(0x0, p0.x); s:write_float(0x4, p0.y); s:write_float(0x8, p0.z)   -- closestSphere: the ball's middle is its place in the world
  m_closest:call(sys, s, 0, filter, close_res)
end)
local n2 = ok2 and (close_res:call("get_NumContactPoints") or 0) or -1
out[#out + 1] = "closestSphere (10 cm ball): " .. (ok2 and ("answered, " .. n2 .. " contact(s)") or ("FAILED " .. tostring(e2)))
if ok2 and n2 > 0 then
  local c = close_res:call("getContactPoint(System.UInt32)", 0)
  local cp = c:get_field("Position")
  out[#out + 1] = string.format("nearest surface %.1f cm from the joint", math.sqrt((cp.x - p0.x) ^ 2 + (cp.y - p0.y) ^ 2 + (cp.z - p0.z) ^ 2) * 100)
end

-- the cost: REPS rounds over every joint
local function timed(f)
  local t0 = os.clock()
  for _ = 1, REPS do for i = 1, #pts do f(pts[i]) end end
  return (os.clock() - t0) * 1000.0 / REPS            -- ms for one round of all joints
end
if ok1 then
  local balls = {}
  out[#out + 1] = string.format("castSphere x%d: %.3f ms a round", #pts, timed(function(p) m_sphere:call(sys, ball(p, 0.008), p, Vector3f.new(p.x, p.y - 0.15, p.z), filter, cast_res) end))
end
if ok2 then
  out[#out + 1] = string.format("closestSphere x%d: %.3f ms a round", #pts, timed(function(p) local s = ball(p, 0.03); s:write_float(0x0, p.x); s:write_float(0x4, p.y); s:write_float(0x8, p.z); m_closest:call(sys, s, 0, filter, close_res) end))
end
local q = sdk.create_instance("via.physics.CastRayQuery"):add_ref(); local r = sdk.create_instance("via.physics.CastRayResult"):add_ref()
q:call("clearOptions"); q:call("enableAllHits"); q:call("enableNearSort")
local fi = q:call("get_FilterInfo"); fi:call("set_Group", 0); fi:call("set_MaskBits", 0xFFFFFFFF & ~1); fi:call("set_Layer", LAYER); q:call("set_FilterInfo", fi)
out[#out + 1] = string.format("castRay x%d: %.3f ms a round", #pts, timed(function(p) q:call("setRay(via.vec3, via.vec3)", p, Vector3f.new(p.x, p.y - 0.15, p.z)); m_ray:call(sys, q, r) end))
out[#out + 1] = string.format("empty loop x%d (the script's own cost): %.3f ms a round", #pts, timed(function(p) local s = ball(p, 0.008) end))
return table.concat(out, " | ")
