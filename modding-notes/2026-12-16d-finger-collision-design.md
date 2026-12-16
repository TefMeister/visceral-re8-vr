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

## Tefa's answers (2026-12-16, the same evening)

"10 finger gives way 11 yes i think so 12 ok": bend first and push second; the bend one frame late is acceptable; the
order other hand, then body and gun, then the world, then enemies.

## Stage 3 built the same evening: the bend, against the other arm (b243 installed)

- **`jointwriter::ask_extra_turn(joint, turn)`** (new): an extra turn multiplied into the ONE write a joint gets,
  whoever asked for it (the pose, the rest hold); a joint nobody asked for is written as "what it holds x extra", with
  what was written remembered so a frame drawn twice does not add it twice, and put back once when the extra stops.
  Rule 3 (one write per joint) stands.
- **`fingerwall.cpp`**: one number per finger (degrees about the joints' own bending line, local z; shared 1 / 0.8 / 0.6
  from the knuckle out). After the flush: a finger inside the other arm has it moved by 0.6 degrees per millimetre of
  depth (at most 5 a frame, 50 in all), in the direction that carries the touched point OUT: worked out from the
  knuckle's bending line in the world crossed with the arm to the touched point, against the way out; a touch from
  the side (under 0.25 along that movement) bends nothing. With more than 2 mm of air it runs back, only as fast as
  the air allows. `pose()` asks last frame's numbers as extra turns before the flush. Switch "fingerbend".
- **Proven on the simulator** `[verified-live 2026-12-16, simulator, b243, n=1 run]`, the same hand places as stage 1's
  proof: where the thumbs had been 8.6 / 15.0 / 8.3 mm inside each other their gap now reads 0.0 at every step, with
  the left thumb's bend 11.3 -> 24.9 -> 34.8 -> 45.2 degrees and the right thumb's -12.5 -> -26.1 -> -31.9 -> -46.3
  (the two thumbs giving way in opposite directions, each by its own geometry); the left index finger, 19.9 mm inside
  before, reads 0.0 with 14.5 degrees. Three readings in a row at the last place were the same to a tenth (no
  flicker). Hands apart again: every bend back to 0.0. The joint writer: 0 refused.
