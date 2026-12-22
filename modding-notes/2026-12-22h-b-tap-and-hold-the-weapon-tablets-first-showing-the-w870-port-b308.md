# 2026-12-22h: B's tap and hold (T1), the weapon tablets' first showing (T2), the W870's shell port (b308)

Build PC, `/lm`, the OpenXR Simulator with the robot's hands. Nothing here was worn by Tefa. One saved build, **b308**
(four working builds in the session, only the last is kept: `builds.py` RE8-246/v0.1.0-b308, installed).

Tefa's answers this build rests on (2026-12-22 18:0x): layout "2 by 2 please ... and then the background has to be just a
square i think, with ornaments"; B's short press on letting go: "yes, right thumb has to do a little flick when let go".
Tefa during the session: "motion control X closes them", "if using quest layout of course" (menus are closed by the left X).

## T1: B has two jobs, told apart by time (RE8-246)

New `bbutton.cpp/.h`; bridge slot 66 `S_GAME_B` (0 = B as it is, 1 = nothing, 2 = pressed); `visceral_re8_bridge.lua` hands
it to `re8_vr.lua` as `__visceral_game_b`. In play the game never sees B directly: a tap (let go before 0.25 s) is handed
over afterwards as a 0.10 s pulse, a hold never. With the case (inventory) open the script hands B over as before.
`reload.cpp`'s magazine drop reads `bbutton::tapped()` instead of B's press. Switch `bbutton` in off.txt = B as before.

- `[verified-live 2026-12-22, n=2 guns, simulator]` `maground.py LEMI F2`: PASS (the tap, 119 and 138 ms, lets the magazine
  out; it is pulled 30 cm down and seated again).
- `[verified-live 2026-12-22, n=3, simulator]` B held 0.7 s: "B held" in the log, the magazine stays seated (LEMI); the M1897
  with 4 of 5 shells stays at 4.
- `[verified-live 2026-12-22, n=2, simulator]` the M1897: a tap starts the game's own reload (0 -> 5, then 4 -> 5).
- The thumb's flick: `bbutton::flick()` at the drop, `fingerwall.cpp` adds `bbutton::thumb_deg()` to the right thumb's bend
  (14 degrees over 0.18 s; tablets.txt line `flick <degrees> <seconds>`). `[compile-verified]` only: the picture tool takes
  4 pictures a second and missed it; the state file's number was read at the wrong moments. NOT SEEN by anyone yet: which
  way the thumb goes and how far is Tefa's to look at in the headset.
- The robot's tools press B for 0.12 s now (`puppet.py tap b 0.12`), it was 0.25.
- Menus: B was never "close" in this mod's layout; the left controller's X is (`re8_vr.lua`: Cancel). A B tap did nothing in
  the typewriter's save screen before and after this build `[verified-live, n=1]`.

## T2: the tablets' pieces exist and are seen (RE8-246)

- `poolmake.cpp/.h`: the pool's "make an object" helpers moved out of `pool.cpp` unchanged (tag `pre-split-2026-12-22`;
  `pool.cpp` 800 -> 681 lines). `poolshow.cpp/.h`: flat pieces from a model of the game's own files, by the pool's rules
  (file first, the model 2 s later, ready check, material once, never destroyed). `tablets.cpp/.h`: B held opens them.
- Where: in the room, around the right hand's place at the moment the hold began, 10 cm further from the head, facing the
  head; they stay put while B is held. Two by two in the holsters' quarters; one square backdrop 3 cm behind.
