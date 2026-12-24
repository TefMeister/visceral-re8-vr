// boltright.h -- rebuild 2 (2026-12-22, RE8-223; the old build's rack_right.cpp, read in
// engine-research/inbox/2026-12-22-reader-old-bolt-eject-throw.md section 2): THE RIGHT HAND WORKS THE BOLT.
//
// Tefa, 2026-11-01 (worn once, b025: "really cool! it works"): on a bolt-action rifle the LEFT hand holds the front
// (LG) and LT; a fresh press of RG then sends the right hand from the grip to the bolt. Meanwhile:
//   the rifle   is carried by the LEFT controller, trailing it slowly ("not freeze in place, but very slow to move"),
//               FOLLOW_S to cover 63 % of the way; the left hand stays docked on the front the whole time
//   the hand    glides from the grip onto the bolt's joint in GLIDE_S and rides it: its lift, its travel
//   the bolt    is pulled by the RIGHT controller along the bolt's own line on the carried rifle. This file only
//               measures that (pull_u()); partmove.cpp owns the bolt's one number and its lift, as its third source
//   no shot     while the right hand is off the grip (rack.cpp: the bridge's S_BLOCK_FIRE)
//   no aim      RG is the game's aim button (the scope comes up, the view moves 8 cm forward); while LG + LT are on a
//               bolt gun's front, and while the hand is off the grip, it is not handed to the game (S_BLOCK_AIM)
//   the room    the rifle trails the left controller in the ROOM and the pull is measured there, so a step with the
//               stick (both controllers jump in the world) neither leaves the rifle behind nor pulls the bolt
// RG let go (or LT let go with the bolt at home): the hand glides back to the grip (GLIDE_S), then the rifle and the
// hand ease back onto the right controller over HANDOVER_S ("0.20 throws the gun a little"). LG let go in the middle:
// the same in DROP_S. A rack with no shot before it is only looks: rack.cpp counts a round only when one is due.
//
// REBUILD 2'S RULES: the gun's transform is written by the joint writer alone (jointwriter::carry_gun_now, at
// PrepareRendering post; nothing at BeginRendering, rule 1); the right hand through ask_hand_target (rule 3); the
// bolt's joint by partmove.cpp. The gun's own place on its parent is read at the take and put back at the end.
// Tuning without a rebuild: boltright.txt in the mod's data folder, five numbers: the hand's nudge on the bolt in the
// gun's axes x y z (cm), the palm (1) or the wrist (0) on the bolt, the hand turns with the bolt's lift 1 / 0.
// Switch "boltright" in off.txt. [verified-live 2026-12-25, simulator, robot; note 2026-12-24c]
#pragma once
#include "base.h"

#include <string>

namespace vr8::boltright {

void carry();                       // PrepareRendering post, BEFORE partmove::pose(): the buttons, the rifle carried
void hand();                        // ... AFTER partmove::pose(): the right hand's target on the bolt as pulled now
bool active();                      // the right hand is off the grip (or on its way back): no shot
// the right controller along the bolt's line on the carried rifle, metres (partmove.cpp's third source); false = the
// right hand is not on the bolt
bool pull_u(float& u);
bool gun(Vec3& p, Quat& q);         // the rifle as carried this frame; false = it is the right hand's (read its transform)
// leftgrip.cpp: the grip's frame the left hand docks in. While carried it is the grip ON THE CARRIED RIFLE, not the
// right hand's target (that one is on the bolt). Leaves p, q alone and says false when not carried.
bool gun_hand(Vec3& p, Quat& q);
std::string state_json();           // for evp_state.json: ,"boltright":{"phase":"on","k":1.00,...}

} // namespace vr8::boltright
