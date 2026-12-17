// puppet.h -- rebuild 2 (2026-12-05, RE8-107 step 1: Enhanced VR Presence, the proof): PUPPET MODE and THE FLY SWITCH.
//
// Tefa, 2026-12-05: "button press puts the player hands on the very first frame of the animation - for example the
// very bottom of the mag insert where every next frame pushes it further into the chamber. and the slider ends with
// the animation's last frame and i can move through the animation frame by frame or by moving the slider".
// Design: modding-notes/2026-12-05-enhanced-vr-presence-design.md, section 3; plan: 2026-12-05b.
//
// PUPPET MODE: the LEFT hand is placed by a move's pose instead of by its controller, ON ONLY WHILE THE APP SAYS SO.
// The app (Enhanced VR Presence, a desktop window) rewrites evp.json in the data folder twice a second; a file older
// than STALE_S means the app is gone, and the hand is the controller's again without anybody doing anything.
//
// WHERE THE HAND ENTERS: the parts that used to read the left controller themselves ask here first:
//   leftgrip.cpp   the hand's place for the zones (real_left), the hand's target as it came (lp, lq), the left grip
//   reload.cpp     the left grip, the hand that carries a magazine, the pull's controller (through leftgrip)
// and with puppet off every one of them gets the controller exactly as before. So the dock, the zones, the magazine
// and (later) collision run the same code on a puppet hand as on a worn one; only the hand's source differs.
// The hand itself is drawn by one more ask to the joint writer (Owner::Puppet), after the dock's and the reload's:
// a docked hand is the dock's, a pulled magazine's hand the reload's, as with a controller.
//
// WHAT THE APP CAN SAY (evp.json):
//   "puppet": true        the left hand is the app's
//   "lg": true            the left grip is held
//   "pose": [x y z qx qy qz qw]   the hand's IK target in the gun's own space (the proof: a pose a robot hand had), or
//   "move": "mag-insert", "step": 0..steps    a track of tracks.json (per gun number): the carried magazine's place
//                         on KEY FRAMES ("keys": [{"at", "pos"}], straight between neighbours; step 2b, 2026-12-06;
//                         the old "start" / "end" = keys at 0 and "steps"), metres from its seat in the gun's own axes;
//                         the hand is where it holds that magazine (reload.h works that out from its own hold)
//   "zone": "mag"         (step 2c, 2026-12-06) the left hand on that zone of the gun in hand (the Grip Zones window's row
//                         names): the hand's controller point at the zone's middle, the hand turned as it was when the zone
//                         was picked; with "lg" and a kept hold for that part the dock takes it (leftgrip.h), so the hand
//                         sits where it would in play. Wins over "move"; "pose" wins over both.
//   "cmd": "take" | "letgo", "cmd_seq": n    run once per new n: the magazine into the puppet hand / seated again
//   "fly": true           THE FLY SWITCH: the head does not move the body (the app flies the simulator's head as a
//                         camera). It goes to the scripts through the bridge (S_FLY); they hold the room step, the
//                         body's place, lean, crouch and turn where they were.
// WHAT THE MOD SAYS BACK (evp_state.json, four times a second): the gun, the magazine's state, the dock, where the
// left hand's target is in the gun's space, and the places of both hands, the gun, the magazine, the body and the
// camera in the world: what the fly test and the puppet = real proof read.
//
// Switch "puppet" in off.txt (the whole part: no puppet, no fly switch, no state file).
// [compile-verified 2026-12-05]
#pragma once
#include "base.h"

#include <string>
#include <vector>

namespace vr8::puppet {

void frame();          // UpdateBehavior pre, after gun::refresh(): the app's file, the commands, the fly switch
void pose();           // PrepareRendering post, BEFORE the hand parts: measures the controller (off) or asks for the hand (on)
void after_flush();    // after the joint writer: the state file

bool on();             // the left hand is the app's this frame
bool lg();             // the app's left grip (meant only while on())
bool left_target(Vec3& p, Quat& q);     // the left hand IK's target in the world, now (false = not on)
bool left_controller(Vec3& world);      // where a controller holding that hand would be (false = not on)
bool fly();            // the fly switch is on
// 2026-12-09 (RE8-110, fireclip.h): FIRE on the timeline, read from the same file whether puppet is on or not
bool fire_on();        // the app is there and says "fire": true
int fire_seq();        // +1 at every FIRE press (arms for the next shot)
float fire_frame();    // the frame of the shot's clip to hold
float fire_slow();     // 2026-12-11: PLAY SLOW in percent (5..99): the next shot runs slowed instead of held; 0 = held

// 2026-12-06 (RE8-105, Tefa: "a key i can put on the slider, where after that point in the animation, it gets finished
// automatically, even if the player lets go"): a move's track for PLAY, the gun in hand's, as tracks.json has it now.
// "finish": the step from which the game finishes the move by itself (the app's FINISH FROM HERE); -1 = none.
struct TrackView { int steps = 0; float finish = -1.0f; bool ok = false; float travel = 0.0f; };   // travel: a part move's own length, metres (0 = the mod's)
TrackView track_view(const char* move);
Vec3 track_point(const char* move, float step);                  // the part's place at a step, metres from its seat (gun axes)
float track_nearest(const char* move, const Vec3& off, float& dist_m);   // the step whose place is nearest `off`

// 2026-12-14 (RE8-140, partmove.h): a PART's move (the slide's "rack"): its keys are THE HAND'S PLACE ON THE PART.
//   track_hand:  the keys' "pos" (metres, the gun's axes) and "rot" (degrees about the gun's x y z) at a step: straight
//                between neighbours, the turn the shortest way; false = no such move (then: none, the hand rides rigidly)
//   track_keys:  every key's frame, in order (handpose.cpp looks for a pose file per key)
//   part_step:   the app holds the hand on a zone AND names a move with it: that zone's row, the move, its step
bool track_hand(const char* move, float step, Vec3& pos, Quat& rot);
void track_keys(const char* move, std::vector<int>& frames);
bool part_step(std::string& zone, std::string& move, float& step);
Vec3 near_dir();   // HAND APPROACH: the side the app said (the gun's axes; zero = none said, the gun's left is used)
// 2026-12-16 (RE8-150): the app shows a spot's pose on a hand wherever that hand is (evp.json "show_spot": {"hand": "l" |
// "r", "spot": "<name>"}); side 0 = left, 1 = right. false = it shows none for that hand (or the app is gone).
bool show_spot(int side, std::string& spot);
bool move_step(std::string& move, float& step);   // the app's move and step while the hand is on a move with no zone (the magazine's)

} // namespace vr8::puppet
