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

## 13. The magazine that stayed on the gun (found by RT-031, 06:00; fixed 06:20)

**What was seen:** with the magazine "in the left hand", and even "out", it stayed drawn on the gun, at rest, full size, on the LEMI and the
SYG-12 alike `[measured; one picture]`. The reload itself worked (states, rounds, sounds), only the drawing did not. Most of the evening's
checks ask the mod's own word for where the magazine is, so they passed; `rackround SYG-12 empty` steers the hand by the DRAWN magazine and failed.

**Cause: tonight's own split of reload.cpp (97efa1a), so no build Tefa has worn has it** `[measured]`. The types in `reloadparts.h` (`St`, `Extra`,
`Pose`) sat in an anonymous namespace, which was right while one file included it. After the split two files did, through `reloadstate.h`, and a
shared `inline St g_st` with a type that is private to each file is itself private to each file: two copies. `frame()` moved one, `pose()` read the
other, which said "seated" for ever. It compiles without a warning and every self-test passed. Readout that showed it: `magdraw` "yes" (the drawing
step runs) beside `magwrite` asks 0 (it asks for nothing), with the state at 2.

**Fix:** the types live in the named namespace `vr8::reload::own`, their functions `inline`; `tools/build.sh` now refuses any header with an
anonymous namespace. Before / after on the pretend headset: magazine to the gun's well 0.1 cm -> LEMI 31.8, M1911 42.9, SYG-12 40.9 cm, 10 to 15 cm from
the hand; let go, it lies on the floor on all three `[verified-live 2026-12-29, n=1 per gun, pretend headset]`. RT-031 again: PASS (kept 10).

**New for the next hunt:** `tools/sim/magseen.py` (is the magazine really drawn where the mod says it is), `magdraw` and `magwrite` in evp_state.json,
and `off-live.txt` (switch names, read every second while the file is there: a part off and on with the game running; test only, never shipped).

**The other evening results, for the record:** RT-024 playround trip, RT-025 steerround F2, RT-030 seconds left_shoulder PASS. RT-026 accround failed first
because the church save's revolvers are empty (a fault of the check, it loads four rounds now), then PASS, 6 of 6 shots inside the 1.25 degree cone.
RE8-349 and RE8-353 were checked (gripround 24 of 24) in a run where the magazine itself was not drawn: the hands were right, the magazine's own look
is covered by magseen and by the full suite on the final build.

**The white ovals on the forearms** in this evening's pictures are the hand wall's own shapes: `wall.txt` in the game folder has its last number at 1,
as Tefa left it (note 2026-12-26c). Not a fault, left alone.

## 14. Steady light (RE8-236): first look

One spot, the church, pretend headset, mean picture brightness 0 to 255: the game's own 28.8, held at EV 6.4 (the shipped setting) 20.4, held at EV 5.0
26.4 `[measured, n=1 spot]`. It holds and lets go live. EV 6.4 is clearly DARKER than the game there; which number suits is Tefa's eye in the
headset, in a dark and a bright place. `evp_state.json` showed EV as 0.00 whatever is set (mended, section 16): the loader hands decimal numbers back as
doubles, as it does in fireclip.cpp `[verified-numerically]`; the readout was wrong, the setting itself works.

## 15. RE8-228 (calm arms), read only

The old `righthand.cpp` did four things: still fingers at the rest pose with a slow sway, only when NOTHING is in the hand; a firm grip kept for a
moment after a shot; the trigger finger's pull. Rebuild 2 has the still fingers (`fingers.cpp`) and the pull (`trigger.cpp`). Missing: the slow sway and
the firm grip after a shot `[inferred-static]`.

## 16. Four smaller things (06:30 to 06:50, pretend headset, nobody wore them)

**A decimal number read as 2.0, and the gun kick (RE8-133).** The loader hands a float result back as a double. `fireclip.cpp` asked "is it a float?"
first, and a float widened to a double leaves its last three bits in the low half, where two of the eight patterns read as the float 2.0 or -2.0
`[verified-numerically]`. So about one firing-clip frame in four could be read as frame 2 or -2, and the kick, which is laid along those frames, came out
uneven: the LEMI's furthest point was 5.8 to 9.9 cm from shot to shot in the shelved logs of 25 and 26 December, 8.9 to 10.3 cm over eight shots now
`[measured]`. Same keys, same size, steadier. `base.h decimal()` asks the double first; `mathtest` reads 4000 numbers both ways. The light's readout uses
it too: EV 6.40 now, and the game's own EV is 4.00, so switching the steady light off puts back 4.00 (it put back 0 before).

