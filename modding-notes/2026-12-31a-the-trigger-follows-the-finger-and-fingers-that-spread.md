# 2026-12-31a: the gun's trigger follows the finger (RE8-210), fingers that spread sideways (RE8-170), the spare's last checks

Build PC, /pd with the robot on the pretend headset, Opus. Tefa, 2026-12-31 02:11: "carry on, please keep an eye on memory as another
session is working on 3d asset creation ... if you do run low on memory, please pause until the other session finishes work, then carry
on with all the Fable jobs one after another". The three jobs carry `MODEL: FABLE` on the board; Tefa was asleep, so they were done on Opus.

## 1. RE8-210: the gun's trigger stands exactly as far as the real one is pulled

Tefa (2026-12-20): "for the finger to start curling without any dead zone with the right trigger button, and half way through pressing it
down it fires the gun, then pressing the right trigger to the end also presses the gun trigger to the end in game".

**Why it was not possible before.** praydog's REFramework asks the headset for both triggers as yes / no only: an action named `trigger`
bound to `/user/hand/{left,right}/input/trigger`; the script layer has no call for the amount `[inferred-static, the library's strings]`.

**The way in.**
- `dinput8.dll` reaches `openxr_loader.dll` through a DELAY import table: 39 functions, `xrCreateAction`,
  `xrSuggestInteractionProfileBindings`, `xrGetActionStateBoolean`, `xrGetActionStateFloat` among them `[measured, file]`.
- Our library starts 0.4 s before praydog opens OpenXR (13:01.974 against 13:02.405; the actions are made at 13:03.075)
  `[verified-live 2026-12-31, n=1 log]`, so three entries of that table can be ours in time.
- `pullread.cpp`: when his yes / no action `trigger` is made, a second action of kind "amount" (`visceral_trigger_pull`) is made in the same
  set; when he hands over the buttons of a controller, ours is added (`.../input/trigger/value`); if the headset refuses the longer list, his
  own list goes in as it was. When he asks "is the trigger pressed", the amount answers: yes from 0.50 up, no again under 0.40.
- The delay stub writes itself back over the table entry when it is called once, so our three functions call the library's own exports
  (GetProcAddress), never the old entry.
- Everything that asks for the trigger hears the same answer: the game, the menus, the mod. No amount = his own answer, untouched.
- Switch `pullread` in off.txt. Through SteamVR's own way none of it runs (then the old short travel of RE8-209).
- `trigger.txt` may carry a 5th and a 6th number: fires at, lets go at.

**The finger.** With both a gun's own hand pose and a "trigger pulled" pose, the fingers stand between the two by the pull (`handpose.cpp`,
`trigger_of()`). No gun has a "trigger pulled" pose yet (Tefa makes the poses), so today only the gun's own trigger moves with the pull.

**Checked with no game** `[verified-numerically 2026-12-31]`: `pulltest`, 17 checks, the hand-written OpenXR structs compared with the real
`openxr.h` as well.

## 2. RE8-170: fingers give way sideways too

Tefa (2026-12-16): "i think fingers also need to separate, not just curl". The sums are `spreadmath.h`, the game side is in `fingerwall.cpp`.
- A finger has a second number: a turn at its knuckle alone, about the line square to both the bend and the bone, fed by the part of the
  way out that lies across the bend. From the side = spread, from above or below = bend, between = some of each.
- The one beside it goes along: the room the pose leaves between the outer two bones is used up first, then a pushed finger takes its
  neighbour with it (found exactly in one go, so no back and forth). A touched finger wins over a free one, two touched ones share.
- A curled finger spreads less, a fist hardly at all. A hand that holds a gun or a magazine keeps its fingers where they hold.
- At most 3 degrees a picture out, 2 back; limit 15 degrees (the thumb 12), a new last number in `fingerwall.txt` and a new slider
  "finger spread" (`collide.spread_max`; 0 = off). Switch `fingerspread` in off.txt.
- Both turns of the knuckle go into the ONE extra turn the joint writer takes per joint.

