// fireclip.h -- rebuild 2 (2026-12-09, RE8-110, design note 2026-12-09 section 4, step a): FIRE ON THE TIMELINE.
//
// Tefa, 2026-12-06: "a FIRE animation button and slider for the shooting animation with all guns, from the start of trigger
// pull to the end of the muzzle flash dissapearing - and the slide movement in between where it applies, same for recoil
// kick, to make sure that hands ride the gun all the way through the recoil animation". 2026-12-09: "11 yes".
//
// What the running game showed (note 2026-12-09 section 2, the LEMI): the trigger starts, in the same frame, the gun's own
// clip on the gun object's motion layer 0 (idle id 5 -> id 1, 42 frames) and the body's on layers 1, 2, 9, 10 (2422) with
// layer 8 -> 3000. Speed 0 and the frame written every frame held it for 15.7 s; the game never left it.
//
// AS BUILT (step a): the app (Enhanced VR Presence, evp.json) says
//   "fire": true, "fire_seq": n    ARMED for the next shot (a new n arms again). At the monitor the app taps the robot's
//                                  trigger itself; in the headset the player's own trigger is the shot.
//   "fire_frame": f                the frame to hold (0 .. the clip's last), the app's slider
//   "fire": false                  LET GO: every held layer gets its own speed back and the clip runs out
// The moment the gun's layer 0 changes clip while armed, that clip is HELD (speed 0, frame f, every frame) together with
// every body layer whose clip changed in the same few frames: the clip is found by itself for every gun, nothing typed in.
// The game leaving the clip (a swap, a cutscene) ends the hold. Nothing is held while not armed.
// What it says back (evp_state.json "fire"): idle / armed / held, the clip's id and length, the frame, the body layers held.
//
// Not in step a: PLAY SLOW and the muzzle flash (step b), the recoil kick keys (step c). Runs at UpdateBehavior pre (the
// motion is worked out after, at UpdateMotion, from the frame written here). It writes no joint and makes nothing; the
// layers' speed and frame are the clip's own playback, not a request to start anything (rule 5 untouched).
// Switch "fireclip" in off.txt. [compile-verified 2026-12-09]
#pragma once
#include "base.h"

#include <string>

namespace vr8::fireclip {

void frame();               // UpdateBehavior pre, after puppet::frame()
std::string state_json();   // ",\"fire\":{...}" for the app's state file
// 2026-12-11 (kick.h): a shot's clip is on the gun now (playing, slowed or held by FIRE): the frame it stands on. The
// gun's firing clip is the one FIRE held, else the clip that started on the gun within TRIGGER_S of the trigger going down.
bool shot(float& frame);

} // namespace vr8::fireclip
