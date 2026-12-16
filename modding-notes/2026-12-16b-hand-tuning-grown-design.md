# 2026-12-16b: RE8-150..154, the hand tuning grown: the design (and RE8-164's outline)

Build PC, Fable, no game running (another session had the PC for Ashes). Written from the source and the notes; nothing here
was measured today. Tefa's words for each piece are on the board rows RE8-150 to RE8-154 and RE8-164. This note is the
design the builds follow; every piece waits for Tefa's yes on the questions at the end. Earlier designs it builds on:
`2026-12-14-re8-140-part-moves-design.md` (keys on how far a part is pulled) and `2026-12-09b` (the pose files).

## What there is today `[inferred-static 2026-12-16, the source read]`

- **The hand's PLACE** can be tuned in one situation only: on a key of a part's move (slide, pump, bolt) or of the
  magazine's move, with six move buttons and six turn buttons that are grey everywhere else (MainWindow.cs `Nudge`,
  PartMoves.cs `Turn`). A row with no moving part (the magazine zone, a front grip that is no pump) has no way to move
  the docked hand at all: its hold is "the hand as it came, kept" (leftgrip.cpp) and stays that.
- **The magazine in the hand** sits by a hold measured once per gun while the hand is docked under the seated magazine
  (reload.cpp `g_hold`, kept as `maghold <gun>`), or by b178's numbers before that (`DEFAULT_HOLD`). No file moves it.
  **The spare** sits at a fixed 3 cm beside it (`SPARE_OFF_M`). Hand Poser's two boxes (MagBox.cs: mag_hold.json,
  mag2.json) belonged to the old build; rebuild 2 reads neither.
- **A hand inside a zone, not holding** is drawn where the controller has it; its fingers take ONE pose for the whole
  zone ("ready at slide"), handpose.cpp `left_chain`. Nothing depends on how deep in the zone the hand is.
- **The spots that have a pose** are the ones the mod's `left_chain` can name: the four docks, magazine in hand, spare in
  hand, spare docked, old magazine in palm, "ready at" each zone; the right hand: the grip and trigger pulled. The Hand
  poses tab poses the spot the hand is AT (`state.LSpot` / `RSpot`), so a spot is reachable only by driving the game
  into it. The standalone Hand Poser listed every spot with its number (SpotNumbers.cs: L1.., R1.., H1-H4, A, M, F).
- The holsters (H1-H4), the guard, the map and first aid are not in rebuild 2 yet (RE8-160; the others come when Tefa
  reaches them in play), so they cannot have a pose today whatever the app does.

## The idea in one line

**One band of six sliders, always there, that always moves exactly ONE named thing; and every thing it can move is "a
place and a turn (and the fingers) on a frame of a move".** The five rows are five kinds of that one thing.

## 1. RE8-154: THE HAND BAND (app only; needs no change in the mod)

- A new band between the timeline band and the open tab's page, on every tab: one line that names what is being tuned,
  then six sliders in TWO rows of three (wider, not taller): **left / right, down / up, back / front** (1 mm a step,
  Shift 5, range 150 mm each way) and **tilt, turn, roll** (1 degree, Shift 5, 180 each way). Each has the tick box for
  Q / E, its own undo / redo / reset (the Holsters rows' pattern) and its number. The window grows down by about 100 px.
- The twelve small buttons under the big slider (six nudges, six turns) go: the sliders replace them. KEY HERE, REMOVE
  KEY, FINISH FROM HERE, REMOVE FLAG and HOLD stay where they are.
- **What the sliders move, decided in this fixed order (the first that is true), and always said in the band's line:**
  1. a part's move is on the big slider: THE HAND ON THE PART at this frame (mm and degrees from its kept hold);
  2. a zone's approach is on the big slider (section 2): THE HAND ACROSS THE ZONE at this frame (from where the
     controller has it);
  3. the magazine's move is on the big slider: THE MAGAZINE at this frame (from its seat);
  4. the hand is held on a zone with no move (HAND ON on the magazine zone, a plain front grip): THE HAND'S HOLD on that
     part (section 3);
  5. a spare is in the hand: THE SPARE MAGAZINE (section 4);
  6. a magazine is in the hand: THE MAGAZINE IN THE HAND (section 4);
  7. none of these: the sliders are grey and the line says the two quickest ways to light them.
  Three lit buttons at the band's right end pin a choice the order would not make: **AUTO** (the order above),
  **MAGAZINE IN HAND**, **SPARE** (during the magazine's move both the move's frame and the magazine in the hand are
  there; AUTO takes the frame).