**Checked with no game** `[verified-numerically 2026-12-31]`: `spreadtest`, 26 checks: two hands made of numbers push each other with the
shipped sums; a finger pushed in between index and middle: 8.7 degrees each way, the ring finger 6.3, the little one 3.8, from 7.3 mm
inside to touching, no swing; two hands folded into each other lie still after it.

## 3. The robot: a press the game never saw

The 3D window had the processor at 85 to 99 %, Village drew about 26 pictures a second with holes in between. A 0.15 s press of the robot
fell between two pictures: in RT-107 the log has the hand in the right shoulder spot from 02:28:30.96 to 34.42 and no RG line, so the LEMI was
never put away and the check read the LEMI's magazine instead of the spare's `[measured, log]`. The mod now counts the presses it saw
(`"seen"` in the state file, `bbutton.cpp`), and `puppet.py tap` makes a press again only when the game never saw it, and says so
(`__pycache__/lost-presses.txt`). A press that was seen is never repeated, so a real fault still shows.
The lost menu press of RT-096 on 2026-12-30 fits the same cause `[hypothesis]`.

## 4. The spare handgun's queue on `e10275cf60ac88c0` `[verified-live 2026-12-31, simulator, n=1 each]`

PASS: RT-096 options screen, RT-097 sounds and racking, RT-099 med drink, RT-100 two-handed steering (F2), RT-101 accuracy, RT-102
secondgun, RT-103 sparework, RT-104 sparework empty. RT-105 spareshot: FAIL once (the M1911 fired twice in one "both triggers" pull, it
repeats while LT is held and the busy PC stretched the pull), PASS on the second run with nothing else asked of the PC.
RT-107 spareaside: FAIL twice, both on the overloaded PC (section 3; the second time the numbers were read before the state file was new).

## 5. The trigger in the game: the first library came too late, the next one works

- The first library (`e590880a021cec8f`) hooked at our plugin's start. On the busy PC that was 0.04 s AFTER praydog had made his controls
  (02:35:36.581 against 36.542), so nothing of it ran `[verified-live 2026-12-31, n=1 log]`. Our library is LOADED five seconds before that
  (02:35:31.261), so the three table entries are now written as Windows loads it (`DllMain` -> `pullread::early()`: no file, no log, no game
  call there); the plugin's start only says in the log what was done. Next run: our action made 0.3 s after our start, in time.
- `pullround.py` on `fbaf1c38cbb9f39d`, the LEMI with 6 rounds `[verified-live 2026-12-31, simulator, n=2]`, all PASS: the gun's trigger at 0.10 /
  0.25 / 0.40 / 0.48 for the same pulls, no shot; 0.55 = one shot; 1.0 = all the way, no second shot; 0.45 still held, 0.30 let go, 0.60 the
  second shot; the Trigger bone as drawn 5.5 / 13.2 / 22.0 degrees at 0.25 / 0.60 / 1.00; LT the same, on its own.
- Not established: the REAL headset. Virtual Desktop's own layer has to take the longer list of buttons; if it refuses, his own list goes in
  and the trigger is yes / no as before. The log says which: "pullread: the first pull amounts are in", state `"pull":{"live":[..]}`.

## 6. The finger spread in the game

`spreadround.py` on `e590880a021cec8f` `[verified-live 2026-12-31, simulator, n=2]`: the right index finger pushed into the gap between the left index
and middle finger: they stand 25.6 -> 42.6 mm apart (25.8 with the switch off, the same push), 317 pictures with a widest step of 0.54 degrees and no
swing back, and everything back at nothing when the finger is out. The fingers follow the empty hands' slow sway while they touch: smooth, wanted.

A lesson for every probe: `probe.py` runs at UpdateMotion, where the bones still hold the game's own pose. What is DRAWN is read at LockScene
(`q_hand_joints.lua`, `pullround.py`, `stomachround.py`: a small reader hooked there once, asked for its last picture).

## 7. A name used twice in the state file (found and fixed)

Since 2026-12-29 `fingers.cpp` wrote its calm-hands number as `"fingers":{"sway"}`, the name `fingerwall.cpp` has used since 2026-12-16 for every
finger's gap and bend. Readers keep the last one, so the gaps were gone for Enhanced VR Presence (`Link.cs`, `GunShapes.cs`) and for
our checks `[measured, the state file]`. The newer one is now `"calm"`.

