// sides.h -- rebuild 2 (2026-12-30, RE8-273 + RE8-274): WHICH HAND HOLDS THE GUN, right now. The rows and the mirror themselves
// are in sidestable.h (tested with no game).
//
// One gun is worked on at a time: the one gun::now() describes. gun.cpp says which hand it is in (gun_is_in); everything that
// works on that gun asks here. With the gun in the right hand every answer is what the code said before this file.
#pragma once
#include "base.h"
#include "sidestable.h"

namespace vr8::sides {

inline bool g_gun_in_left = false;                       // gun.cpp's word, once a frame, before every part that asks
inline void gun_is_in(bool left) { g_gun_in_left = left; }
inline bool flipped() { return g_gun_in_left; }          // the tuned numbers are used mirrored

inline const Side& gun_hand() { return holder(g_gun_in_left); }
inline const Side& work_hand() { return worker(g_gun_in_left); }

// a tuned number (kept for a gun in the right hand) as it counts for the gun in hand now; the same call takes it back
inline Vec3 fit(const Vec3& v) { return flipped() ? mirrored_place(v) : v; }
inline Quat fit(const Quat& q) { return flipped() ? mirrored_turn(q) : q; }

} // namespace vr8::sides
