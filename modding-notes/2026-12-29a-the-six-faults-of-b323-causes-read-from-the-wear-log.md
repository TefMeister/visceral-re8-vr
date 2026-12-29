# 2026-12-29a: the six faults of b323, their causes read from the wear's own log

Build PC, night, /pd. Tefa asked at 02:58: "if you can do any work on the village, please do so after sh2 session finishes and
shut down the pc". The run read here: Tefa's b323 wear, 2026-12-27 22:59 to 23:38 (framework log, walkrec, the files as they lie in
the game folder). Tefa's words are in note 2026-12-27c.

## 1. Causes

| fault | cause | tag |
| --- | --- | --- |
| F-727 / RE8-350, wrong sub weapons at the holsters | the game folder still held the FIRST GUESS of `second_items.txt` (2026-12-25: left shoulder knife, right hip bomb, right shoulder mine). Tefa's answer (knife right hip, bomb right shoulder, mine left shoulder) went into the source copy on 2026-12-26, but the file is marked `keep` in files.txt, so `install.sh` never put it in. The log's start lines name the old three. The right hip gave nothing because it asked for a pipe bomb and the case held none | `[measured 2026-12-29, the installed file and the run's log]` |
| the same fault, three more files | `shells.txt` (no line for the two shells, RE8-296), `breech.txt` (no palm lines), `tablets.txt` (no eight-card layout) in the game folder are also untouched older defaults | `[measured 2026-12-29]` |
| F-724 / RE8-347, B and the last shot start the M1897's own reload | `reload.cpp` hands `reloadhook::block` a yes only for magazine guns and for the guns that open to load; the pump shotguns (rounds, pump) are never in it. Log: last shot 23:04:42, "the game's own reload plays" 23:04:46 | `[measured 2026-12-29, the code and the log]` |
| F-728 / RE8-351, the med drinks itself | the RG press at the right back spot presses the game's heal button at once (`heal::ask`); it is the press, not the letting go. Log 23:08:16.377 pressed, 23:08:21.392 "drunk: 1 before, 0 now" | `[measured 2026-12-29, the code and the log]` |
| F-729 / RE8-352, a long press with a gun in hand only puts it away | `holsters.cpp` `means_of()` answers "one meaning" when the spot's own gun is in hand, so the gun goes away at the press and the hold is never waited for | `[measured 2026-12-29, the code and the log]` |
| F-725 / RE8-348, the M1897's "hammer mechanism" | the hand's pull moved the slide and the bolt only. The game's own after-shot motion also drops the hammer at the shot, cocks it again and tips the shell carrier, on its own clock: section 5 | `[measured 2026-12-29, every joint of the gun through one shot, 166 frames]` |
| F-726 / RE8-349, the left hand will not dock at the LEMI | the magazine's zone stood 7 cm beside the gun, where b178 had put it for the CONTROLLER; zones are measured from the drawn palm since F-504 and nobody moved it: see section 2 | `[measured 2026-12-29, the walk file of the run]` |

"Only a med bottle at both shoulders": the log has no med at a shoulder. **Drawn with EMPTY hands the knife comes out and is gone again after
one frame** `[measured 2026-12-29, 3 of 3, the walk file: the weapon flag is up for 13 ms at 23:07:15.137, 23:07:20.674 and 23:07:58.662, each
18 ms after the holster asked for it]`. **It was praydog's own heal gesture, and the bottle at both shoulders was it too: section 3.** Drawn over something already in the hand (the shotgun, the mine) it stays, from the same spot with the
same held grip `[measured, the wear's other draws from 23:17:41 on]`; a mine drawn with empty hands and the grip held stays too. The
difference was not the empty hand but the med in the case.

## 2. F-726, the cause and the fix

- Tefa pressed LG 46 times with the LEMI in hand and the magazine IN, mostly with the palm under the handle, 14 to 20 cm below the gun's
  middle `[measured 2026-12-29, walk-20261227-230015.csv]`. The magazine's zone (4.6 cm) stood 7 cm to the gun's RIGHT: 0 of the 46
  were in it, 4 took the slide.
- That place came from b178, made for the controller (note 2026-11-04). F-504 (2026-12-21) made every zone be measured from the drawn
  PALM; this zone was not moved with it.