- A slider moved on a frame that is no key makes that frame a key first, at the value drawn there (the kick panel's
  rule, RE8-161: nothing jumps, nothing is grey on a move).
- The band's line is the proof of its own effect: it shows the six numbers as the file has them after each change
  (read back, not echoed).

## 2. RE8-153: THE HAND ACROSS A ZONE (mod + app)

- **One number: HOW DEEP the hand is in a zone.** 0 at the zone's edge, 1 at its middle: `1 - distance / radius`, the
  hand's controller point against the zone's sphere, exactly what leftgrip.cpp's `nearest` already measures. Only while
  the hand is in a zone and NOT holding (the moment LG takes hold, the dock and the part's move take over).
- **A move per zone row, on that number: `near-<row>`** in tracks.json, 60 steps, the same key format as a part's move
  (`pos` metres and `rot` degrees in the gun's own axes). Frame 0 = at the edge, frame 60 = in the middle. A key's place
  and turn are **the drawn hand's shift from where the controller has it**. The key at frame 0 is locked at zero, so a
  hand that crosses the edge never jumps.
- **The fingers:** the spot is "ready at <zone>", as today. The file there today (`<gun> @ ready at slide.json`) is the
  key at frame 0 = the pose at the edge; a key at frame N has `<gun> @ ready at slide @ N.json`; handpose.cpp blends the
  files either side of the frame (the code RE8-140 added, asked by a second source).
- **The mod:** a new part `approach.cpp` (its own switch "approach" in off.txt). Each frame, after `leftgrip::pose()`:
  hand in a zone, not docked, no magazine carried, a `near-<row>` move with any key that is not zero: it takes the left
  hand's target as it came (the controller's, or the app's hand), adds the keys' shift at the frame, and asks the joint
  writer for it. Owner order: after LeftGrip, before Puppet (a docked hand stays the dock's; the app's free hand is
  shifted like a real one). `approach::live_move()` gives handpose.cpp the move, spot and frame.
- **At the monitor:** with a Grip zones row open, a button **HAND APPROACH** beside HAND ON. It holds the app's hand on
  the line from the zone's edge to its middle and the big slider walks it in: "AT THE EDGE" ... "IN THE MIDDLE". The side
  the hand comes from is where the robot's left hand was when the button was pressed (LEFT HAND mode places it), or
  from the gun's left when the hand is already inside. evp.json: `"zone": "<row>"`, `"move": "near-<row>"`,
  `"step": n`, `"near_dir": [x, y, z]`.
- **Which step runs last** `[inferred-static 2026-12-16, wall.cpp and jointwriter.cpp read]`: the hand wall reads the
  hand IK's target itself, adds its push and asks for the hand (owner Wall); two asks for one hand in a frame = the
  first in the owner order is drawn, the other refused. An approach that ASKED would switch the wall off for that hand.
  So for a real hand approach does not ask: it MOVES THE TARGET NOW (`jointwriter::move_hand_target_now`, the kick's
  way), running after leftgrip and reload and before the wall, so the wall reads the shifted target and pushes on top
  of it. For the app's hand (the wall stands down under the app anyway) it asks, placed before Puppet in the owner
  order. The proof it must give on the simulator: the drawn hand's place against the controller at frames 0 / 30 / 60
  equals the keys' shift (the RE8-140 proof, the same script), and the wall's push count still rises with a key set.

## 3. THE HAND'S HOLD on a part with no move (comes with RE8-154's item 4; mod: a few lines)

- Every Grip zones row gets a hold key whether or not its part moves: a move `hold-<row>` with one key at frame 0
  (`pos`, `rot`). leftgrip.cpp adds it to the docked hand's target the way it adds a part move's shift. A row whose part
  moves needs none: its move's frame 0 is that key already.
- This replaces the old Hand Poser's DOCK box. The kept hold itself (gripdata-learned.txt) is never rewritten: RESET on
  the six sliders is always "the hand as it first took hold".

## 4. RE8-151 MAGAZINE IN HAND and RE8-152 SPARE MAGAZINE (mod + app)

- **One new file, `magtune.json`**, read twice a second:
  `{"3046": {"hold": {"pos": [x, y, z], "rot": [tilt, turn, roll]}, "spare": {"pos": [...], "rot": [...]}}, "default": {...}}`
  metres and degrees, IN THE MAGAZINE'S OWN AXES (up = along the magazine toward the gun, front = toward the muzzle), so
  "up" on the slider is up along the magazine whatever way the hand is turned (the Weapon tab's lesson, RE8-127).
  A gun with no entry uses "default"; "default" starts as today's numbers (no shift; the spare 3 cm beside).
- **reload.cpp:** `hold()` becomes the measured hold times the gun's "hold" shift; `spare_off()` the gun's "spare"
  place. Both go through one new small file (`magtune.cpp`), because reload.cpp stands at 783 of its 800 lines.
- **No jump at the gun:** a seated magazine must sit in its seat whatever the tuning says, and the dock holds the hand
  by its own hold. So the "hold" shift FADES IN over the pull-out (0 at the seat, all of it once the magazine is out,
  PULL_OUT cm) and FADES OUT along the guided way in (by the path's step). The seat always wins at the seat.
- **The app:** items 5 and 6 of the band's order. To get there at the monitor: AMMO with the magazine out gives a
  magazine in the hand; AMMO with it still seated gives a spare (reload.h's step 1); Magazine insert gives the gun's own.
  The band's line says which gun's entry is written; a button COPY TO EVERY GUN writes "default".

## 5. RE8-150: A POSE FOR EVERY SPOT (mod: small; app: a list on the Hand poses tab)

- **The Hand poses tab gets the spot list** as a column at its left (the window gets wider, not taller): every spot of
  the gun in hand with its number (the standalone app's SpotNumbers.cs through the kit's sync, the same
  spot_numbers.json, so L5 stays L5), a filled dot when it has a pose, and a mark on the spot each hand is at now.
- **Click a spot = SHOW IT:** the mod draws that spot's fingers on the hand right now, wherever the hand is, and the
  tab's sliders write that spot's file. evp.json `"show_spot": {"hand": "l", "spot": "<name>"}`; handpose.cpp uses that
  one spot for that hand while the app says so (gone with the app, as every app switch). FOLLOW THE HAND puts the tab
  back on the spot the hand is at (today's behaviour). So "old magazine in palm" or "spare docked" can be posed without
  walking the game into that half-second.
- **GO** beside a spot the app can drive the robot into: the docks and "ready at" (HAND ON / HAND APPROACH), magazine in
  hand (Magazine insert), spare in hand (AMMO), trigger pulled (RT HELD). Fingers alone do not show how a pose sits on
  the part: for those spots GO is the honest view, SHOW the quick one.
- **New spots in the mod** (each is a few lines in `left_chain`):
  - "free": the left hand with a gun out, in no zone (today: no spot, the game's own fingers);
  - "ready at pouch" (A): the hand inside the pouch's sphere, nothing held (reload.cpp knows it);
  - "empty hand" for each hand with no gun out (today handpose.cpp stands down with no gun).
- **Not today, and why:** H1-H4 need the holsters back (RE8-160: each holster then names "at <holster>" for the hand
  inside it, both hands, and the list shows them with no further work); the guard, the map and first aid get their spots
  the day those are rebuilt. "Slide at the back" is no spot any more: it is the rack move's last key (RE8-140).

## The order to build in (each a numbered build, tried by Tefa before the next)

| Step | What | Mod | App | Proves itself by |
| --- | --- | --- | --- | --- |
| A | the hand band on today's keys (part move, magazine move) | none | the band, the old 12 buttons out | the band's line reads the numbers back from tracks.json |
| B | the hand's hold on a row with no move | leftgrip.cpp: `hold-<row>` | band item 4 | the docked hand's target moved by exactly the key (evp_state.json) |
| C | MAGAZINE IN HAND, SPARE | magtune.cpp, reload.cpp two calls | band items 5, 6, the pin buttons | the magazine's place against the hand joint before / after; seated place unchanged |
| D | the spot list, SHOW, the three new spots | handpose.cpp | the list, GO | the state file names the shown spot and its file |
| E | the hand across a zone | approach.cpp, puppet.cpp `near_dir` | HAND APPROACH | drawn hand against controller at frames 0 / 30 / 60 = the keys |

A needs no game to build and can be looked at with the app alone. B to E are compile-checked without the game and
proven on the simulator (the scripts of 2026-12-14b: partapp.py, pullproof.py) before Tefa tries them.

## RE8-164, each finger joint with its own collision: the outline only (its own Fable session, with the game up)

Tefa: "each individual finger's joint has it's own collision with the rest of the body, weapons and the game world".
Today (wall.cpp): one ball per hand and a tube per forearm, hand against the other hand and forearm only, answered by
moving the whole hand's target. What a design must settle, and what must be MEASURED first (none of it is known):

1. **The shapes:** a ball per finger joint (15 a hand) sized from the bone to the next joint, the palm, the forearm.
   To measure: can the pool draw 30 to 40 small spheres for SHOW THE SHAPES without costing frames.
2. **What they meet:** (a) the other hand's shapes and the body (chest, head, upper arms as tubes on the body's joints):
   our own maths, cheap; (b) the gun: tubes and boxes on the gun's own joints (barrel, slide, grip, magazine), sizes on
   the Collision tab; (c) the game world: the engine's own sweep or ray test per fingertip. To measure: which physics
   call a native part may make at PrepareRendering, and what 10 of them a frame cost.
3. **The answer, two levels:** the whole hand pushed out (the wall, as now) when the palm or wrist would go in; a single
   finger bent open or shut when only it would go in, so fingers wrap what they touch.
4. **Which step runs last:** a bent finger is a finger joint, and handpose.cpp asks for the finger joints first in the
   frame (owner HandPose). So the finger answer cannot be a second ask: collision hands handpose.cpp a limit per finger,
   worked out from the joints as drawn in the frame before (one frame late, eased), and handpose applies it on top of
   the pose. The whole-hand push stays the wall's.

Not designed further here: it needs the live game for 1 and 2. GATE: FLAT (the simulator), MODEL: FABLE.

## Questions for Tefa (the builds wait on these)

1. The hand band: six sliders in two rows of three under the big slider, the twelve small buttons gone. Yes?
2. The hand across a zone: frame 0 at the zone's edge, the last frame in its middle; what the sliders move is the drawn
   hand away from where your real hand is. Yes? And when LG takes hold: should the hand glide into its hold (about a
   tenth of a second) or snap as now?
3. The magazine in the hand and the spare: tuned per gun, with COPY TO EVERY GUN. Yes?
4. Clicking a spot in the list shows its fingers on the hand wherever the hand is. Yes? And do you want poses for a free
   left hand (gun out, away from it) and for empty hands (no gun)?

## Step A built the same day: the hand band (app only; enhanced-vr-presence, no mod change, no game run)

- `app/HandBand.cs` (new), `Link.SetKeyValue` / `KeyValues` (Tracks.cs); the six nudges, the six turn buttons and the
  TUNE line are out of TabMoves.cs; the window is 60 px taller. Q / E step the ticked band sliders on every tab.
- **Proof with NO game** `[verified-numerically 2026-12-16; the app's own window against a stand-in game folder, n=1 each]`
  (`enhanced-vr-presence/tools/look_handband.py`: a stand-in state file, the app's buttons pressed by messages, its
  saves sent to a test folder with the new `--setups` switch; the real saves' checksums the same before and after):
  - the magazine's move, frame 10 (no key): the down / up slider pressed: tracks.json got a key at 10 with `pos`
    [-0.0008, 0.088, -0.0192]: the number asked for, the other two as drawn there; tilt / turn / roll grey;
  - the LEMI's "slide, right" row, HAND ON, frame 10: down / up and roll pressed: `{"at":10,"pos":[0,0.088,0],"rot":[0,0,-43]}`;
    the band's line read back "down/up 88 ... roll -43", the frame's mark amber, the two sliders' undo lit.
  - Pictures: `pictures-2026-12-16/re8-154-hand-band-part-move.jpg`, `...-magazine-move.jpg`. Self-test: 84 checks pass (4 new).
- **Not established:** anything with the game running (the hand in the picture following a slider: the mod reads the
  same keys as before, so it should, but it was not looked at); a real mouse drag; Q / E; how the band reads at
  Tefa's screen; the VR face (the band hides with the timeline there).
- **To mend at the next simulator run:** `tools/sim/partapp.py` presses the old nudge and turn buttons by their words;
  it must press the band's sliders instead (look_handband.py's `press`).