**Calm hands (RE8-228).** With nothing in the hands the fingers of both hands drift slowly, up to 2.5 degrees either way at the middle joints (`fingersway.h`, b178's
numbers), switch `fingersway`. With a gun in the right hand the free left hand is still, as Tefa asked on 2026-11-09. b178's other half, the just-fired
grip kept on the gun, was built, measured and taken out again: in rebuild 2 the right fingers stay on the grip by themselves, within 0.5 degrees
after a shot and while pacing, with it on or off `[measured, LEMI]`; only the index stirs for a moment about 3 s after a shot. `calmround.py` PASS.

**The game's weapon cross (RE8-343, F-705).** The robot can call it up now (`q_dpad.lua`: the pad's D-pad pressed inside the game). In all four directions the
game changed the gun and no cross was drawn from 0.27 s on; `app.GUIQuickEquip` is up and its layout reads visible = false `[verified-live 2026-12-29, n=5
presses, pretend headset]`. So the hide works for the D-pad's cross. Tefa DID see a cross on b323 (2026-12-27): either its first quarter second or another way of calling
it up; that needs one sentence from Tefa on when it shows. The game's own "Reload" line and the ammo count do show for a moment after a change.

**TILT on a hand sphere (F-742, RE8-355):** `tiltlook.py`: a long shape past the left fingertip stands, leans at 45, leans further at 80; TURN goes the
other way `[verified-live 2026-12-29, one picture each]`. The app's slider writes that same number (`pitch`).

## 17. The full round on the last build, and the fault it found (F-766), 07:06 to 08:35

The full suite and tonight's extra checks ran once on the build with scopelens: 34 of 39 lines passed. The five that did not, and why:

| check | cause |
| --- | --- |
| maground 2 of 10 | **F-766, a real fault, mine of the same night** (below) |
| gripround, steerround (its LEMI), playround bhold | order only: `magseen` left the LEMI's magazine on the floor and these start from a loaded pistol. `magseen` puts a fresh one in at its end now |
| playround bombhip | order only: it has to run first after a fresh start (its own note says so). First after a fresh start: PASS |

**F-766 `[measured, fixed, robot-checked 2026-12-29]`.** With the APP's own hand on (Enhanced VR Presence, HAND ON; all of maground's hand), a magazine pulled out went home again
by itself 0.15 s after it came into the hand. The 0.12 s hand-over glide of RE8-353 (`reloadpose.cpp`) went from the pulled place to the CONTROLLER, and the app's hand is
somewhere else: the drawn hand and its magazine flew 34 cm aside for a frame, that counted as "out of the well", and coming back counted as "brought home". On a head the controller
IS the hand, so a wear would not have met it `[inferred-static]`. It was hidden until 06:29 because the glide was dead before F-764 was fixed (RT-017 had passed at 05:45).
Fix: the app's hand is read before the glides (`pose()`), and nothing arms the well while the hand glides (`gliding()`).

New check `slowpull.py [worn] [guns]`: the magazine pulled out 1 cm at a time, by the app's hand or by the pretend controller (`worn`), must stay out and go home when brought
back. All ten guns PASS both ways. After the fix: maground 10 of 10, gripround 24 of 24, steerround 3 of 3, bhold, bombhip, magseen, spareround M1911, rackround LEMI, potround swap PASS.

Worth knowing: on the five pistols with their well 12.5 cm under the grip, and on the LEMI with its 16 cm well, a magazine only counts as "brought back" after it has been about
19 to 25 cm away. Pulled out less far and pushed up again, it stays in the hand until the hand goes further down once. That is how those wells were tuned, not tonight's change.

`testq.py` booked "MAGSEEN PASS" as a fail (it only knew lines starting with PASS or FAIL): fixed.