## 8. RE8-108: the stomach still, and nothing above it moved (a new way)

Tefa (2026-12-06): "ethan's stomach area moves with the camera, in VR as well"; both earlier ways made the gun wobble (RE8-101).

- What the game does, measured again as drawn: the head at 0 / +20 / -20 degrees: `Spine_0` -0.4 / 9.5 / -10.6, `Spine_1` 4.5 / -5.5 / 14.4,
  `Spine_2` 0 `[verified-live 2026-12-31, simulator, n=1]`: half the head's angle into the lowest bone, the same out of the next one.
- Why it wobbled: the old ways took the angle out of both bones, about two different up lines. In the no-game test that moves a hand by
  up to 39 mm `[verified-numerically]`.
- The new way (`spinemath.h`, `spinestill.cpp`): only `Spine_0` is turned back. `Spine_1` is not turned "back by an angle", it is PUT where it stood in
  the world, place and turn, worked out from the lower bone's old and new stand. So nothing above it can be carried, whatever the
  angle is. No-game test, 10,000 stands: the hand moves 0.0003 mm, the belly's front up to 30 mm `[verified-numerically 2026-12-31]`.
- The script's try of 2026-11-29 (`"spine": 2`) is out. `bodyplace.json` `"spine"`: 1 = on, 0 = off; `off-live.txt` `spinestill` flips it in play.

### In the game

`stomachround.py` on `3e1fd3a03814690c` `[verified-live 2026-12-31, simulator, n=2]`, all PASS: the head from side to side by 20 degrees, `Spine_0` goes
0.2 degrees (20.0 with the part switched off); chest, both hands on against off: 0.01 mm at the furthest, as much as two readings of the same stand
differ. Walking with the head 20 degrees off, where the old ways wobbled: the hand is 0.01 mm from its point with it on and with it off, the widest
jump from picture to picture 0.03 mm both ways. So the fault of RE8-101 cannot be seen in any number here. Tefa's eyes in the headset decide.

The fly camera: the game turns the stomach after THAT camera, by half its angle, all the way round (at 90 degrees 44.8, at 180 the coat is
wrung to -89.9) `[measured 2026-12-31, simulator]`; our own head angle stands still meanwhile, so the first form did nothing there. The angle is now read off the
camera itself while the fly camera is on (`spinemath::game_share`).

## 9. RE8-274, the trial of the short way for the left-handed profile: IT WORKS

`mainleft.py` `[verified-live 2026-12-31, simulator, n=1]`: the LEMI, the game's own right-hand weapon, re-parented from `R_Wep` to `L_Wep` with its place mirrored:

