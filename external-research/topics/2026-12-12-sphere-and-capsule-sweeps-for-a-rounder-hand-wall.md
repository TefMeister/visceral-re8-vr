# The engine's physics system has sphere and capsule sweeps: a rounder way to keep hands out of walls than rays

**For:** the hands-against-the-world wall (RE8-002, on hold until Tefa reaches it again in play) and, later, the
Collision tab (RE8-131), which today keeps hand off hand and forearm with our own sums.

## What it is

The old world wall (b142 to b144) tested **lines**: shoulder to hand, wrist to middle fingertip, the hand's own path
since the last frame, each a ray (`via.physics.System.castRay`). Tefa on b142: *"very finnicky, sometimes the hand goes
through a little, sometimes it stays out too much"*. A ray has no thickness, so a hand that is a few centimetres wide
can slip past an edge a thin line misses, and a ray that just grazes a rough rock surface can stop the hand too early.

A public method list made from RE2's type database (godlock2000-eng's notes, alongside their custom animation
framework) shows the same physics system also offers `[reported]`:

- **`castSphere(sphere, start, end, filter, result)`** and **`castCapsule(capsule, start, end, filter, result)`**: sweep
  a ball or a pill shape along a path and report where it first touches. With a ball the size of the hand swept from
  last frame's hand to this frame's, the stop point already allows for the hand's thickness; no separate fingertip ray
  is needed for a palm-sized ball, and a capsule fits a forearm.
- **`closestSphere(sphere, options, filter, result)`** and `closestShape`: the nearest surface point to a ball that is
  already inside or near geometry, which is what "push the hand back out" needs after a teleport or a load.
- Async variants (`castRayAsync`, `castSphereAsync`) that answer a frame later, cheaper but one frame behind.

The same notes list the character controller's `get_Wall()` / `get_Ground()` flags, which say only whether the body
touches something, not where.

## Why it matters here

- Our own scripts already use `castRay` with a layer and mask filter (`dev-archive/native/tools/sim/q_hand_wall.lua`,
  `q_wall_scan.lua`) `[inferred-static]`, so the filter set-up carries over unchanged to the sweep calls.
- The method names come from **RE2**, not Village. RE Engine games share the `via.physics` layer, so Village very likely
  has them too `[hypothesis]`; one line with our own type reader (`tdb-read.py`, no game needed) settles it.
- A sweep per hand per frame is the textbook "continuous collision" for a moving hand: no tunnelling through thin walls at
  speed, and the stop distance is the ball's radius, which the Collision tab's hand size slider could set directly.

## Next step it unlocks

1. `/pd`, no game: read `via.physics.System` from Village's type database and confirm `castSphere`, `castCapsule` and
   `closestSphere` with their exact signatures.
2. When the world wall comes back in the rebuild: one sweep of a hand-sized ball from last frame's hand to this frame's,
   compared on the simulator against the b144 rays at the same stone wall and door frame (fingertips first, flat palm,
   reaching round a corner).

## Sources

- godlock2000-eng, *ResidentEvil2_CustomAnimationFramework_NonRTX*, `docs/RaycastingAndPhysiscsCollistion.md` (a list of
  the physics query methods REFramework's Lua can reach in RE2) —
  https://github.com/godlock2000-eng/ResidentEvil2_CustomAnimationFramework_NonRTX
- praydog, REFramework `scripts/re8_vr.lua` (uses `castRay` with a `CastRayQuery` in Village) —
  https://github.com/praydog/REFramework
