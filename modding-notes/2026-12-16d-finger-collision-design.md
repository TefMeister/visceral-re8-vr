# 2026-12-16d: RE8-164, each finger bone its own collision: the design, the measurements behind it, stage 1 built

Build PC, Fable, Tefa away ("pc all yours"). Village on the OpenXR Simulator, the Church save. Tefa, 2026-12-15: *"each
individual finger's joint has it's own collision with the rest of the body, weapons and the game world"*. This note
replaces the outline at the end of `2026-12-16b`. Stage 1 is built and installed (b242); stages 2 to 5 wait for Tefa's yes.

## What was measured for it `[verified-live 2026-12-16, simulator, the Church save, n=1 place unless said]`

Scripts: `tools/sim/q_layers.lua`, `q_closest.lua`, `q_closest_mask.lua`, `q_finger_hits.lua`, `q_finger_cost.lua`.

- **The game's layers by number** (its own names): Default 0, Terrain 1, Character 2 (also TerrainCheck), Attack 3,
  Damage 4, Press 5, PressChain 6, Marker 7, Sensor 8, Spawn 9, LoadReceiver 10, Effect 11, EffectCheck / Bullet 12,
  the sound layers 13-17, AIMap 18, AIMapCast 19, Camera 22, CameraHit 23.
- **A test asks "what would a thing on layer L touch"**, and the mask matters:
  - layer 2 (Character) with the mask `all bits but the first`: ONLY the world's solid shapes (the church's own
    `st10_039_CentralChurch_Out`, a Terrain collider). No trigger zones, nothing of the player. **This is the recipe
    for "the world".** With the mask at all bits the same test found nothing: not understood, the first recipe is kept.
  - layer 12 (Bullet) with the same mask: the finer shapes bullets hit (`st10_134_CentralChurch_Pr1F`, an Effect
    collider): the floor 0.88 m under the fingertip against 0.85 m on layer 2.
  - layer 0 (Default): everything, trigger zones included (sound zones, load zones, the player's own sensor): useless.
  - layers 3 and 5: the player's own Damage and Press shapes (`pl1000`). Enemies have the same kinds
    `[hypothesis: no enemy stands in the Church save]`: a test on layer 5 should see the tube the game keeps
    characters apart with.
  - the gun has no shape of its own on any layer tried (rays from the left fingertip to the right hand hit only the
    player's shapes).
- **`closestSphere(ball, 0, filter, result)`** = "the nearest surface to this ball, if it is within the ball": one
  contact with `Position` (the surface point), `Normal` and `Distance` = the gap from the ball's skin (negative = how
  deep the surface is inside the ball). A 1 m ball at the fingertip on the world recipe: the wall 55.4 cm away,
  Distance -0.446. A 5 cm ball: no contact (nothing that near). The ball's middle is its place in the world.
- **`castSphere(ball, start, end, filter, result)`** = a ball swept along a line: `TimeOfImpact` 0..1 along the path
  (0.338 of 2.5 m = the floor 0.85 m down). The ball's middle is an OFFSET from the path (zero it).
- **Cost from a script** (200 rounds): 30 nearest-surface tests 0.25 ms, 30 sweeps 0.66 ms, 30 rays 0.28 ms.

## The design

### The shapes: every bone a tube with round ends

A finger is three tubes (knuckle to middle joint, middle to last joint, last joint to the tip); the palm is a tube from
the wrist to the middle finger's knuckle; the forearm a tube from elbow to wrist. 17 shapes an arm
(`fingermath.h`). Thickness: knuckle bones 10 mm, middle 9, tips 8, the thumb 11, the palm 30, the forearm 40 (first
numbers; the Collision tab gets a slider for each). The body gets tubes on its own joints the same way (chest, head,
upper arms, thighs), the gun tubes on its joints (barrel, slide, grip, magazine; sizes per gun in a file). All of
these are our own sums: no engine call, a few hundred tube-against-tube tests a frame, far under a tenth of a
millisecond.

### What a finger can meet, and how each is found

| Against | How | Cost |
| --- | --- | --- |
| the other hand and forearm | tube against tube, our sums (stage 1 measures this today) | nothing |
| the own body (chest, head, the other upper arm, thighs) | tube against tube on the body's joints | nothing |
| the gun in the other hand | tube against the gun's tubes (the gun has no shape in the engine) | nothing |
| the world (walls, tables, floor) | `closestSphere` per finger bone, the world recipe (layer 2) | 30 tests = 0.25 ms from a script |
| enemies and other characters | `closestSphere` on layer 5 (their Press tubes), the player's own left out by its owner | the same again `[hypothesis]` |

### The answer: bend first, push second

1. **A finger bends.** Each finger has ONE number here: how much more open or more closed it is than its pose. For a
   finger that would be inside something, that number is moved (open when the thing is on the palm's side, closed
   when it is on the back of the hand) until its three tubes are clear, by a short search on our own copy of the
   finger (bone lengths and the three bends: sums, no engine call). Up to MAX_BEND (first number 60 degrees a joint).
2. **The hand is pushed** only by what bending could not clear, and by the palm and the forearm: the hand's target is
   moved out along the contact's normal by the depth left, as the hand wall does today. One push a hand a frame, the
   deepest (never a sum, the wall's own rule).
3. Nothing is remembered between frames except an ease on the bend (so a finger does not flicker at an edge).

### Which step runs last (the part that decides whether this works)

- The finger joints are asked for FIRST in the frame (handpose.cpp, owner HandPose), before any part has moved a hand
  (kick, dock, approach, wall). Where the hand really is this frame is only known at the flush.
- So the bend cannot be worked out in the frame it is drawn. It is worked out AFTER the flush, from the joints as
  drawn, and handed to handpose.cpp, which adds it to the pose it asks for in the NEXT frame. One frame late: at 90
  pictures a second and a hand moving 1 m/s that is 11 mm of lag, eased. A second ask for a finger joint (which the
  joint writer refuses) never happens: handpose.cpp stays the only asker; for a hand it has no pose for it then asks
  "the game's own fingers, plus the bend".
- The push is a hand target, asked like the wall's (and merged with it: wall.cpp's hand ball becomes the palm tube and
  the finger tubes, so there is still ONE asker for the hand).
- The world tests: an engine call from the native part at the flush is not proven (a by-value ball through the
  loader's call). The proven way is a script doing the 30 tests and handing depths and normals over, but the bridge's
  64 numbers are full. So stage 4 starts by proving the native call; if it fails, the bridge grows a second block.

### The stages (each a numbered build, each proving its own effect, Tefa trying each)

| Stage | What | Proof |
| --- | --- | --- |
| 1 (BUILT, b242) | the 17 shapes an arm, each finger's gap to the other arm in the state file and the log; changes nothing | the robot's hands brought together: the gaps fall and go negative, the log names finger and shape |
| 2 | SHOW THE SHAPES on the Collision tab (the pool grown from 16 wall spheres to one small sphere a joint and tip), a slider per thickness | pictures; the gap changing with a slider |
| 3 | the bend, against the other hand and forearm only | a finger's gap held at 0 while the hands close; the bend in the state file; no refused asks |
| 4 | the push merged into the hand wall; the body's tubes; the gun's tubes | the wall's own proofs again; a hand laid on the chest stops |
| 5 | the world (then enemies) by `closestSphere` | a hand on the church's table: fingers flatten, then the hand stops |

## Stage 1 as built (b242; `fingermath.h`, `fingerwall.cpp`, `tests/fingertest.cpp`)

- The sums are tested with no game (9 hand-worked cases in the build: tube against tube, a ball, an overlap, the tip,
  a finger under the other palm).
- Each frame after the flush, when the wrists are within 60 cm: both arms built from the drawn joints, each finger's
  smallest gap and the shape it is to. State file: `"fingers": {"near", "l_mm", "l_with", "r_mm", "r_with"}`
  (shape numbers: finger x 3 + bone, 15 the palm, 16 the forearm). Log: one line when a finger goes inside.
- Switch "fingerwall" in off.txt.

- **Proven on the simulator** `[verified-live 2026-12-16, simulator, b241, n=1 run]`: the robot's left hand brought to
  the right (gun) hand in steps of 25 / 15 / 10 / 7 / 4 / 2 / 0 cm: hands apart, `near` false; then the left index
  finger's gap 180.9, 86.2, 47.0, 25.6, 6.9, -7.8, -19.9 mm; the two thumbs read the same depth from both sides
  (-8.6 / -8.6, -15.0 / -15.0 mm). The log named finger and shape ("the left index finger is 0.8 mm inside the other
  arm's thumb middle"). The picture did not change (nothing is asked of any joint).
- b242 = b241 with the test console out and two log lines reworded (the reworded lines were not run).
- Not established: the thicknesses against Tefa's eye (no shapes are drawn yet: stage 2); the cost (not timed: a few
  hundred tube tests); a body whose joints have other names (Rose, a cutscene body).

## Questions for Tefa

1. Bend first, push second: a finger gives way (opens or closes) before the whole hand is stopped. Is that the feel
   you want, or should the hand stop the moment a fingertip touches?
2. One frame late on the bend (about a centimetre at a fast hand): acceptable?
3. The order of what fingers meet: the other hand, then body and gun, then the world, then enemies. Yes?
