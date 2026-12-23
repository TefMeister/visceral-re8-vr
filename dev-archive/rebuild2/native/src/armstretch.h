// armstretch.h -- rebuild 2 (2026-12-06): RUBBER ARMS, from b178's armstretch.cpp (2026-11-08), for both arms.
//
// Tefa, 2026-12-06: "hands have to stretch as far as a player can push their controllers ahead of them, it's not a good
// solution, but it's better than the hand coming off the gun sometimes becuase it's not long enough. hands were stretching in
// the build before we started rebuilding this mod from scratch". (b178's own reason, 2026-11-08: "hands need to stretch to keep
// the left hand on the weapon handle at all times, even if they look rubber hands and visibly look stretched".)
//
// Past the arm's reach the game's arm solve straightens the arm toward the hand's target and stops short. So, per arm, when
// the hand's target this frame is further from the shoulder than the arm is long, every joint from the elbow down to the hand
// is moved out along its own bone by the same factor (up to MAX), which puts the straightened arm's hand on the target. Eased
// in and out, so the arm never snaps. The target is the one a part asked of the joint writer this frame (the dock, the
// puppet, the reload, the wall), else the hand IK's own (praydog's: the controller).
//
// It stands down (the arm eased back to the game's own length) when the hands are not the player's (cutscenes, Rose, the
// game's own arms: ready.h) and while that arm's controller is asleep (sleephands.h). Asked through the joint writer's
// local-POSITION ask (the joints' turns stay whoever's they are), written after the arm solves (rule 1, PrepareRendering).
// Switch in off.txt: armstretch.
#pragma once
#include "base.h"

namespace vr8::armstretch {

void pose();      // PrepareRendering post, after every other part asked, right before jointwriter::flush()
// How far this frame's stretch will move that arm's hand from where its joint stands NOW. pose() runs after the parts that
// hang something on a finger or the palm (a shell, a magazine), so they add this to what they read, or the thing is left
// behind (2026-12-23, F-537: 23 cm at 0.93 m of reach; the M1897's shell stopped 5.5 cm short of its port at arm's length).
Vec3 shift(bool left, const Vec3& hand);

} // namespace vr8::armstretch
