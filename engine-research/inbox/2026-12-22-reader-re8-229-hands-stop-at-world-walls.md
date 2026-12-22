# 2026-12-22 reader: RE8-229, hands stop at world walls, as the old build (b139-b144) had it, and what rebuild 2's wall parts already cover

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/walls.cpp` (81 lines), `walls.h`, `dev-archive/native/lua/visceral_re8_walls.lua`
(391), `settings.h`. Rebuild 2 = `dev-archive/rebuild2/native/src/` (`wall.cpp` / `wall.h`, `wallmath.h`,
`fingerwall.cpp` / `fingermath.h`, `solids.cpp` / `solids.h`, `gunshapes.cpp`).
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. What it is, and how it went

Tefa, 2026-11-18: "see if you can get the hand to collide with walls". Built b138, fixed and grown b139 to b144 in two
days. **Worn once**, b142, 2026-11-19: "hands are reacting to walls now! not sure if this is usable in the end, because
it is very finnicky, sometimes the hand goes through a little, sometimnes it stays out too much, but the function works"
(`modding-notes/2026-11-19-doors-open-at-the-hand.md:3-5`) `[reported]`. b144 answered both halves on the simulator;
**b144 was never worn** `[inferred-static: no later wear line; the board had it on hold as RE8-002]`.

## 1. The two halves

| half | where | job |
| --- | --- | --- |
| the script | `visceral_re8_walls.lua`, once a frame at `re.on_application_entry("LateUpdateBehavior")` (`:371`: "after praydog's layer has placed the hands for this frame, before the game's own motion solves the arms again") | finds the wall with RAYS and hands the plugin ONE plane per hand (a point already the hand's radius off the wall, and its normal), plus a turn for the gun |
| the plugin | `walls.cpp` `on_ik(ik)`, called FIRST in the old arm-solver hook (`walls.h:14`: "before recoil, the docking and the poses, so they all start from the stopped hand") | keeps the hand's IK target on the player's side of that plane; puts the gun's turn on the right target |

Bridge slots (`walls.lua:22-25`): left plane 252 (stamp), 253-255 (point), 256-258 (normal); right 259, 260-262,
263-265; the gun's turn 267-270 (world x y z w) with stamp 271; the drawn muzzle 272-274 with stamp 275 (for the old
`doors.cpp`: a gun pushes doors). A stamp is "frame + 1", written LAST; the plugin takes a plane as fresh for
`WALLS_STALE_FRAMES` 3 frames (`walls.cpp:16-20`).

## 2. The ray (game calls)

`via.physics.System.castRay(via.physics.CastRayQuery, via.physics.CastRayResult)` on the native singleton
`via.physics.System` (`walls.lua:57, 96-125`): `setRay(via.vec3, via.vec3)`, `clearOptions`, `enableAllHits`,
`enableNearSort`; the query's `get_FilterInfo` -> `set_Group(0)`, `set_MaskBits(0xFFFFFFFF & ~1)` ("everything except
the player"), `set_Layer(<Bullet>)`, `set_FilterInfo`. Result: `get_NumContactPoints`, `getContactPoint(System.UInt32)`
(fields `Position`, `Normal`), `getContactCollidable(System.UInt32)` -> `get_GameObject`. The first 4 hits are looked
at, nearest first; the first that is not a door wins.

- **Layer:** `app.CollisionManager.Layer` "Bullet" (12). Measured, b139: a ray straight down from the head hit nothing
  on Terrain (1), the floor once on Bullet, 8 things on Default (0)
  (`modding-notes/2026-11-18-b138-walls-and-doors-by-hand.md:41-45`) `[reported, simulator, n=1]`.
- **Doors and gates are never walls:** a hit whose GameObject's name, or one of its 3 parents' names, holds "door" or
  "gate" (lower case) is skipped (`:74-93`), so a hand can still push them. The Duke's gate leaves are named `Door`
  under `sm81_077_StudioGate_00_DoubleDoor_BreakLock` `[reported]`.
- A new query and result object are created for EVERY ray (`sdk.create_instance`, `:99-100`): up to 4 rays a hand a frame.

## 3. What the script worked out each frame, per hand (`update()`, `:180-368`)

Stands down: switched off, no bridge, `re8vr.can_use_hands == false` or in a cutscene; a hand with no position; the
right hand with a gun when `with_gun` is off; **the left hand while it grips the gun** (bridge slot 36: "the left hand
on the gun goes with the gun").

The hand = praydog's `re8vr.last_left_hand_position` / `last_right_hand_position` (the wrist joint as his layer
placed it). Several candidate planes are "offered"; the one that needs the hand FURTHEST back wins (`offer()`, `:203-206`).

1. **The hand** (`:207-233`): a ray from "about the shoulder" (the camera, `shoulder_down` 0.18 m lower and
   `shoulder_side` 0.17 m out to the hand's side, the side taken from the camera's level right) to the hand plus
   `hand_r` 0.05 m. Only when the hand is `min_reach` 0.20 to `max_reach` 1.50 m from that point (while a save loads
   the hand sits about 130 m away). A hit gives the plane: the hit point moved `hand_r` along the normal (the normal
   turned to face the player; a missing normal = the ray's own reverse).
2. **The sweep, b144** (`:213-228`; "stays out too much": "reaching round a corner, the shoulder's line crossed the
   corner but the hand never did"): when the shoulder ray hits, a second ray from where the hand was DRAWN last frame
   to where it is held now (only for a step of 0.5 to 60 cm, and only if last frame's value exists); if that path is
   clear, the wall is ignored, with a log line.
3. **The fingertips, b144** (`:234-254`; "goes through a little": the wrist was stopped, the middle fingertip lies
   about 18 cm on): the vector wrist -> `L_MiddleF3` / `R_MiddleF3` of the drawn hand, times `finger_tip` 1.15 (only
   5 to 30 cm long); a ray from the STOPPED wrist along it plus `finger_r` 0.02 m; a hit sets the hand's plane back by
   how far the fingertip is past its stop. Lesson kept in the code: the first try cast from the controller's place,
   "that can be inside the wall, and a ray that starts inside one hits nothing".
4. **The gun's muzzle, b140** (right hand, a gun, `:255-330`): where the muzzle sits in the hand's own frame is LEARNED
   (last frame's drawn `re8vr.last_muzzle_pos` against last frame's hand as it was drawn, i.e. moved by last frame's
   plane and turned by last frame's tilt; eased 0.8 / 0.2; taken only when 5 cm to 1.3 m long). The muzzle is then
   predicted from where the player holds the hand NOW and a ray is cast hand -> muzzle plus `muzzle_r` 0.03 m.
   `re8vr.last_right_hand_rotation` is not unit length (e.g. -0.36 -0.63 -0.48 1.00): normalised first.
5. **The tilt, b141** (Tefa: "instead of pushing the hand back, can right hand stay put and the weapon angle away from
   the wall and the hand at the wrist just follows"): on a muzzle hit, the smallest turn of the barrel (2-degree steps
   up to `tilt_max` 80) away from the wall and a little up (the wall's normal across the barrel + `tilt_up` 0.5 of "up"
   across it; a head-on wall: straight up) that keeps the muzzle 3 cm off. Eased toward that at `tilt_in_dps` 720
   degrees a second, back at `tilt_out_dps` 240. The turn (a world quaternion about `cross(barrel, away)`) goes to the
   plugin. Only when 80 degrees is not enough does the hand ALSO get a plane for the rest. With `muzzle_tilt` off: the
   b140 way, the hand's plane moved back by the gun's length.

Settings file `reframework/data/visceral_re8/walls.json` (all of the numbers above, plus `enabled`, `with_gun`,
`muzzle`, `fingers`, `sweep`, `max_push` 1.20); two switches in the Emporium's Comfort tab ("Hands stop at walls",
"...with a gun in the hand too").

## 4. What the plugin did (`walls.cpp`)

- `plane_push()` (`:23-37`): `d = dot(target - point, normal)`; when `d < 0` (past the plane) and not below
  `-WALLS_MAX_PUSH_M` 1.20 m ("so far through that the plane is not this hand's wall"), the target is moved onto the
  plane: `target -= normal * d`. "Keeping it on the plane (not adding a push) gives the same answer however many times
  the game solves the arm in one frame" (`walls.h:6-7`).
- `tilt()` (`:42-54`): the turn is multiplied onto the right target's rotation ONCE per placing of the target: a
  target that already carries the turn written last is left alone (the game can solve an arm more than once a frame).
- One log line a second per hand. A fault fixed in b139: the freshness check used the bridge's "has a value" test,
  which calls anything from 499 up "no value"; the frame count passes that within seconds, so the stop stood down
  every frame (`:17-18`).

Simulator results `[reported, n=1 each]`: the right hand stopped at the mausoleum wall 7-12 cm short of where it would
have gone, bare and with the LEMI (b139); the F2 aimed at that wall three ways turned 46 / 54 / 38 degrees, the hand
moved 0.00 m, the muzzle out of the wall each time (b141); the left hand pushed 35-40 cm past a stone wall: fingers 40
degrees into the wall, tip -8.1 cm before the fingertip ray, +3.1 cm after (b144).

## 5. What rebuild 2's wall parts ALREADY cover

| part | what it stops the hands at | how | covers the world? |
| --- | --- | --- | --- |
| `wall.cpp` + `wallmath.h` (RE8-104, 2026-12-02) | the OTHER hand and the OTHER forearm | our own sums: a hand is a ball ahead of the wrist, a forearm a tube; the deepest of three overlaps; the hand's IK target moved by exactly the overlap through the joint writer (`Owner::Wall`), the arm solved again; nothing remembered between frames; `after_flush()` measures "the ride" (drawn wrist against where the sums put it) | no |
| `fingerwall.cpp` + `fingermath.h` (RE8-164, stages 1-3) | each finger bone against the other arm: measured, and a finger BENDS out of it one frame late | 17 tubes an arm built from the drawn joints after the flush; `jointwriter::ask_extra_turn` | no. Stage 5 of its design IS the world ("the world (then enemies) by `closestSphere`"), not built |
| `gunshapes.cpp` (RE8-198 / 199) | the left fingers against the gun's own shapes (per-gun tubes from `gunshapes.json`) | tubes on the gun's joints, placed after the flush | no |
| `solids.cpp` (RE8-219 F / RE8-238, today) | hand-placed shapes: on the body's joints, and "world" shapes Tefa places on walls, sills, rails | `solids.json`; each hand one ball (3.5 cm); `wall.cpp` adds `solids::push_out()` to its own push | only where a shape was placed by hand; within `NEAR_M` of the player |

So rebuild 2 has **the whole answer side** of the old feature, and better than b178's: a place where a hand's target is
moved once a frame with a measured proof (`wall.cpp`), shapes for every finger (`fingermath.h`), a second source of
"push this ball out" that `wall.cpp` already sums in (`solids::push_out`). The old plane-clamp's reason ("the same
answer however often the arm is solved") is gone: the joint writer writes once.

What it has **nothing** of: asking the GAME where its walls are. No rebuild 2 source file calls `via.physics.System`
(the only physics mention is `doors.cpp` switching a leaf's `via.physics.Colliders`) `[inferred-static]`.

But the measuring for it is already done, on rebuild 2, by script (`modding-notes/2026-12-16d-finger-collision-design.md:14-33`,
`2026-12-16c-...md:61-74`; scripts `tools/sim/q_layers.lua`, `q_closest.lua`, `q_closest_mask.lua`, `q_finger_hits.lua`,
`q_finger_cost.lua`) `[reported, measured 2026-12-16, simulator]`:
- **The recipe for "the world" is layer 2 (Character) with the mask "all bits but the first"**: only the world's solid
  shapes, no trigger zones, nothing of the player. Layer 12 (Bullet, the old build's) sees finer shapes (the floor
  0.88 m under the fingertip against 0.85 m on layer 2). Layer 0 sees trigger zones too: useless.
- `closestSphere(via.Sphere, System.UInt32, via.physics.FilterInfo, via.physics.ShapeClosestResult)` = the nearest
  surface to a ball if it is within the ball: one contact with `Position`, `Normal`, `Distance` (negative = how deep).
  The ball's middle is its place. `castSphere(via.Sphere, via.vec3, via.vec3, FilterInfo, ShapeCastResult)` = a ball
  swept along a line, `TimeOfImpact` 0..1; **trap: its sphere's middle is an OFFSET from the path, zero it**.
- Cost from a script, 200 rounds: 30 nearest-surface tests 0.25 ms, 30 sweeps 0.66 ms, 30 rays 0.28 ms.
- "`closestSphere` is not understood yet" for one case (a 10 cm ball gave a contact exactly 10.0 cm away,
  `2026-12-16c...md:74`): read that paragraph before trusting a single contact.
- `external-research/topics/2026-12-12-sphere-and-capsule-sweeps-for-a-rounder-hand-wall.md` argues the same from a
  public method list: a ball the hand's size answers both of Tefa's b142 complaints better than thin rays.

## 6. What the port still has to add

1. **A native "world" source** for `wall.cpp`, beside `solids::push_out()`: per hand, one `closestSphere` at the palm's
   ball (and, later, per finger tube as fingerwall's stage 5), on the world recipe, giving a push-out vector. Native
   call shapes to settle first: a `via.Sphere` and a `via.physics.FilterInfo` built once and reused (the pool's rule 4
   spirit: nothing made per frame; the old script made two objects per ray), the result object reused too.
2. **The sweep against tunnelling:** `closestSphere` only sees a wall the ball overlaps; a fast hand can be past a
   thin wall in one frame. The old answer was the path ray from last frame's drawn hand; the new one is `castSphere`
   from last frame's stopped place to this frame's. This is the one thing that needs memory between frames, which
   `wallmath.h` forbids for hand-against-hand ("NOTHING IS REMEMBERED"): keep it to "where the hand was drawn last
   frame", read in `after_flush()`.
3. **Doors and gates left out** (the name test on the contact's owner and its parents), or rebuild 2's `doors.cpp`
   loses its hand-pushed leaves. `doors.cpp` knows its own leaves as objects: comparing the contact's GameObject with
   the leaves it handles is exact where the old name test was a guess.
4. **The gun:** the muzzle stop and the tilt at the wrist (section 3, points 4-5). Rebuild 2 knows the gun's real
   shape (`gunshapes.json` tubes, `vfx_muzzle` joints), so the muzzle need not be "learned" from last frame. The tilt
   turns the RIGHT hand's target; `kick.cpp` and `boltright.cpp` also move it (`move_hand_target_now` /
   `ask_hand_target`): the owner order must say who wins, and `visceral_re8_aim.lua` turns the same hand through
   praydog's offsets. A design line of its own; I would build hands first, gun second, as b138 -> b140 did.
5. **When it stands down:** the old rule "the left hand on the gun goes with the gun" maps to `wall.cpp`'s own
   stand-down list (left hand on the gun or busy with a magazine, a controller asleep, hands not the player's), plus:
   no player / a load (the 130 m hand; the gate already drops requests then), the app's puppet hand, and the reach cap
   of 1.5 m.
6. **Where the call runs:** a physics query is a read, not a request, so not the gate's by the letter; but it must run
   on the main thread at a point where the physics world is steady. The old script ran at LateUpdateBehavior; the
   2026-12-16 probes ran from the probe's own callback. `wall.cpp` runs at PrepareRendering post. Whether
   `closestSphere` is safe and current there is `[hypothesis]`: the first build should only MEASURE (log the world gap
   per hand beside `wall-<time>.csv`'s columns) for one robot round before it pushes anything.

## 7. Proof on the robot (the old tools still exist in `dev-archive/native/tools/sim/`)

`hand_push.py <head yaw>` (pushes a hand along the view: VR Bench controllers are in ROOM space),
`q_hand_wall.lua` (each hand joint's own distance to the surface: the b144 table of wrist / tip centimetres is the
proof format), `q_wall_scan.lua` (set its layer global first: it falls back to layer 2, which shows walls the old
Bullet rays did not have), `q_muzzle_wall.lua` (is the muzzle in the wall: yes / no). The old test place: the stone wall
by the Duke's gate and the mausoleum wall; the rebuild's named save with a table is the Church
(`2026-12-16d...md:90`: "a hand on the church's table: fingers flatten, then the hand stops").
