// solids.h -- rebuild 2 (2026-12-22, RE8-219 step F and RE8-238): SOLID SHAPES THE HANDS STOP AT, on the BODY and in the WORLD.
// Tefa: categories "torso, left thigh and so on for every section of the body"; and "collision spheres that can be placed
// and manipulated into the game world, like hand placed on walls and window sills, hand rails and so on and the game will
// remember them".
//
// solids.json (the app's Spheres tab writes it; read again within a twentieth of a second of a change):
//   { "show": true, "sel": <the picked one>, "node": <its picked node, -1 = none>, "spheres": [ { "name", "on": "<a joint
//     of the body: Spine_2, L_Thigh ...>" or "world", "x","y","z" (metres: in the joint's own axes from the joint; for
//     "world" metres from "wx","wy","wz", the place in the game world where it was made), "r", "len" (metres, 0 = a ball), "yaw","pitch" (degrees: its line, 0 / 0 = the
//     frame's z), "rgb": [r,g,b] (optional), "nodes": [ { "x","y","z" (from its middle, the frame's axes), "r" } ] } ] }
// A world shape counts and is drawn only within NEAR_M of the player. Drawn WITH depth (what stands out of cloth shows).
// Each hand is one ball here (HAND_R_M round the palm's middle): wall.cpp adds push_out() to its own push, hand wall on or
// off, so a hand rests on a shape instead of passing through. Switch "solids" in off.txt. [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "fingermath.h"
#include <string>

namespace vr8::solids {
constexpr int MAX = 96;          // tubes at once, nodes counted (pool.h SOLID_COUNT)
constexpr float HAND_R_M = 0.035f;
void place();                                          // PrepareRendering post, before wall::pose(): the shapes of this frame
fingermath::V push_out(fingermath::V centre, float r); // how far a ball there must move to be outside every shape
std::string state_json();                              // ,"solids":{...}
} // namespace vr8::solids