- **Not established:** how it LOOKS (no usable picture: the hands were low in a dark room; nothing was seen by an
  eye); 45 degrees on a thumb may look wrong, and BEND_MAX is the first guess; fast hands; a hand held by a pose file
  (the robot's hands had none for these spots, so the "nobody asked" path was the one proven; the "rides on the pose's
  write" path was not run); the gun hand's trigger finger while firing.

## Tefa's first look at the bend (b243, worn, 2026-12-16 about 22:10 to 22:20) and what b246 changes

Tefa: "they do give way in a natural way! i still do need to fine tune them by hand on the monitor with evp"; "thumb
does bend way too far both in and out, other fingers seem to be fine"; "is there a way to not have the left hand's
invisible fingers have collision? on left hand Ethan has two last fingers bitten off but they still count as being
there"; flicker: "yes there was actually ... seconds 7-14 there is twitching"; hands apart, fingers return cleanly:
"yes". `[reported]`

- **The twitch.** The clip (60 pictures a second, read at 30): the right hand's fingers resting on the back of the
  left hand swing slowly up and down, about a third of a second a swing, far more than a millimetre. The log of that
  run has the same finger going "inside" again about once a second. **Cause, worked out and shown in a sum
  `[verified-numerically]`:** both hands' fingers see the SAME overlap and both answered it, each with a fixed 0.6
  degrees a millimetre (about 1.1 to 1.5 times the whole overlap each, by the finger's lever), so together they threw
  each other out past the 2 mm of air, ran back (3 degrees a frame) and went in again. The simulator proof of b243 did
  not show it: there only one of the two fingers could bend at each place. That this is the WHOLE cause of what Tefa
  saw is a `[hypothesis]` until Tefa looks again (real hands also shake a millimetre or two, which the robot's do not).
- **The new rule** (`fingermath.h` `bend_next`, plain numbers, tested with no game): each finger takes 0.35 of the
  angle that would clear its overlap, worked out from its own lever (the knuckle's bending line crossed with the arm
  to the touched point, x 1.25 for the two joints after it), at most 3 degrees a frame; back 0.25 of the spare air
  beyond 2 mm, at most 2 a frame; nearer the knuckle than 1.5 cm, or touched from the side: held (stage 4's push).
  Two fingers together take 0.7 of the overlap: never past it. `tests/fingertest.cpp` runs two fingers on one overlap
  with the lever wrong by half and by double, from 3, 12 and 40 mm inside: the gap settles between 0 and the air kept
  with no swing back in.
- **The thumb:** its limit is 12 degrees each way (the other fingers keep 50). First guess again.
- **The lost fingers.** Asked live at the Church save: the left ring and little finger's joints keep scale 1 and their
  full lengths, and every material reads "on", so neither can say it. The left hand is its own object under the
  player, `pl1000HandL` (mesh ch01_0060_LHand), with mesh PARTS: part 0 off, part 1 on, parts 2 and 3 off
  `[measured 2026-12-16, simulator, n=1 save]`. Rule built: while part 0 is off, the left ring and little finger are
  "gone": they touch nothing and nothing touches them (checked once a second; the log says it once). That part 0 is
  the prologue's whole hand is a `[hypothesis]`: no prologue save was looked at, and parts 2 and 3 are not understood.
  `fingermath.h` also calls a finger gone when its bones fold to a point (for a game that hides one that way).
  `tools/sim/q_fingers_gone.lua` is the question file.
- **Proven on the simulator** `[verified-live 2026-12-16, simulator, b245, n=1 run]`: the state file's `l_gone` read
  0,0,1,1,0 and the left ring and little finger measured nothing at every place; at five hand places 12 readings each
  (3.6 s) were the same to a tenth on every finger's gap and bend; a thumb stopped at 12.0; hands apart, all bends 0.
  b246 = b245 with the test console out and a gone finger's gap printed as 999 mm (that print was not run).
- **Not established:** the twitch gone to Tefa's eye (the robot's hands do not shake; the state file is read 4 times a
  second, too slow to see a swing: the proof of no swing is the sum, not the run); the thumb's 12 degrees by eye; the
  prologue hand (all five fingers must still count there); where bending cannot clear an overlap the finger now stays
  inside (seen: 4 to 34 mm at the deepest places): that is stage 4's push, not built.

## Tefa's second look (b246, worn, about 22:46) and b249

Tefa: twitch gone? "no still the same thing"; the thumb "a bit too stiff, but this is the stuff i really want to fine
tune and dial myself on the monitor"; the lost fingers "works really well, just needs the proximity fine tuned"; the
other fingers "bend just a little too far but i want to tune that myself". `[reported]` So: the share rule of b246 was
NOT the cure (its sum was right, its claim to be the whole cause was wrong `[disproved]` as the whole cause); the
lost-finger rule works at the Church save by Tefa's eye; every size and limit is Tefa's to dial (stage 2).

- **A recorder** (`fingerwall.cpp` `trace()`, switch "fingertrace"): every frame with a finger nearer than 8 mm or
  bent, one line to `fingertrace.csv` in the mod's data folder: the time, then for each hand and finger its gap, the
  shape measured to, its bend, the way out along the bend, its lever. New file each game start, readable while the
  game runs, capped at 60,000 lines. `tools/sim` has no reader yet (two throwaway scripts were used).
- **What the recorder showed on the robot** `[measured 2026-12-16, simulator, b247, n=1 sweep of 90 s]`: the left hand
  glided slowly through the right: at one place the left middle finger, 15 to 19 mm inside, had its NEAREST shape
  change between the right thumb's base and middle from frame to frame, each with the opposite way out, and the bend
  stepped 48 -> 45 -> 48 -> 45 degrees in consecutive frames. Asking only the one nearest shape is the fault.
- **b248/b249: every shape has a say** (`fingermath.h` `turn_of`): each overlapping pair (one of the finger's bones,
  one of the other arm's shapes) votes for more or less bend, weighed by its depth; opposite votes cancel and the
  finger holds. The step is also scaled by how clearly the way out lies along the bend (no full step just past the
  "from the side" line). `fingertest` has the squeezed finger (two shapes, above and below: no movement).
- **The same sweep on b248** `[measured 2026-12-16, simulator, n=1]`: the frame-to-frame back-and-forth is gone (the
  left middle finger's turns fell from 12 to 8, the 8 being the sweep's own legs); one single 3 degree step forward
  and none back remained near the "from the side" line: b249's scaling is for that (passed the no-game test; not run
  in the game).
- **Not established:** that this is what Tefa sees. The robot never showed Tefa's swing with hands RESTING; it showed
  this one with hands deep in each other. b249's recorder is on: Tefa's next look writes the file that says.
- A thought not acted on: the palm tube (30 mm radius) and forearm (40 mm) are far fatter than a real hand's back
  (about 13 mm from its middle), so a hand resting on the other is 15+ mm "inside" from the start, which is where the
  fault above lives. Sizes are Tefa's to dial; a FLAT palm (thin tubes fanned from the wrist to each knuckle) is the
  better shape and belongs with stage 2. `[hypothesis]`

## Tefa's third look (b249, worn, about 23:20): the twitch is gone

Tefa: "no twitching, but i think fingers also need to separate, not just curl". `[reported]` The recording of that
look (179 s, 5,808 frames with a finger near or bent): 2 frame-to-frame reversals over 1 degree on one finger, 0 on the
other seven that bent `[measured 2026-12-16, worn, b249, n=1 look]`. F-465 fixed on Tefa's word. So the nearest-shape
fault WAS what Tefa saw (the robot only showed it with the hands deep in each other; real hands resting are that deep
because the palm and forearm shapes are fat).

**RE8-170, Tefa's idea, not built:** fingers SEPARATE (spread sideways) when touched from the side. Today a touch from
the side bends nothing (the vote's "along" is near zero). What it would take: a second number per finger, a turn about
the knuckle's OTHER line (which local axis that is must be asked of the game, per joint), fed by the part of the way
out that lies ACROSS the bend, with its own small limit and its own slider; the neighbours of the same hand must then
count too (a finger spread into its neighbour), which today's sums do not look at (only the other arm). Fable work.

## The questions that were asked

1. Bend first, push second: a finger gives way (opens or closes) before the whole hand is stopped. Is that the feel
   you want, or should the hand stop the moment a fingertip touches?
2. One frame late on the bend (about a centimetre at a fast hand): acceptable?
3. The order of what fingers meet: the other hand, then body and gun, then the world, then enemies. Yes?
