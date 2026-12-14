# 2026-12-14b: RE8-140 built (b230, b231) and measured: every gun's part moves, the hand and fingers keyed along it

Build PC, `/lm` claim, Fable. Village on the OpenXR Simulator, the robot's hands (puppet.py), Load Game slot 1
("Village - Church", the LEMI). Design: `2026-12-14-re8-140-part-moves-design.md`. Nothing worn; Tefa tests on his next /ms.
Pictures: `pictures-2026-12-14/`.

## What was built

**The mod** (b230, b231 installed; `dev-archive/rebuild2/native/src`):
- `partmove.cpp` / `.h` (new): how far the gun in hand's part is pulled (0..1), from the app's slider (evp.json `zone` +
  `move` "rack" / "rack-left" + `step`) or from the hand in play (docked with LG, LT held: the left controller along the
  part's travel line, in the gun's frame, one to one). Writes the part's joint through the joint writer (owner PartMove)
  only while pulled or running home; the M1897's bolt cover follows its pump. `hand_shift()`: the travel so far + the keys'
  place and turn; `live_move()`: the move and frame the left hand is on; `joint_lag()`: a zone on the part's joint sits on
  the part as drawn.
- `puppet.cpp`: a key may carry `rot` (degrees about the gun's x y z), a move `travel` (metres); `track_hand`, `track_keys`,
  `part_step`, `move_step`; the state file has `part`, `part_at`, `part_rest`, `partmoves`.
- `leftgrip.cpp`: the docked hand's target gets `hand_shift()`; the slide zone's anchor gets `joint_lag()`; a pump gun with
  no kept hold has its front grip zone on the pump's joint (before: no anchor, so no zone and no first hold, ever).
- `handpose.cpp`: inside a move the fingers are the blend of the pose files either side of the frame
  (`<gun> @ <spot>.json` = frame 0, `<gun> @ <spot> @ <N>.json` = the key at N); no ease inside a move; a missing pose
  file is looked for 4 times a second (was once). **Fault fixed on the way:** `live_json` sent the fingers as drawn in
  RADIANS (the engine's LocalEulerAngle) while the app and the pose files are degrees: a pose started "from the fingers
  as drawn" started nearly flat. b231 sends degrees. `[measured 2026-12-14: a file's 50 degrees read back as 0.87; after
  the fix the drawn index knuckle reads -32.2]`
- `gun.cpp`: the part's joint also under `Handle`, `Lever` (guns that rack) and `Reload_Slider` (pumps).
- `reload.cpp`: `path_step()`, the step on the magazine's guided way in, for the fingers in play.

**The app** (enhanced-vr-presence 09fe76e; self-test 79 checks pass, 11 of them new):
- `PartMoves.cs` (new), `Tracks.cs` (the move in use = gun number + move name; keys with `rot`; `EnsureMove`, `TurnKey`,
  `RotAt`), `Link.cs` (reads `part` / `partmoves`), the band's first button and the slider's ends follow the open Grip
  zones row (Slide rack / Pump action / Bolt rack; AT REST ... FULLY PULLED), HAND ON starts the row's move at frame 0,
  six turn buttons (tilt / turn / roll, 1 degree, Shift 5), the tune line says the hand's place and turn on the part.
- Hand poses tab: on a move it writes the pose of the KEY the slider stands on; between keys the sliders are off and
  say why; a key with no file starts from the fingers as drawn; REMOVE KEY moves the key's pose file into `removed`.

## Measured on the simulator `[verified-live 2026-12-14, simulator, n=1 run each unless said]`

**The three questions of the design note**
1. A joint write at PrepareRendering moves the part in the picture on EVERY gun (table below): the F2's bolt too (the old
   build wrote it at three points of the frame; one is enough here).
2. The game puts the part's joint back every game frame: while driven, the joint read before our write stood at the
   game's place in 5320 of 5880 frames and 572 of 653 (the rest: frames drawn twice). So a write that stops leaves the
   game's own slide at once.
3. "Back" is the parent joint's -z on every gun; every part's rest came from the joint's bind place
   (`get_BaseLocalPosition`), equal to its place at the first look on a loaded gun.

**Every gun, the part's move on frame 0 and frame 60 by the app's file** (tools/sim/gunsurvey.py; the guns given and taken
in hand by script, q_gun.lua). "Seen": the part plainly further back in the second picture, looked at by eye.

| Gun | Joint | Band title | Rows with the move | The joint went | Seen |
|---|---|---|---|---|---|
| LEMI | Slide | Slide rack | part, slide-left | 45.0 mm back | yes (barrel end bare) |
| M1911, V61 Custom, USM-AI, S.T.A.K.E, Samurai Edge | Slide | Slide rack | part, slide-left | 45.0 mm back | picture changed 9-12 %, hand over the slide: not judged by eye |
| F2 Rifle | Slide (its bolt) | Bolt rack | part | 45.0 mm back | yes (bolt handle back) |
| WCX | Handle | Bolt rack | part | 45.0 mm back | yes (small) |
| Dragoon | Lever | Bolt rack | part | 45.0 mm back | hand over it: not judged by eye |
| SYG-12 | Slide | Bolt rack | part | 45.0 mm back | hand over it: not judged by eye |
| W870 TAC | Slide (its pump) | Pump action | grip | 80.0 mm back | yes (the forend back) |
| M1897 | Reload_Slider (+ Bolt follows) | Pump action | grip | 80.0 mm back | yes (forend back, the bolt cover open) |

**The LEMI's slide through the app's own buttons** (tools/sim/partapp.py, messages to the buttons): the "slide, right" row
opened: the band says "Slide rack"; HAND ON: `puppet ON`, `LG took the slide (the kept hold)`, frame 0; 30 x step on:
pulled 0.50, the hand 22.5 mm back in the gun's axes; KEY HERE, 5 x back, 3 x up, 5 x roll +: the tune line "right 0
up 3 front -5 mm ... roll 5", tracks.json `{"at": 30, "pos": [0, 0.003, -0.005], "rot": [0, 0, 5]}`, the hand's target
moved by exactly that (99.6 / -67.3 mm against 96.6 / -62.3). Frames 15 and 45: half of it (up 1.5 mm).

**The hand rides:** frames 0 / 15 / 30 / 45 / 60 with no key: the hand's target and the drawn hand -39.8, -51.0, -62.3,
-73.5, -84.8 mm along the gun's z: 45.0 mm over the move, the drawn hand within 0.1 mm of its target.

**The fingers along the pull** (test pose files, moved into `removed` after): rest pose = the fingers as drawn, the key at
30 curled 45 degrees more. Index knuckle curl at frames 0 / 15 / 30 / 45 / 60: -32.2, -9.7, 12.8, 12.8, 12.8 (half way
at 15, the key's pose from 30 on: one pose file above the frame = that pose); the pose file named by the mod changes
from `LEMI @ slide` to `LEMI @ slide @ 30` at the key. Picture: `re8-140-lemi-keys-sheet.jpg`, top row.

**The magazine's move:** rest pose `LEMI @ magazine in hand`, a key pose at 60 curled 35 more: index knuckle at frames
0 / 30 / 60: -32.2, -14.7, 2.8. Picture: the same sheet, bottom row. Tefa's own six keys of the move untouched.

**A real pull by the robot's hand** (tools/sim/pullproof.py): the hand into the slide's zone, LG (docked), LT, then back
in 1 cm steps: pulled 0.22, 0.44, 0.67, 0.89, 1.00, the hand's place following the test key (up 1.3, 2.6 ... mm), the
pose file changing at the key; LT let go: pulled 0, the hand back at the rest hold. The W870's pump the same way (LG in
the front grip zone, LT, back in 2 cm steps): pulled 0.25, 0.50, 0.75, 1.00, the joint 20.0 mm per step, the hand with it.

## Left as it was

- Every test file is out again: the test poses are in `hand_poser/guns/removed` (named "test 2026-12-14"), the slide's
  test key is out of tracks.json, gripdata-learned.txt is the copy from before the pump pull. Tefa's files are his own.
- The guns given by script are in the modding save's case only while that run lasted (nothing was saved).

## Not established

- How any of it looks and feels worn; the pull's one-to-one feel; the slam home (0.07 s) seen by an eye.
- The five other pistols and the Dragoon / SYG-12 by eye (the hand covers the part in the survey's pictures); their
  joints went the same 45 mm by the same code.
- Travel lengths are the old build's (4.5 cm, 8 cm) for every gun: each gun's true travel is Tefa's to judge; a move's
  own `"travel"` in tracks.json sets it, with no slider for it in the app yet.
- A bolt's lift before its pull (F2), what a rack does to the rounds, sounds and rumble: not built (design note).
- A gun with no kept hold for the part (every gun but the LEMI): the app's HAND ON puts the hand at the zone's middle
  and it rides the part, but the fingers are keyed only once the hand DOCKS, which needs a kept hold: made the first
  time LG is pressed in the zone with the robot's or a real hand (leftgrip.cpp "the hand as it came, kept").
- The app's Hand poses sliders writing a key's file by a real click (the file's name and the tab's "between keys" line
  were seen; the write itself is the tab's old code with a new name).
- livecheck said "crashed after 422 s" when the game was closed by its own window close (tools/close-game.sh): the
  close, not a crash.

## RE8-136, the same session: the zone spheres with the hand inside (b232, b233; installed as b234 = b233, test console out)

- **The solid sphere's material has no opacity** `[measured 2026-12-14, simulator, pictures, n=1 ball]`: its 25 variables
  read live (tools/sim/q_ballmat.lua): BaseColor, Metallic, Roughness, Translucency, AlphaTestRef, the dirt set; no
  opacity or blend. Tried live on a drawn ball: BaseColor's alpha 0.3, ForceAlphaTest on, AlphaTestRef 0.2,
  Translucency 1: the ball stayed solid each time (Translucency only lets light through: a dark patch). So an OPACITY
  SLIDER cannot come from this material. Not tried: another alpha map on it with the alpha test (a dotted look).
- **b232, the no-material twin: not good enough** `[verified-live 2026-12-14, simulator, picture]`: the swap worked (hand on
  the part: the twin; hand away: the solid one), but the no-material squares look hides the gun too. pool.cpp's
  "see-through" for that look meant less than it says.
- **b233, the ball turned INSIDE OUT: works** `[verified-live 2026-12-14, simulator, picture re8-136-inside-out-sphere.jpg,
  n=1]`: each of the first eight spheres (six zones, pouch, well) has a twin with the same material and colour, one axis
  mirrored, so its near half faces away and is not drawn. While the left hand (the controller, or the app's hand) is
  inside a zone, that zone's twin is shown instead: the gun and both hands are seen in front of the sphere's far half.
  Hand away: solid again. Off: zones.json `"_visual": {"see_through": false}`.
- Not established: how it reads worn (the far half behind the gun in stereo); the pouch's sphere (reload.cpp asks its
  solid one only); the twin's rim looked lighter than its middle in the picture (lit from inside).