- Two smaller ones of the same family: the LEMI's learned "mag" hold parks the hand 12 cm beside the gun, and the two-handed zone (magazine
  out) hung from the wrist, not from the palm (4.7 cm further along the hand's own x).
- Disproved on the way: the hand wall pushing the hand off the zone (its pushes were 3 cm at most), and "the magazine is out" as the main case
  (it was only ever out for about 2 seconds at a time).

**The fix, with Tefa's wish RE8-353** `[compile-verified 2026-12-29; not run]`: one tall zone (13 cm long, 9 cm big) under the handle, the same whether
the magazine is in or out; docked there with the magazine in, the hand is DRAWN in the two-handed grip while it holds the magazine
(`leftgrip::masked()`); B from there takes the magazine out with the hand gliding to it; after a magazine goes in the hand rides in with it
and stays on when LG is held, else it glides back. Of the 46 recorded presses the new zone would have caught about 20; many of the others were
searching presses far from the gun. The old behaviour: `magfollow` in off.txt. Pose for Tefa to make: "LEMI @ front grip" (until then the
"magazine" one is worn there).

## 3. The knife that vanished, and "only a med bottle at both shoulders": praydog's heal gesture

REFramework carries a heal gesture of its own (`RE8VR.cpp`, `update_heal_gesture`, public source, read tonight): **RG pressed with the right hand
within 35 cm of the head and a little behind it, while the case holds a med**, puts away whatever the hand holds and hangs the med's bottle in it,
again every frame for half a second; RT then drinks it, RG let go puts it back. Our two shoulder spots lie inside that ring.

- Tefa's wear `[measured 2026-12-29, the walk file]`: all eight knife draws at the left shoulder were 20 to 23 cm from the head. The three that vanished
  (23:07:15 to 23:07:58) came while a med was in the case; the five that stayed came after 23:08:21, when the last one had been drunk. 8 of 8 fit.
- The robot `[measured 2026-12-29, healgrab.py on tonight's build before the fix]`: with a med in the case and RG behind the head on the LEFT, where no spot
  of ours is, the LEMI left the hand and our log said nothing. In front of the face it stayed.
- Disproved on the way: "drawn with empty hands" as the cause (`knifeempty.py` 3 of 3 and `knifetwice.py` 4 of 4 stayed at the right hip, outside the ring).

**The fix** `[compile-verified 2026-12-29]`: his gesture gets no inventory while our bottle part is on (`lua/re8_vr.lua`, `update_player_gestures`;
that is its own first way out); his block gesture, in the same call, is kept.

## 4. F-728, the med bottle: into the hand, only RT drinks it

The game's own bottle object is used (med item `setActive`, the weapon change's `removeWeaponWithNoAction`, the equip controller's `equipObject`; to drink
`requestUseItem(item, false, false)`) `[measured 2026-12-29, n=1 by hand on the pretend headset: in the hand and drawn; 4 meds then 3, the health full]`.
RG at the right back spot (or the med's card) takes it; it stays with RG let go; the same spot again puts it back; a weapon drawn sends it away; RT at
full health is refused and it stays. `medhand.*`, rules in `medrules.h` (self-test `medtest`). Switch `medhand` in off.txt: as in b323, and praydog's
gesture is back. For Tefa to make in Hand Poser: "no gun @ med bottle", right hand (until then the empty hand's pose).
Its model, should it ever be shown as one of our own pieces: `Character/It/it04/000/it04_000_AntisepticSolution_Medium` `[measured, the running game]`.

## 5. F-725, the hammer and the shell carrier

One shot recorded, every joint of the M1897 (`tools/sim/q_shotrec.lua`) `[measured 2026-12-29]`: the hammer falls 86 degrees at the shot; from 0.5 s after it
the game runs the pump (103 mm) and the bolt (94 mm), cocks the hammer in the first sixth of the way back and tips the carrier 20 degrees and down again;
all of it is over 0.85 s after the shot. During a hand pump hammer and carrier did not move at all. So that is what Tefa saw.
**The fix** `[compile-verified 2026-12-29]`: both are turned by how far the hand has the pump (`pumpparts.h`; the recorded numbers are its self-test); the
hammer falls at the shot and stays down until the pump; and a pump gun that is loaded by hand never has its pump moved by the game at all, so nothing
runs by itself after the LAST shot or after a pump quicker than the game's own. Switch `pumpparts`.

## 6. F-724, checked by the robot

`[measured 2026-12-29, pretend headset]`: an empty M1897 with 40 shells carried: the trigger and B each leave it empty; fired 3, 2, 1, 0 with a pump between, still
empty 4 s after the last shot; a pull without a pump is refused. (Setting the gun's round number directly, instead of by its own `reload(n)`, left it frozen
in its after-shot motion: a trap for test scripts only.) The robot's pump checks used the game's own dry-pull reload to fill the gun; they load by `reload(n)` now.

## 7. The game's own option for the weapon cross (RE8-343)

It is **HUD: On / Off** (`app.GameOptionDefineNames.HUD`, key 2026914405, On 3916196921, Off 2759152103) `[measured 2026-12-29]`. It is all or nothing: every one
of the game's 22 HUD screens answers yes to `app.GUIManager.isOptionHUDTarget`. So switching it off from the mod would take the ammo count and everything
else with it: not done, Tefa's to decide. The cross alone still needs our own hide.

## 8. The med bottle was not in the hand at first: the game empties the hand after us

`[measured 2026-12-29, pretend headset, frame by frame]`: the bottle was hung in the hand, and about 0.15 s later the game finished putting the old gun away and
emptied the hand with it. Our own flag still said "held". **Fix:** `medhand` asks whether the thing in the player's hand really is the bottle, and hangs it
again when it is not (every 0.05 s, 20 tries at most). A picture shows it in the hand. `medround.py`, 6 of 6: into the hand, it stays with RG let go, refused at full
health, put back by the same spot, a gun drawn over it sends it away, RT drinks it (4 meds to 3 in 2.8 s).

## 9. The left hand follows the magazine into the gun (RE8-353): built, switch `magfollow`

When the magazine goes in, the hand stays on it and is docked, in the pose of the front grip. Tefa's to make in Hand Poser: "LEMI @ front grip" (left hand).

## 10. TILT on a hand sphere (F-742, RE8-355)

The sphere's line was tilted about the joint's own x, which on a finger is the line itself, so TILT did nothing until TURN was not 0. It is now turned about two axes
square to the line (`fingermath.h aimed`). Self-test: 30 degrees of TILT move the line 30 degrees `[verified-numerically]`. Not looked at in the app.

## 11. The robot's checks on tonight's build, and two checks that were wrong

All on the pretend headset, 2026-12-29, not worn by Tefa: medround 6 of 6; healgrab 4 of 4; seconds right_hip; hammerround 4 of 4; bombhip; holsters; potround swap;
spareround M1911; rackround LEMI empty (after the fix below); maground LEMI F2; caseround M1897; pumpround W870; steerround F2 M1897 LEMI 3 of 3 and F2 by its
magazine; boltrightround; gripround 24 of 24.

Two failures were the CHECK's, not the mod's:
- **gripround "letgo":** `zoneround.py` thought a stretched zone ends at its radius; its edge lies half its length further out. The robot was still inside the LEMI's
  13 cm tall magazine zone when the check said it had left. `tall()` counts the length now.
- **rackround LEMI empty:** the robot was steered to the slide by its WRIST, so its palm hung 7.6 cm under the slide, inside the new magazine zone, and docked there.
  The mod measures the palm. **Does the taller zone get in the way of a real slide grab? No** `[measured on Tefa's own wear of 2026-12-27 23:00, n=4]`: in all four
  slide takes the palm was at the slide's height, 14 to 17 cm from where the magazine zone now ends. The robot is steered by the palm now and passes.

## 12. The automatic brightness held (RE8-236): written, NOT RUN

`steadylight.*`, settings `steadylight.txt` (read again every 2 s), switch `steadylight`. Same numbers as the script Tefa wore on 2026-10-29 ("it works! whatever you did
it works!", then contrast up by 0.2): AutoExposure off, EV 6.4, contrast 1.2, the per-area colour grading off, written every frame after the game's own late
update. `[compile-verified 2026-12-29]`, self-test 10 of 10. That verdict was for b178 on the DLSS branch with both eyes in one frame; this REFramework draws one
eye a frame, so it is to be looked at afresh. (The older `exposure.cpp` way, UseAutoExposure alone, did not work here: verified live 2026-10-29.)
