# 2026-12-09 (evening): hand poses step a, FIRE step a and the app's VR face (V1) built and proven on the simulator

Board rows RE8-107 (2e hand poses; the spheres), RE8-110 (FIRE), RE8-113 (one app). Build PC, Opus, `/lm` claim, Village on
the OpenXR Simulator with the robot hands, nobody in the headset. Tefa away ("pc all yours"); his answers to the three plans
are in note 2026-12-09 section 6 ("12 yes 13 retire 14 yes 15 public 10 we'll do it all from scratch 11 yes but you have
to explain how to use it later in a MS session 9 if you can please test it").

Installed: **b217** (= b216's mod; b216 in the store also held the dev probe's three files). Builds store:
`RE8-107/v0.1.0-b216`, `RE8-107/v0.1.0-b217`. Source: visceral-re8-vr 78f1b9a; enhanced-vr-presence a05cfaa;
hand-poser-vr 96fb742 (the kit's sync list).

## 1. Tefa's test 9, the spheres at the monitor, done by me

`[verified-live 2026-12-09, simulator, b216, pictures, n=1 run each]` The LEMI's magazine zone opened (zones_open.json, as the
Grip zones tab writes it): its sphere under the grip. Its x moved 6 cm in zones.json: the sphere moved. Its radius 10.9 ->
16 cm: the sphere grew. Its own numbers back: back. The row closed: gone within 5 s (the 3 s rule of b215). zones.json put
back byte for byte (checksum 1a1138716f91875e before and after). A 5 cm radius hides inside the hand from the monitor
view: that picture proves nothing. **Worth knowing:** in the Church save's room at night the sphere reads DARK (no paint:
the game's own unlit look), not the bright orange-and-white squares of a lit place.

## 2. Hand poses, step a: `handpose.cpp` (b216)

- Hand Poser's own per-gun files, format unchanged: `reframework/data/hand_poser/guns/<gun> @ <spot>.json`,
  `any gun @ <spot>.json`, and `<gun>.json` = the right hand's own pose on the grip. **From scratch:** the folder does not
  exist in the from-zero game; my test files were taken out again after the proof.
- Spots, left: magazine, slide, slide from the left, front grip (the dock); magazine in hand, spare in hand (docked on the
  magazine), old magazine in palm (the reload's state); "ready at <zone>" (in a zone, not holding; falls back to "ready").
  Right: the gun's own pose; "trigger pulled" while the right trigger is held. Finger joints only (15 a hand).
- Eased 0.12 s, files looked at again every 0.5 s (a file changed on disk shows within a second). `fingers.cpp` leaves a
  hand `handpose` holds; `handpose` runs first in the frame, so there is never a second ask for a joint.
- **The engine's LocalEulerAngle order, measured:** `q = qy * qx * qz` `[verified-live 2026-12-09: five finger joints,
  get_LocalEulerAngle against get_LocalRotation, |dot| >= 0.99998; the other five orders 0.82-0.97]`. The first build used
  X-then-Y-then-Z: a pose with three non-zero angles came out 16 / -15.5 / 19.5 for 10 / -20 / 20; fixed, then exact.
- Proof `[verified-live, simulator, n=1 each]`: right hand, `LEMI.json`: the index finger read back exactly the file's
  angles (75 / 80 / 60, and after a live change 10 / -20 / 20), joints not in the file stayed the game's. Left hand on the
  app's puppet: on the magazine zone with LG -> spot "magazine", file "LEMI @ magazine" (exact); LG let go -> "ready at
  magazine", file "any gun @ ready" (exact). The state file says both (lspot / lpose / rspot / rpose).
- The joint writer's "refused" count rises while the app's hand is docked: the dock and the puppet both ask for the left
  hand's IK target (the dock wins by design, puppet.h). Not the fingers; there is no log line for those (only a count).

## 3. FIRE, step a: `fireclip.cpp` (b216) and the Timings tab

- evp.json `fire` / `fire_seq` / `fire_frame`. Armed, the next change of the gun's motion layer 0 is the shot: held there
  with every body layer whose clip changed with it. `[verified-live, simulator, LEMI, n=4 shots]`: clip 1 (was 5), 42
  frames, body layers 1, 2, 9, 10 (2422) and 8 (3000), exactly as found on Fable; held 26 s (1572 frames) and stepped 0 /
  3 / 8 / 20 (pictures: the slide back on frame 3); let go: gun back to 5, the body to 2420 / 9300, every speed 1.0.
- **The loader hands float results back as doubles** (get_EndFrame read 0 as a float, 42 through Lua): read as eight bytes,
  the float when it is a real number, else the double (rec.cpp saw both kinds before).
- The app: Timings tab, FIRE (on the desktop face it then pulls the robot's trigger itself, half a second later; in the
  headset the player pulls), LET GO, PLAY SLOW (greyed: step b), the slider on the clip's real frames, ◀ ▶, a tick for Q / E
  and the right stick. Proven from the button `[n=1]`: held on frame 0, three frames on, let go.
- Owed to Tefa (his word): a `/ms` session that walks him through using it.

## 4. The one app, V1: the VR face (Enhanced VR Presence)

- The kit's controller files (Nudge.cs, NudgeNav.cs, SliderUndo.cs) come in through hand-poser-vr's `tools/sync_kit.py`
  (Enhanced VR Presence added to its list). `Face.cs`: FACE button AUTO / VR / DESKTOP. On the VR face the fly strip and
  the move timeline hide, the controller help line takes the fly strip's place, a zone opened only lights its sphere (no
  app hand), and the Grip zones sliders answer LT / LS / A / RS / B / X / Y as in every poser app.
- **AUTO's signal:** Window View's shared block is NOT enough: its layer makes the block inside the game on the simulator
  too. Its CONTROL mode (the left stick clicked in) is; once seen, the VR face stays while the block is there.
- **Window View's controller actions are not attached on the simulator** (`pointer_ready` 0): the robot's stick click
  does not reach it. The test stood in for it: `tools/sim/evpdrive.py`'s FakePad writes only the button fields of the real
  block. X / Y / A answer only in the window clicked last (the yellow strip): Window View's pointer click does that;
  `evpdrive.point()` posts the same click.
- Proof `[verified-live 2026-12-09, simulator + stand-in block, n=1]`: the face switched by itself when control mode came
  on; a zone opened on the VR face: puppet off, its sphere's row open; LS walked onto a slider, RS +1 then +5 mm into
  zones.json, X undid the last step, Y redid it; zones.json put back byte for byte.
- Not tried in the headset, not seen by Tefa. The repo goes public on Tefa's word "15 public" once the VR face has
  worked in the headset (his own condition in the plan: "public once the VR face works").

## Tools added or grown

- `tools/sim/evpdrive.py`: drives the app from outside (controls by their words, BM_CLICK, a pointer-style click, a picture
  of the window) and stands in for Window View's controller block.
- `tools/sim/puppet.py`: `lclick` / `rclick` (the robot's stick clicks).
- `tools/sim/evp.py`: `fire`, `fire_seq`, `fire_frame`.

## Not established

- Any of it in the headset; the VR face's rows at headset size (no bigger rows yet); FIRE on any gun but the LEMI; PLAY
  SLOW and the flash; the kick keys; hand poses on the reload's spare / palm spots (built, not driven); "slide at the back".