- hangs: 9.1 cm from the left hand, the same as it was from the right one, three looks in three seconds: the game does not put it back.
- fires: RT, 4 -> 3 rounds, the bullet 1.06 degrees off the barrel in the LEFT hand (the accuracy's own cone, 1.25); the smoke and the kick run.
- back on the right hand: as before.

So the main gun can stay the game's right-hand weapon in everything, and only its body changes hands. Section 17 of note `2026-12-30a` is the list of
what the script layer then needs (four small places), and `sides::gun_is_in(true)` with the mirrored zones is what the plugin needs.
Not tried: a gun change, a save loaded, a cutscene, a reload with the gun on the left.

## 10. Checks mended

`restart_save.py` read the "load the last save?" screen once, 2 seconds after the press; on the busy PC it was still fading in (RT-109's fail was this, no load
was asked for). It now waits up to 4 seconds for the lit answer, and keeps a picture when it stops.

`spreadround.py` (RT-118) asked for 2 degrees from EACH of the two fingers, a number from one single run; how the spread is shared between them changes with
the calm sway. It now asks what the player would see: the two go opposite ways, more than 2 degrees together, the bones over 4 mm further apart, nothing
more than 1 mm inside the metal. PASS twice since (33.6 and 40.8 mm between the bones).

`optround.py` (RT-127): "Brightness: place 5 -> 8" for one push, another row on the next run. Each push was two started programs (0.14 s each on
a quiet moment); with the processor taken by another window's 3D work the let-go came over half a second late, and the options screen rightly stepped on by itself
(`optionsmath.h` `HOLD_S` 0.40). The push is made inside the check now, timed, and a hold that was too long is said as the robot's own.

## 11. The queue on `b1fa3f325a2f2f88` (spare + pull amount + finger spread + still stomach) `[verified-live 2026-12-31, simulator, n=1 each]`

PASS: spareload, stomachround, playround trip / bhold / tabletpick, steerround F2, accround, calmround, spreadround, tiltlook, magseen LEMI M1911 SYG-12,
secondgun, gripround, maground LEMI F2, pullround, spareshot; on the library before it (`fbaf1c38cbb9f39d`): spareaside.

## 12. RE8-274, the left-handed profile, stage A: how it is built `[compile-verified 2026-12-31]`, OFF unless switched on

One new part, `native/src/handed.h/.cpp` (its head comment is the map). `handed.txt` in the data folder, first word "left" or "right", read every 2 s, no file =
right; `off.txt` `handed`. The gun stays the game's own RIGHT-hand weapon; only its body hangs on `L_Wep`, by its own mounting mirrored. Then every part asks
`sides.h` "the gun's hand" or "the other hand" and gets the other answer.

- **Which guns:** a magazine and no bolt (LEMI, M1911, V61, USM-AI, Samurai, WCX, Dragoon, SYG-12). All others stay right-handed in every way for now.
- **`gun::now()`** has two words where it had one: `left` = in the left hand, `spare` = it is the spare handgun. Six places that meant "the spare" ask for `spare` now.
- **Buttons** (`lua/re8_vr.lua`, bridge slot 82 `S_GUN_LEFT`): the holder's trigger shoots, its grip aims, the other hand's grip is the "left grip"; rumble changes sides.
  Sticks, menus, A / B / X / Y as they were (Tefa: "no they stay the same", said of the sticks; the face buttons are still to be asked).
- **Holsters and pouch:** mirrored across the body, the left hand draws. The two spots on the back stay where they are; the spare handgun is off meanwhile.
- **Fingers:** the left hand takes the grip the game gives the right one, mirrored; the right one is an empty hand.
- **Back on the right hand:** in a cutscene, while the game moves the arms, when the gun leaves, when the profile is switched off.
- **Stage B, not built:** steering a long gun by the right hand, the F2's bolt, shells and shotguns, the revolvers, the GM 79, med, knife, bombs.
- **The robot's check:** `tools/sim/leftyround.py` (LEMI by default; `empty` = the rack too). Not run yet when this was written.

The two that were still open when section 11 was written, on the same library: optround PASS (after section 10's mend), playround holsters PASS. The queue is empty.

## 13. The full suite for b326: started, broken off by low memory

2026-12-31 03:31 to 03:37, library `b1fa3f325a2f2f88`: spareround M1911, caseround M1897, caseround W870, rackround LEMI empty, rackround M1911, rackround V61: PASS, 6 of 6. Then the PC ran low on
memory (another window making 3D models beside Village) and the robot's programs were stopped: not a fault of the mod. Tefa's word for this case: "if you do run low on memory, please pause until the
other session finishes work, then carry on". Still to play: rackround USM-AI on to potround, then b326. The installed library is not a numbered build until then.

## 14. b326 is made `[verified-live 2026-12-31, simulator, n=1]`

The 3D window finished at 04:2x; the suite went on where it stopped, on the same library: 20 of 20 PASS. The fly camera's stomach with the new library: `Spine_0` stays within 1 degree of its own pose
(-0.4 to -0.7) at all eight camera angles, 0 to 180 and -45, -90 (it turned by up to 90 before). Numbered build v0.1.0-b320 = **b326** = b325 + RE8-273, 210, 170, 108. It is THE WEAR.
`reloadsuite.sh` can be taken up again (`RESUME=1`), and `robot_boot_slot.sh` refuses to start without the robot's hands (it sat at the title for a minute once, tonight).

## 15. RE8-274, the left-handed profile: its first run `[verified-live 2026-12-31, simulator, n=1 to 2 per gun]`

`leftyround.py` on `786df073a11ff752`, all PASS: the LEMI loaded and empty, the M1911, the SYG-12.

- hangs on the left hand exactly as far from its wrist as it hung from the right one (9.1 / 9.2 / 8.3 cm); fingers as the right hand's, mirrored: 0.1 to 6.2 degrees off (the LEMI's little finger: the
  right hand's own grip still moves a little between the two readings).
- LT fires, RT does not; B drops a pistol's magazine; a long gun's: RG on it and RT; RG at the RIGHT hip gives the new one, it seats, the rack by the right hand.
- LG at the LEFT shoulder puts the gun away and draws it again; it hangs left again. `handed.txt` "right": back on the right hand, RT fires.

One fault found and mended: `reload.cpp` told the magazine's rule "the spare" for any gun in the left hand, so B did nothing. It asks `g.spare` now.

**Not looked at yet:** V61, USM-AI, Samurai, WCX, Dragoon; a cutscene, a load, a door with the gun on the left; the round counter's place (it stood at the right hand's side in the last picture); the free right
hand against walls; steering; what the headset shows. Everything in section 12's stage B is still right-handed.

## 16. What the logs of 2026-12-30 and 31 said (Gold Digger, 17 runs)

- Nothing new from the mod itself since the spare's faults of the 30th were fixed: about 3 `getComponent` errors per run (known, at a load), no crash after 2026-12-30 20:48 (`requestMotion`, a probe's own call).
- **Two runs with 1,223 and 2,152 `getComponent` errors: OUR TEST SCRIPT.** `pullround.py`'s reader stayed in the game after its check and, with no gun in hand, asked every frame for a type Village does not have. Mended: it
  skips a missing type, and `pullround`, `leftyround` and `stomachround` take their readers out when they end.
