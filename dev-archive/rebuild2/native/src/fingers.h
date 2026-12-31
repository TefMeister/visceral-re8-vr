// fingers.h -- rebuild 2 (2026-11-26): an empty hand's fingers stay still.
//
// Tefa (2026-11-26, the bare base): "hands animate open/close again when moving with an empty hand, both hands do
// it". The game's walk motions move the fingers; in VR the hands are the player's own, so the fingers flap.
//
// What it does: per hand, once the player has stood still for REST_STILL_S with that hand empty, the fingers'
// local rotations are read ONCE (the "rest" pose, the game's own standing fingers). From then on, while that hand
// is empty and the hands are the player's (ready.h), those rotations are asked of the joint writer every frame.
// It stands down by itself for a cutscene, the game's own arms (Rose), a resting controller, and for the right
// hand while it holds a weapon. A new player object starts from nothing (rule 7).
//
// 2026-12-29 (RE8-228): with nothing in the hands at all the fingers drift slowly (fingersway.h; switch fingersway). b178's other half, the grip of a
// shot just fired kept on the gun, is not here: measured, the fingers on a gun stay put by themselves, after a shot and while walking.
//
// 2026-12-31 (RE8-274, handed.h): with the gun hung on the left hand that one takes the grip the game gives the right one, mirrored, and the right
// one is an empty hand; the skeleton's two hands are each other's exact mirror [measured 2026-12-30, q_mirror_joints.lua].
//
// It writes no joint itself (rule 3) and makes nothing (rule 4). Its switch in off.txt: fingers.
#pragma once
#include <string>

namespace vr8::fingers {

void pose();      // post-PrepareRendering, before the joint writer's flush
std::string state_json();   // ,"fingers":{...}: how far the sway is in, 0..1
bool empty_hand_known();       // 2026-12-31 (RE8-274, handed.cpp): the left hand's own rest pose has been read (the right one can be its mirror)

} // namespace vr8::fingers
