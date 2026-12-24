// magtune.h -- rebuild 2 (2026-12-16, RE8-151 MAGAZINE IN HAND and RE8-152 SPARE MAGAZINE; design:
// modding-notes/2026-12-16b-hand-tuning-grown-design.md, section 4).
//
// Tefa, 2026-12-14: "could tune the mag in my left hand"; "sliders for the spare mag2 when mag1 was still in the gun".
//
// ONE FILE, magtune.json in the data folder (looked at twice a second), written by Enhanced VR Presence's hand band:
//   {"3046": {"hold": {"pos": [x, y, z], "rot": [tilt, turn, roll]}, "spare": {"pos": [...], "rot": [...]}}, "default": {...}}
// metres and degrees IN THE MAGAZINE'S OWN AXES. A gun with no entry (or no "hold" / "spare" in it) uses "default"'s;
// nothing there = no shift: everything as before this file existed.
//   hold    the magazine in the left hand: reload.cpp's measured hold of it TIMES this shift
//   spare   the second magazine beside the held one: reload.cpp's built-in place (3 cm beside) TIMES this shift
// THE SEAT WINS AT THE SEAT: a magazine that was released and still rides the docked hand must start exactly in its
// seat, so reload.cpp gives fade() how far it has been pulled out (0 at the seat .. 1 once out) and the hold's shift is
// taken by that much. On its guided way in and in the app's move the magazine is placed by the path, and the hold
// only says where the HAND is under it, so nothing fades there.
// Switch "magtune" in off.txt. [verified-live 2026-12-16, simulator; note 2026-12-16c]
#pragma once
#include "base.h"
#include <string>

namespace vr8::magtune {
struct Place { Vec3 p{0, 0, 0}; Quat q{0, 0, 0, 1}; };
void fade(float k);                                              // 0..1: how much of the hold's shift counts this frame
Place held(const std::string& gun_id, const Place& measured);    // the magazine in the hand joint's frame, shifted
Place spare(const std::string& gun_id, const Place& built_in);   // the spare in the held magazine's frame, shifted
std::string state_json();                                        // for evp_state.json: ,"magtune":{...}
} // namespace vr8::magtune
