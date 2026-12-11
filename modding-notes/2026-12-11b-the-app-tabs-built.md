# 2026-12-11 (afternoon): the app's tabs built (RE8-113 V2-V6 + Collision), b222; Body left for a design

Build PC, `/lm` claim, Village on the OpenXR Simulator with the robot hands, "Village - Church"; Opus. Tefa: *"can you now
build the other tabs into the app and i'll be testing them on Sunday"*. Plan: this note's 2026-12-09 section 5 (the one app).

## What each tab does, and how it was proven (all on the simulator, the app driven by messages, never the real mouse)

| Tab | ID | Game side | Proof `[verified-live 2026-12-11, simulator, n=1 each]` |
|---|---|---|---|
| Hand poses | RE8-126 | handpose.cpp (b216) reads Hand Poser's per-gun files; b222: re-read 5x/s, the fingers' live angles and the gun's name in evp_state.json | the left hand at "magazine" (the magazine zone opened); FROM THE GAME wrote `LEMI @ magazine.json`; 25 steps on Index 1 Z wrote 25 deg; the mod re-read it each time; REMOVE THIS POSE moved it to `removed/`, the hand let go |
| Weapon | RE8-127 | NEW `lua/visceral_re8_aim.lua` (zones.json "aim", Weapon Poser's numbers): re8vr's right-hand offsets + the weapon's own scale | yaw 15 deg right and size +30 % from the tab: the log "turned 0.0 / -15.0 / 0.0", "size +30% (scale 1.30)", pictures before / after; RESET ALL back to 0 and scale 1.00 |
| Holsters | RE8-128 | reload.cpp's pouch (reload.txt, last four numbers), re-read 2x/s, kept by installs | the pouch row opened: sphere 6 made, coloured as the holster group (yellow); right 10 cm written and RESET back |
| Timings: PLAY SLOW | RE8-129 | fireclip.cpp: a new SLOW state: the shot runs at the asked speed through via.Scene set_TimeScale, back when its clip ends | at 20 %: "armed -> slow: the gun's clip 1 (42 frames) runs at 20 % (the time scale was 1.00, now reads 0.20)", then "back to 1.00 (reads 1.00)" |
| Freeze | RE8-130 | Hand Freeze's own layer and shared block (`Local\FlatToVR_HandFreeze_v4`), nothing new in the mod | "Hand Freeze's layer is on and the game has it (re8.exe)"; FREEZE LEFT froze after its 3 s countdown; LET GO |
| Collision | RE8-131 | wall.cpp (wall.txt), re-read 2x/s, kept by installs | SHOW THE SHAPES on: the grey sphere on the hand in the picture; off again |

- Every tab follows the family scheme: a tick box per slider (Q / E on the desktop, the right stick on the VR face), the
  sections for the controller (Face.cs), wide not tall. The tabs now have names in the code (TAB_POSES ...), nine of them.
- Found and fixed on the way: the aim script read the weapon as 0 (Village's weapon object is its `<owner>k__BackingField`,
  as re8_vr.lua reads it; `get_GameObject` is RE7's); Freeze's countdown ran slow (the app's tick is longer than 16 ms under
  load): it counts real time now; the Hand poses rows were too close and ran off the right edge; the mod logged every pose
  re-read (one line per 50 now).

## Not built: the Body tab (RE8-112, V7)

The Body Poser plan (2026-12-08) was written for the OLD build (`dev-archive/native`: ik.cpp's AnimIK2Bone pre-hook,
player::now(), joints.h). Rebuild 2 has none of those; the arm LENGTH through the game's own IK needs a design on rebuild 2
first (its armstretch.cpp, the joint writer's owners), and its Task 2 has a stop point if the IK does not take the lengths.
That is a design everything after builds on: MODEL: FABLE. Width and size alone (joint scales at PrepareRendering) would be
Opus work, but would be half a tab.

## Installed

b222 (saved as `Enhanced VR Presence tabs/v0.1.0-b222`). The app: enhanced-vr-presence dist, self-test OK.