- The models (`data/tablets.txt`, read again within a second, so a model can be tried in a running game):
  - a tablet: `environment/props/resource/sm9x/sm91_166_villagememo/sm91_166_villagememo_00.mesh` + its `.mdf2`: a sheet
    of old parchment with drawings, 46.7 x 60.6 cm, lying flat in its file (turn 90 0 0), scale 0.26 = 12 x 16 cm;
  - the backdrop: `environment/props/resource/sm8x/sm84_176_menu/sm84_176_menu_00.mesh` + its `.mdf2`: THE DUKE'S OWN SHOP
    WALL (named by the game's `gui/prefab/guishopbg.pfb`; found by the reader), 123 x 68 cm, dark red cloth with a gold
    crest, a card and corner ornaments; pressed to a 46 cm square (scale 0.37, 0.68).
- `[verified-live 2026-12-22, simulator, pictures]` both draw from the pool with their own materials; the tablets open on
  the hold and close on letting go (`tablets.open` true / false, 5 pieces shown). Picture:
  `pictures-2026-12-22/tablets/b308-first-look-b-held.png`.
- Also drawn in the run: `sm26_042_plywood_00` (a 100 x 200 x 3 cm board, its origin at its foot), the test ball.
- The scene's meshes can be listed with their boxes: `tools/sim/q_meshes.lua` through `probe.py` (1,025 in the church scene).

### Dead ends and faults found

- `[disproved 2026-12-22, simulator, n=8 pieces]` **switching single materials of a piece off**
  (`via.render.Mesh.setMaterialsEnable(i, false)`, to show the wall's card alone): a piece with ANY material off drew
  nothing at all, and switching it on again did not bring it back. Taken out of the code. So "the Duke's card alone" is not
  to be had this way.
- A fault of my own, fixed in the same session: the backdrop kept the tablet's model when only the tablet's path changed
  (two version counters that could be equal); and the backdrop shared the tablets' turn and lay edge-on.
- `[verified-live, n=1]` **the tablets opened during the New Game storybook film** (no gun, `gun: 0`): "the hands are the
  player's" is true there. They must not open without play: OPEN.
- The pieces are lit by the scene only: in a dark room the red wall is nearly black. No glow variable in these materials
  (`BaseColor`, `Roughness`, ... listed for the plywood). OPEN: a look that reads in the dark.
- The robot's start slipped once of four: it began a NEW GAME (the storybook film). Closed at once by the game's own close;
  the save folder was the same by hash before and after (`savelib.py hashes`). And once its last A press opened the
  typewriter's save screen (closed with X, nothing saved). Both written into the control profile's KNOWN.md.
- 3 exception lines at every load of this session (`via.GameObject.getComponent` twice, `get_Transform` once, the same
  second), on all four working builds. NOT checked whether b307 had them: OPEN.

## RE8-207: the W870's shell port is on the gun now

- `[measured 2026-12-22, simulator, q_gunjoints.lua]` the W870's joints in the gun's frame (mm: left, up, to the muzzle):
  `LoadingGate_FK_0` 0, 29.0, 133.7; `ShotgunCartridge_FK_0` 0, 43.3, 280.1; `Slide` 0, 42.4, 446.7; `Trigger` 0, 35.7,
  62.6; `vfx_muzzle` 0, 73.9, 752.0; `Cartridge` -21.8, 79.3, 191.9.
- `shells.cpp`: a gun that has `LoadingGate_FK_0` takes that joint's place as the port; the turn and the way in stay the
  shell joint's.
- `[verified-live 2026-12-22, n=2, simulator]` `shelltest.py run` at the reach of 5 cm: step 2 "2.1 cm from the port",
  "sliding in", loaded 1 carried 19; again: loaded 2 carried 18.
- `[verified-live 2026-12-22, n=1, simulator]` the M1897 (no such joint, unchanged code): the robot's shell stopped 5.5 cm
  from its port (the mod's `port_d` 8.5 cm) and did not go in. NOT known whether b307 did the same (the earlier W870
  finding was "the hand stops short"); Tefa loaded it by hand on b279. OPEN, robot or headset.

## The reader (one background helper)

Two notes in `engine-research/inbox/`: `2026-12-22-reader-flat-models-and-the-emporium-wall-for-the-weapon-tablets.md`
(ten ranked models, the shop wall, a list of the game's paths found on this PC, the pairing rule of model and material);
`2026-12-22-reader-shape-b-the-kept-rounds-wait-in-the-carried-ammo.md` (RE8-223's save case as a diff proposal, NOT
applied; it also found `reload.cpp`'s own four counts are not cleared on a new player: same family as b306). Its
per-material boxes of the shop wall: the card is material 1, 42.5 x 52.5 cm, its middle at 0.312, 0.017, 0.003 m.

## NOT done

T3 (the four guns on their tablets), T4 (the pick and the take), T5 (quickcross out); the lit frames; RE8-223's shape B,
the SA-110's and GM 79's zones, b306's load case by the robot; RE8-224 onward.
