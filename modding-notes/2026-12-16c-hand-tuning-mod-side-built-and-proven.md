# 2026-12-16c: the hand tuning's mod side built and proven on the simulator (b240); the engine's sphere tests measured

Build PC, Fable, Tefa away ("pc all yours, other sessions are idle"). Village on the OpenXR Simulator, the robot's hands
(puppet.py), the Church save, the LEMI. Design: `2026-12-16b-hand-tuning-grown-design.md`. Nothing worn, nothing seen by
Tefa. The mod's source is on the branch **`re8-150-hand-tuning`** (not on main); **b240 is installed** and holds it
together with the PLAY SLOW kick fix of the night before. The dll with the kick fix alone is kept beside the build
(`native/kept-builds/`, sha256 6039ece9...).

## What was built (mod, steps B to E of the design)

| Step | File | What |
| --- | --- | --- |
| B | `partmove.cpp` (`hold_of`, `hand_shift`) | a part with no move has a hold key: tracks.json `hold-<row>` (rows part, slide-left, grip, mag, mag-hc), frame 0, added to the docked hand's target in the gun's axes |
| C | `magtune.cpp` / `.h` (new), `reload.cpp` (+5 lines, 788 of 800) | `magtune.json`: per gun (else "default") `hold` and `spare`, each `pos` (m) and `rot` (deg) in the magazine's own axes; the hold's shift fades by how far a released magazine is pulled out |
| D | `handpose.cpp`, `puppet.cpp` | evp.json `show_spot` {hand, spot}: that hand takes that spot's pose where it is; new spots "free" (gun out, hand in no zone), "ready at pouch", "empty hand" (no gun out, each hand) |
| E | `approach.cpp` / `.h` (new), `puppet.cpp`, `plugin.cpp` | a free left hand in a zone is shifted by the keys of `near-<row>` at depth x steps; a real hand's target is MOVED before the hand wall reads it; the app's hand (HAND APPROACH: `zone` + `move` near-<row> + `step` + `near_dir`) is placed on the line edge-to-middle and shifted by the same keys; the fingers blend the pose files along it |

The app (enhanced-vr-presence) also got the band's fourth case: HAND ON on a row whose part does not move makes the six
sliders move that row's hold key (`hold-<row>`, frame 0). Not looked at with the game.

Every new part does nothing without its data (no `hold-` / `near-` move, no magtune.json, no show_spot said): the game
ran the whole session with them in and plays as before. Switches in off.txt: "magtune", "approach".

## Proven on the simulator `[verified-live 2026-12-16, simulator, b240, n=1 run each]` (`tools/sim/handtuneproof.py`)

- **The new spots:** the robot's hold has the left hand at the hip: spot "ready at pouch"; the hand out to the left:
  "free". (Both had no spot before.)
- **E, the hand across a zone** (a test move `near-part`: frame 60 = 2 cm up; the same robot hand places with and
  without the move): at depth 0.69 the drawn hand moved 13.8 mm up (the key says 13.8); at depth 0.40: 8.1 mm (8.1);
  outside the zone: 0.0. The state file's `near` named the row, the depth, the frame and "wrote true"; the log line
  "approach: the left hand is in the part zone with a move for it".
- **B, the hold key** (`hold-mag`, 12 mm right-in-the-file and 6 mm back): the docked hand moved 12.0 / 0.0 / -6.0 mm;
  the key out again: back by 0.0.
- **C, the magazine in the hand** (magtune.json `hold` 3 cm along the magazine's z): seated with the file in: the
  magazine moved 0.0 mm; B pressed: fade 0.0, still in its seat; pulled 14 cm down (out, in the hand): against the
  hand the magazine sat 30.0 mm from where it sits with the file out.
- **D, SHOW:** the hand at the hip, evp.json `show_spot` "magazine" for the left hand: spot "magazine", pose file
  "LEMI @ magazine"; the app's file old again: back to "ready at pouch".
- All test files out again afterwards (tracks.json as it was, no magtune.json); the dropped test magazine replaced by
  a fresh one from the pouch (the gun reads "seated").

## Not established

- Anything worn or seen by an eye: no picture was taken of the shifted hand or magazine; the numbers are the state
  file's (the drawn hand joint, the magazine joint).
- The TURN of any key (rot): only places were measured. The spare's place (`spare` was read, state said so; no spare
  was in the hand). The fingers blending along an approach (no pose file with a frame number was made).
  "empty hand" (the gun was never put away). The app's HAND APPROACH path in puppet.cpp (nothing sends it yet).
- The hand wall together with an approach shift (the design's reason for moving the target early): not driven.
- The PLAY SLOW kick fix inside b240: Tefa's test, as before.

## To build next (Opus, with Tefa)

The app's side of C, D and E: the band's pin buttons and the two magazine cases writing magtune.json (the mod's
`magtune` state entry tells the app the fade and the shifts in use); the spot list with SHOW and GO on the Hand poses
tab (`show_spot`); HAND APPROACH on Grip zones (`near-<row>`, `near_dir`, the key at frame 0 locked at zero). Then merge
the branch into main.

## RE8-164, the first measurements: the engine's sphere tests in Village

- **They exist** `[inferred-static 2026-12-16, the game's own type database read off the exe with tdb-read.py]`:
  `via.physics.System` has `castSphere` and `castCapsule` (5 and 6 arguments), `closestSphere`, `closestShape`,
  `castShape`, `contact(shapeA, moveA, shapeB, moveB, point)`, `closest(shapeA, shapeB, point)`, and
  `castRayAsync` / `castSphereAsync`. Results: `ShapeCastResult` / `ShapeClosestResult` with `get_NumContactPoints`,
  `getContactPoint(i)`, `getContactCollidable(i)`. This settles step 1 of
  `external-research/topics/2026-12-12-sphere-and-capsule-sweeps-for-a-rounder-hand-wall.md` (the names came from RE2).
- **They answer in the running game** `[verified-live 2026-12-16, simulator, the Church save, n=1 place]`
  (`tools/sim/q_finger_hits.lua`, `q_finger_cost.lua` through the probe console): a ball of 8 mm swept 2.5 m straight
  down from the left index fingertip stopped 0.85 m down on layer 2 and 0.88 m on layer 12, the same distances a ray
  gave on those layers. On layer 0 the ball touched at once (0.01 m) while the ray's first hit was 0.67 m down: not
  understood (something at the hand itself that the ray's near-sort does not put first?).
- **A trap, measured:** `castSphere`'s `via.Sphere` middle is an OFFSET from the path, not a place: with the joint's
  place in it the ball was tested twice as far from the world's origin. Zero in the sphere, the place in start / end.
  `closestSphere` has no path: there the sphere's middle IS the place.
- **`closestSphere` is not understood yet:** a 10 cm ball at the fingertip (layer 0) gave one contact exactly 10.0 cm
  away, which smells like the ball's own surface, not a real one. To do: read the contact's distance / normal fields and
  try it against a known wall.
- **Cost, from a script** (200 rounds, the engine not otherwise busy; a native part pays less, a script's own call cost
  is in these): 30 swept balls 0.66 ms, 30 nearest-surface tests 0.25 ms, 30 rays 0.28 ms, the empty loop 0.04 ms.
  So one swept ball per finger JOINT every frame is about 6 % of an 11 ms frame from a script; the ten fingertips
  alone about 0.2 ms. Affordable; the async kind is there if it ever is not.
- **Not measured:** which layers hold the world, the gun, the body and enemies (the old walls script guessed layer 2);
  the cost in a busy scene; a capsule; a native call at PrepareRendering; 30 to 40 small spheres drawn by the pool.
