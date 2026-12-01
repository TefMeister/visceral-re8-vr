# 2026-12-01b: the LEMI back into rebuild 2, mechanics first: the plan (RE8-105)

Tefa, 2026-12-01 21:5x: *"we make sure that all the reloading and grip zones are functional, hand goes where is expected,
even roughly - it can always be tuned in later, but i want to make sure that the actual mechanics of every gun are all
working, it is just the visual hand posing that is left to do"*; *"let's bring them back one gun at a time"*; *"lemi now
please, and it needs a line added to hand poser - hand on high capacity mag"*.

Reference: b178 (`dev-archive/native/src`, `lua/`, `data/visceral_re8/*.json`), ported FRESH to the rebuild-2 rules
(`2026-11-25d-clean-rebuild-2-design.md` section 5: one joint writer at PrepareRendering, nothing at BeginRendering,
checked calls, the request gate, the object pool), never copied in whole. Design items in brackets.

## What b178's LEMI rested on (read 2026-12-01)
- the bridge passed grips, triggers, A/B/X/Y, both controllers' turns, rumble out, and many globals of Andyalpa's
  11,385-line holster script (`__vr_in_ammo_holster_zone` and friends): the magazine is taken from the AMMO POUCH, the
  left hip spot, which lived in that script. So the LEMI needs the pouch spot, not the whole holster system.
- left hand: `nodock` (the game's own left-hand dock off while LG is up), `zones` + `visceral_re8_zones.lua` +
  `whichpart` (the nearest part takes the hand), `re8_vrz_begone_grip.lua` (946 lines, the two-handed grip).
- magazine: `reload` (1,316 lines), `reload_pose`, `reload_throw`, `twomag` + `visceral_re8_mag2.lua`,
  `visceral_re8_magthrow.lua`, `magdisp`.
- slide: `rack` (963), `eject`; then `dryfire`, `recoil` (638), `haptics`; the `ik` hook on the arm solver is shared
  by rack and recoil.
- Hand Poser's game half: `dockpose` + `hand_poser.lua`; the spot list `hand-poser-vr/app/SpotNumbers.cs`.

## The order (each step built, installed, worn, then the next)
1. **The bridge's inputs and the gun readers** [3, 4]: grips, triggers, buttons, both controllers' turns, rumble out;
   the gun in hand, its id, the LEMI's slide and magazine joints; what each hand is doing. Read only, nothing moves.
2. **The left hand on the gun** [26, 27, 30]: LG near the gun takes it, the nearest part (front grip, slide,
   magazine) takes the hand, roughly posed from `grip_spots.json` / `hand_holds.json`.
3. **The ammo pouch** [19, pouch only]: the left hip spot; LG there takes a magazine.
4. **The magazine by hand** [32, 33, 34]: B drops it, the new one seated by LT or a push, two magazines, the throw,
   the magazine shows its rounds.
5. **The slide by hand** [35, 5]: rack when empty, the case leaves on the rack; the empty click [42].
6. **Recoil and rumble** [42].
7. **Hand Poser's in-game half** [28] and the new spot **"hand on the high-capacity magazine"** (Tefa): appended to
   `SpotNumbers.cs` LEFT_ORDER; Hand Poser's numbers are append-only (a new spot takes the next number, never
   renumbers), and poses are keyed by gun + spot name, so adding spots as we go breaks nothing. Renaming a spot would
   orphan its pose: never rename, add.
Then the next gun, given at game start by a one-gun dev giver (`visceral_re8_dev_guns.lua` cut to one entry).

## Step 1 built (b198, 2026-12-01 ~21:5x, Opus): the controls in, the gun reader
- Bridge slots 40-58 (`bridge.h`, `visceral_re8_bridge.lua`): both grips and triggers, X / Y / A / B, the grip axes,
  both controllers' turns, the right stick's click; written at UpdateHID only while the headset and controllers are
  active (zeros otherwise). S_COUNT 40 -> 64 (Lua and plugin installed together; the plugin does not check the length).
- `gun.cpp` (new): the gun in hand, looked up every 0.25 s while a weapon is out; its id, its kind (b178's table),
  its `Slide`, `Magazine`, `Magazine_second` joints; one log line per gun: `gun: LEMI (ri3046_Inventory); joints: ...`.
  The recorder's own lookup (b196/b197) moved here.
- The walk file is version 4: `lgrip,ltrig,rgrip,rtrig,lgrip_ax,rgrip_ax,buttons` at the end of each line.
- Built clean, the scans, maths check and ease test pass, the bridge script's syntax checked. Installed, saved as
  `LEMI mechanics/v0.1.0-b198`. Never run.
- **Checked by the next run** (any run with the LEMI drawn, nothing special to do): the log line names the LEMI and
  its joints; the walk file's controls move with the buttons; the gun columns are filled (b197's fix).

## Step 2 built (b199, 2026-12-01 ~22:1x, Opus): the left hand on the gun
- `leftgrip.cpp` (new): zones riding the gun, read from `data/gripdata.txt` (installed, re-read every 2 s when it
  changes): the LEMI's slide 12 cm, slide-left 10.9 cm (both on the Slide joint), magazine 10.9 cm (Magazine joint):
  Tefa's tuned b178 zones.json "3046"; the two-handed grip 10 cm around its kept spot. LG pressed inside one or more:
  the nearest in its own radii takes the hand (b178 whichpart). Held in the gun hand's frame until LG is let go.
  Holds: the grip = b178 grip_spots "3046", the slide / slide-left = hand_holds ":v2"; the magazine has none: the
  hand as it came is kept on the first take (`gripdata-learned.txt`, a line in gripdata.txt wins).
- The hand is placed by the left hand IK (app.PlayerHandTouch[FPS] HandIK[1]): its Target moved and `calc` run again
  in `jointwriter::flush()` (new `ask_hand_target`, before the joint asks), at PrepareRendering post, after praydog's
  last solve. The only setter calls stay in jointwriter.cpp (the build scan).
- `nodock.cpp` (new, b178's): praydog's left-hand dock is off while a gun is in hand: his
  `getJointIndexByNameHash` asks for the left hand IK's HashJoint2, returning into REFramework's module, get joint 0.
  The hook compares its own arguments with two atomics only (rule 8). Log: `nodock: praydog's left-hand dock is OFF`.
- off.txt switches: `leftgrip`, `nodock`. Walk file v5 adds `ldock` (0 free, 1 grip, 2 slide, 3 slide-left, 4 mag).
- Built clean (one warning fixed), scans / maths / ease pass; installed, saved as `LEMI mechanics/v0.1.0-b199`. Never run.
- **Unchecked, all of it on the nightly (b178 ran on the March build):** that praydog's dock still asks through that
  method (the log counts the answered asks); that HandIK is found (log `leftgrip: the hand IKs found`); that the IK's
  `Target` is the transform praydog steers (b178's rack assumed the same); that a second solve at PrepareRendering
  post draws (the joint writer's finger writes there do).
- **The check (headset):** LEMI drawn; LG at the front of the grip (cupping), on top of the slide, on the slide from
  the left side, at the magazine: each time the hand should jump onto that part and stay while LG is held, the gun
  not pulled about; let go = the hand follows the controller again.
