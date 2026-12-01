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

## b199 worn (2026-12-01 22:5x-23:0x, Tefa in the headset) and b200
Tefa: *"6 yep 7 yes 8 i think there is either only one pose and two grip zones that land in the same spot, or just one
grip zone active for the slide - same with 9 the magazine - if the grip handle still has an activation zone, that needs
to be removed, so only hand on mag remains, otherwise they are too close to each other. 10 stays steady 11 yes 12 no all
seems good so far"*. So: the cup under the handle works, the top-of-slide hold works, the gun stays steady, letting go
gives the hand back, nothing strange `[verified-live 2026-12-01, n=1]`.
- The log: 14 takes of `slide-left`, **0 of `slide`**: b199 measured the zones from the DRAWN left hand (the IK target,
  about 7 cm from the controller), while Tefa's b178 zones were tuned against the REAL controller. The magazine and the
  two-handed grip zone overlapped (one take of the grip in the magazine tries).
- The magazine's hold was learned in play (`gripdata-learned.txt`: the hand as it came, 23:01:18).
- Tefa then: *"i think we have to now start doing things with grip zones active in window view"*.

**b200 (23:xx, Opus, built with the game closed on Tefa's word):**
- the zones come from `zones.json`, the Grip Zones window's own file (per gun number over "default", `x y z r on`),
  seeded with Tefa's tuned b178 file (installed only when the game folder has none; the window writes it there);
  re-read within a third of a second of a change. gripdata.txt keeps only the holds.
- measured from the REAL left controller in the world again (camera = the headset in the world), as b178 did.
- the two-handed grip zone is off on pistols (b178's rule: long guns only), so the LEMI's magazine stands alone.
- `zones_state.json` for the window, four times a second: the gun's number, ONLY this gun's zones (slide, slide-left,
  mag for the LEMI), each zone's size and the real hand's distance from its middle, and `spot` = the part held.
- Not yet: the spheres in the game (made objects: the object pool, rule 4, its own step).
- Built clean, installed, saved as `LEMI mechanics/v0.1.0-b200`. Unworn.

## b200 worn (23:1x-23:28, Tefa, the Grip Zones window in Window View) and b201
Tefa: *"5 has to have hand on the high capacity mag too, i think it looks different than the normal one 8 [screenshot]
it doesn't, and the description is wrong ... 9 it always lands in the same spot ... 10 still left side ... i still only
seem to have one, left, activation area for slide, need the right one as well again. 12 lands on the wrong spot, but if
this is showing as mag1, that is good for now. 13 i would rather do that with the spheres present."*
- **The real cause of "only the left slide zone"** (mine, in b199 and b200): `consider(p, joint_at(j, a), a)` passed
  the anchor by value while `joint_at` filled it; MSVC evaluates the arguments right to left, so each zone was measured
  around the PREVIOUS zone's anchor: the top-of-slide zone around the world's origin (zones_state.json: hand 9,901 cm),
  the magazine's around the slide. The "drawn hand vs real hand" reason given for b199 was at most a part of it.
- The window showed only the magazine: its slide row is named `part` (ZonesUi.cs); the `only` list said `slide`, and
  the left-side row is only shown beside it.
- **b201** (23:3x, Opus, game closed on Tefa's word): each anchor read first; `only` names `part`; the high-capacity
  magazine (`app.WeaponGunCore.get_customizeMagazine`, b178 magdisp) takes the hand to its OWN hold `mag-hc` (learned
  as the hand came the first time, like the normal one), logged at the gun line and when it changes. Grip Zones'
  magazine row reads "LG docks under it; B drops it into the hand, or with a spare in hand pull it out" (grip-zones-vr
  da372c0, rebuilt, self-test OK, installed). Unworn.

## THE RELOAD, as Tefa wants it (2026-12-01 23:2x, for steps 3 and 4) -- "functional but not too realistic"
*"still have the 2 mag system, it's cool and actually accurate to the flat game. so step 1 - have mag1 in the chamber
and take another mag, mag2 from the pouch 2- bring hand to the mag1, while holding mag2 with LG and it docks under mag1
that is still in the gun 3 - pressing B then releases mag 1, so it can be pulled out by the player and when it gets
pulled out completely, we model a hand animation that after the game knows that mag1 is now out of the chamber, hand
automatically inserts mag2, while still holding on to the mag1 that just got taken out of the gun. normally, if no
second mag is in hand, then hand just docks under mag1 and B ejects it into Ethan's hand. when no hand is docked, it
just falls on the ground or wherever it lands on and player has to grab a new one from the ammo pouch."*
1. Mag 2 from the pouch (LG at the left hip spot, step 3).
2. LG holding mag 2 near mag 1 (still in the gun): docks under mag 1.
3. B releases mag 1; the hand pulls it out; fully out -> an automatic hand move seats mag 2, the hand still holding mag 1.
4. No spare in hand: the hand docks under mag 1, B ejects it into Ethan's hand.
5. No hand docked: B drops it; it falls where it lands; a new one comes from the pouch.
Also wanted: the spheres in the game for tuning (Tefa: "i would rather do that with the spheres present").

## THE RACK, as Tefa wants it (2026-12-01 23:4x, for step 5): LT sets the zero
*"the way LT must work is, it is like an automatic zero for the motion controller position. because in VR hand travels
around and with LG gripped, motion controller can end up way off from where the ingame hand is, so one reason to have LT
required to rack a weapon, is for the game to register this controller position as the zero starting point for racking"*.
So: LG docks the hand on the slide (it stays on the slide however far the controller wanders); the moment LT goes down,
the controller's place right then is the zero; the slide follows only how far the controller moves from that zero,
along the barrel; LT up ends the rack. Where the controller was before LT never matters.

## b201 worn (23:4x-23:5x) and b202
Tefa: *"7 yep, works now"* (the window shows the slide's right side, its left side and the magazine), then
*"8 yes 9 yes 10 yes"*: the top-of-slide hold from the right, the left-side hold and the magazine each take the hand
`[verified-live 2026-12-01, n=1; the log: slide 2, slide-left 1, mag 6 takes]`. Step 2 works for the LEMI.
On the high-capacity magazine: *"i would rather just have Grip zones have the different gun parts listed"*: **b202**
(23:4x, Opus): its own zone (`zones.json` "mag-hc" over "mag") and hold, its own row in the Grip Zones window
(grip-zones-vr 339fc2f, installed), live only while fitted; the other magazine's row shows "not on this gun right now".
Unworn. **Next (Tefa: "spheres please for Grip zone and holster zones"):** the object pool (design rule 4) and the
spheres on it, then the holsters' spheres when the holsters come back (the pouch first, step 3).
