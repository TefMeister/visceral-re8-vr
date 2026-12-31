// pullread.h -- rebuild 2 (2026-12-31, RE8-210): HOW FAR each controller's trigger is pulled, 0..1, straight from the headset.
//
// praydog's layer asks the headset for its triggers as yes / no only, so neither he nor we ever saw the amount. The headset hands it
// over to whoever asks for it before the controls are fixed at the start. Our plugin's start is TOO LATE for that: 0.4 s before the controls
// on one run, 0.04 s after them on the next, with the PC busy [verified-live 2026-12-31, both logs]. Our library is LOADED five seconds
// earlier every time, so the table is written there (early()); three of his calls to the headset's library then pass through here:
//   making his action "trigger"    -> we make one of our own beside it in the same set, asking for the amount
//   naming what it is bound to     -> ours is bound to the same trigger (a controller that refuses it gets his list as it was)
//   asking "is it pressed"         -> we read the amount, keep it, and answer PRESSED from half way on (pullmath.h), for everybody:
//                                     the game, the menus, the mod. No amount to be had = his own answer, untouched.
// Only his module's own table of addresses is changed (its delay-load imports); no code of the game or the headset is touched.
// Through SteamVR (OpenVR) none of this runs: the trigger is yes / no as before. Switch "pullread" in off.txt (read once, at the start).
#pragma once
#include <string>

namespace vr8::pullread {
void early();                          // from DllMain, as our library is loaded: writes the table, nothing else (no file, no log, no game)
void install();                        // at the plugin's start: says in the log what early() did
bool live(int hand);                   // 0 = left, 1 = right: the amount is known now
float amount(int hand);                // 0..1; 0 when not live
void rule(float fires_at, float lets_go_at);
std::string state_json();
} // namespace vr8::pullread