- 2026-12-31 02:47:17: `PlayerWeaponChange.equipWeapon` threw once (`NullReferenceException`): the robot asked for the LEMI one minute after the start, before the player was set up. The gun came on the next ask. n=1.

## 17. The left-handed library breaks nothing right-handed `[verified-live 2026-12-31, simulator, n=1 each]`

Library `786df073a11ff752` with no `handed.txt`: all 31 right-handed checks the change could touch PASS (RT-130 to RT-166: trip, accround, medround, healgrab, secondgun, sparework, spareshot, spareaside,
sparescene, spareload, sparemany, calmround, magseen, seconds, playround bombhip / holsters, potround swap, spareround, rackround LEMI empty, maground, slowpull, gripround, optround, steerround, pumpround,
boltrightround, pullround, stomachround).

`leftyload.py`: the LEMI on the left, the F2 after it (a bolt: not of the first form) stays in the right hand and RT is its trigger, the LEMI hangs left again, a save loaded with the gun on the left: it hangs there
again, LT fires, RT does not. In the one frame in which the old player is taken down four calls throw, with the gun on either side (05:20 right-handed, 05:43 left-handed): the usual ones of a load.

Two checks were mended, not the mod: `spareaside` met a LEMI that the check before had fired empty; `leftyload` asked the F2 for a shot while its bolt was due (it clicks, as it should).

## 18. All eight guns of the first form, and the numbered build b327 `[verified-live 2026-12-31, simulator, n=1 per gun, LEMI n=2]`

`leftyround.py` PASS: LEMI (loaded and empty), M1911, V61, USM-AI, Samurai Edge, WCX, Dragoon, SYG-12; `leftyload.py` PASS. The Dragoon fires two rounds in a 0.12 s tap in either hand (it fires on by itself): the check allows
that now, and asks for the gun by its number, not its name. The last LEMI row and `leftyload` ran after section 17 was written.

- **b327** (v0.1.0-b321, library `786df073a11ff752`) = b326 + the left-handed profile's first form, off by default. Saved, NOT installed. The full reload suite was not played on it.
- **b326** (v0.1.0-b320, library `b1fa3f325a2f2f88`) is back in the game folder for Tefa's wear, checked by its hash.

Not looked at with the gun on the left: a cutscene, a door, enemies, two guns drawn quickly one after the other, steering, the round counter's side, and any of it in the real headset.
