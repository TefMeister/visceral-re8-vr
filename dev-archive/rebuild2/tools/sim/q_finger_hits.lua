-- q_finger_hits.lua (probe.py file): which filter makes a ray and a swept ball from a fingertip find the floor (RE8-164, 2026-12-16)
local sys = sdk.get_native_singleton("via.physics.System")
local td = sdk.find_type_definition("via.physics.System")
local m_sphere = td:get_method("castSphere(via.Sphere, via.vec3, via.vec3, via.physics.FilterInfo, via.physics.ShapeCastResult)")
local m_sphere6 = td:get_method("castSphere(via.Sphere, via.vec3, via.vec3, System.UInt32, via.physics.FilterInfo, via.physics.ShapeCastResult)")
local m_ray = td:get_method("castRay(via.physics.CastRayQuery, via.physics.CastRayResult)")
local p = re8vr.player:call("get_Transform"):call("getJointByName", "L_IndexF3"):call("get_Position")
local b = Vector3f.new(p.x, p.y - 2.5, p.z)
local out = { string.format("fingertip at height %.2f", p.y), "wall layer global = " .. tostring(rawget(_G, "__visceral_wall_layer")) }
local q = sdk.create_instance("via.physics.CastRayQuery"):add_ref(); local r = sdk.create_instance("via.physics.CastRayResult"):add_ref()
local res = sdk.create_instance("via.physics.ShapeCastResult"):add_ref()
-- the swept ball's middle is an OFFSET from the path (measured: a middle at the joint tested twice as far from the origin)
local function ball(pp, rad) local s = ValueType.new(sdk.find_type_definition("via.Sphere")); s:write_float(0, 0.0); s:write_float(4, 0.0); s:write_float(8, 0.0); s:write_float(12, rad); return s end
for layer = 0, 12 do
  q:call("setRay(via.vec3, via.vec3)", p, b); q:call("clearOptions"); q:call("enableAllHits"); q:call("enableNearSort")
  local fi = q:call("get_FilterInfo"); fi:call("set_Group", 0); fi:call("set_MaskBits", 0xFFFFFFFF & ~1); fi:call("set_Layer", layer); q:call("set_FilterInfo", fi)
  m_ray:call(sys, q, r)
  local nr = r:call("get_NumContactPoints") or 0
  local f2 = sdk.create_instance("via.physics.FilterInfo"):add_ref(); f2:call("set_Group", 0); f2:call("set_MaskBits", 0xFFFFFFFF & ~1); f2:call("set_Layer", layer)
  res:call("clear"); m_sphere:call(sys, ball(p, 0.008), p, b, f2, res); local ns = res:call("get_NumContactPoints") or 0
  res:call("clear"); m_sphere:call(sys, ball(p, 0.008), p, b, fi, res); local ns2 = res:call("get_NumContactPoints") or 0
  local ns6 = -1
  if m_sphere6 then res:call("clear"); m_sphere6:call(sys, ball(p, 0.008), p, b, 0, fi, res); ns6 = res:call("get_NumContactPoints") or 0 end
  local extra = ""
  if ns2 > 0 then local c = res:call("getContactPoint(System.UInt32)", 0); local go = c:call("get_GameObject"); extra = string.format(" ball stops %.2f m down", p.y - c:get_field("Position").y) end
  if nr > 0 then extra = extra .. string.format(" ray hits %.2f m down", p.y - r:call("getContactPoint(System.UInt32)", 0):get_field("Position").y) end
  if nr + ns + ns2 + math.max(ns6, 0) > 0 then out[#out + 1] = string.format("layer %d: ray %d, ball(new filter) %d, ball(the ray's filter) %d, ball(6 args) %d%s", layer, nr, ns, ns2, ns6, extra) end
end
return table.concat(out, " | ")
