// bridge.h -- rebuild 2 (design item 3): what the plugin cannot read itself comes in from Lua, nothing else.
//
// REFramework's plugin API gives C++ no VR state and none of praydog's `re8vr` flags (they live in his Lua-facing
// object). lua/visceral_re8_bridge.lua keeps ONE managed float array and writes the slots below at UpdateHID.
//
// How the plugin finds the array (new in rebuild 2: no hook, no "mailbox" method): the script writes the array's
// address and a random sentinel to reframework/data/visceral_re8/bridge.txt; the plugin reads the file, checks
// that the address is a live System.Single[] whose sentinel slot holds the same number, and only then reads from
// it. A file left by an earlier run fails that check. If the frame counter stops (the scripts were reset) the
// plugin lets go and reads the file again.
#pragma once

namespace vr8::bridge {

enum Slot : int {
    S_FRAME = 0,           // +1 every UpdateHID
    S_SENTINEL = 1,        // the random number also written to bridge.txt
    S_ACTIVE = 2,          // 1 = headset active AND controllers in use
    S_CUTSCENE = 3,        // re8vr.is_in_cutscene
    S_CAN_USE_HANDS = 4,   // re8vr.can_use_hands
    S_GAME_ARMS = 5,       // WRITTEN BY THE PLUGIN (gamearms.h): 1 = the game's own arms are showing (Rose carried)
    S_WEAPON = 6,          // 1 = re8vr.weapon is something (a gun or the knife in the right hand)
    S_TURN_OK = 7,         // 1 = in play, headset active, no cutscene: the yaws below are meant (bodyturn.h)
    S_TURN_STAMP = 8,      // +1 each time the script's camera step wrote the two yaws
    S_HEAD_YAW = 9,        // the head's flat yaw, radians, as the loader wrote it to the camera controller
    S_BASE_YAW = 10,       // the same with the headset's own turn taken out (changes only by the stick)
    S_MOVE_TURN = 11,      // WRITTEN BY THE PLUGIN: turn the left stick by this, radians (head - body); 0 = leave it
    S_LEFT_ASLEEP = 12,    // 1 = the left controller reports the position 0 0 0 (asleep): sleephands.h
    S_RIGHT_ASLEEP = 13,   // the same for the right controller
    S_STICK_X = 14,        // the left stick as the script handed it to the game (turned, or a room step's push)
    S_STICK_Y = 15,
    S_STEP_ON = 16,        // 1 = a room step is pushing the stick
    S_HMD_AT = 17,         // 17..19 the headset's place, 20..23 its turn (x y z w), as the loader reports them
    S_HMD_TURN = 20,
    S_LEFT_AT = 24,        // 24..26 the left controller's place, the same space
    S_RIGHT_AT = 27,       // 27..29 the right one's
    S_LEAN = 30,           // WRITTEN BY THE PLUGIN (leanfix.h): metres the body should sit further back
    S_LEAN_APPLIED = 31,   // what the script's body placing really used this frame (0 = nothing)
    S_SCRIPTBODY_OFF = 32, // 1 = the script half of the body is switched off (scriptbody-off.json)
    S_SPINE_SCRIPT = 33,   // 1 = the script turns the stomach back before the hand solve, or it is switched off:
                           // spinestill stands down (bodyplace.json "spine", RE8-101); 0 = spinestill does it
    // 2026-12-01 (RE8-105 step 1, the guns' controls; b178's bridge read them the same way): 1 = held this frame
    S_L_GRIP = 40, S_L_TRIGGER = 41, S_R_GRIP = 42, S_R_TRIGGER = 43,
    S_L_X = 44, S_L_Y = 45, S_R_A = 46, S_R_B = 47,
    S_L_GRIP_AXIS = 48,    // 0..1, or -1 when the loader has no grip axis
    S_R_GRIP_AXIS = 49,
    S_LEFT_TURN = 50,      // 50..53 the left controller's turn (x y z w), the same space as S_LEFT_AT
    S_RIGHT_TURN = 54,     // 54..57 the right one's
    S_R_STICK_CLICK = 58,
    S_FLY = 59,            // WRITTEN BY THE PLUGIN (puppet.h, 2026-12-05): 1 = the fly switch: the head does not move the body
    // 2026-12-22 (RE8-221, haptics.h), all WRITTEN BY THE PLUGIN:
    S_LEFT_ON_GUN = 60,    // 1 = the left hand is on the gun: it feels the shot's rumble
    S_PULSE_L = 61,        // a handling pulse asked for the left controller (strength 0..1; the script fires it and writes 0)
    S_PULSE_R = 62,        // the right one's
    S_RUMBLE_SCALE = 63,   // 1 + the rumble strength (0 = the plugin has not said: the script scales by 1)
    S_BLOCK_FIRE = 64,     // 2026-12-22 (RE8-223, rack.h), WRITTEN BY THE PLUGIN: 1 = the right trigger is not handed to the game (a pump is due)
    S_BLOCK_AIM = 65,      // 2026-12-22 (RE8-223, boltright.h), WRITTEN BY THE PLUGIN: 1 = the right grip is not handed to the game as its aim (it works the bolt)
    S_GAME_B = 66,         // 2026-12-22 (RE8-246 T1, bbutton.h), WRITTEN BY THE PLUGIN: what the game sees of the right B: 0 = as the controller has it, 1 = nothing, 2 = pressed
    S_PRESS = 67,          // 2026-12-25 (RE8-270, padpress.h), WRITTEN BY THE PLUGIN: a button of the game pressed for the player: 0 = none, 1 = heal, 2 = map / journal
    S_SMOOTH_R = 68,       // 2026-12-26 (RE8-227, smoothgate.h), WRITTEN BY THE PLUGIN: the gun hand's smoothing strength, 0 = raw (no gun in hand: never melee)
    S_STEER_ON = 69,       // 2026-12-27 (RE8-346, steer.h), WRITTEN BY THE PLUGIN: 1 = the left hand steers the long gun in hand
    S_STEER_SOCKET = 70,   // 70..72 the docked left hand's target in the right hand target's frame (the line the gun is turned by)
    S_SMOOTH_L = 73,       // 2026-12-27 (RE8-344, smoothgate.h), WRITTEN BY THE PLUGIN: the left hand's smoothing strength while it steers, 0 = raw
    S_OWN_MED = 74,        // 2026-12-29 (F-728, medhand.h), WRITTEN BY THE PLUGIN: 1 = the med bottle is ours: praydog's heal gesture stays off
    S_SMOOTH_FREE_L = 75,  // 2026-12-29 (RE8-359, smoothgate.h), WRITTEN BY THE PLUGIN: the FREE left hand's smoothing strength ("bare hands" on), 0 = raw
    // 2026-12-29 (RE8-234, options.h): the VR options screen
    S_OPTIONS = 76,        // WRITTEN BY THE PLUGIN: 1 = the screen is up: the game is handed no stick, no button, no trigger
    S_RAW_LX = 77,         // 77, 78 the left stick, 79, 80 the right one, as the controllers have them (turned by nothing)
    S_RAW_RX = 79,
    S_PAUSE_UP = 81,       // 1 = the game's pause menu was drawn just now (lua/re8_vr.lua sees each of the game's screens by its name: "GUIPause")
    S_GUN_LEFT = 82,       // 2026-12-31 (RE8-274, handed.h), WRITTEN BY THE PLUGIN: 1 = the gun hangs on the LEFT hand: its trigger shoots, its grip aims
    S_COUNT = 83,          // the array's length
};

void frame();                 // once per frame, game thread (UpdateBehavior pre): attach / let go
bool live();                  // attached and the frame counter moved within the last STALE_FRAMES frames
float read(Slot slot);        // 0 when not live
inline float read_at(Slot first, int n) { return read((Slot)((int)first + n)); }
void pulse(int hand, float strength);   // 0 = left, 1 = right: one short tick on that controller (RE8-221)
void write(Slot slot, float value);   // only the slots marked WRITTEN BY THE PLUGIN; nothing when not live
inline bool flag(Slot slot) { return read(slot) > 0.5f; }

} // namespace vr8::bridge
