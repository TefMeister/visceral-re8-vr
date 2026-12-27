# 2026-12-27a: Tefa's three answers: accuracy on revolvers, the slide, and plain smoothing settings

/pd, Build PC, Fable. **The game was not started. Nothing here has been run in the game.** The game folder still holds b321.

## 1. What Tefa said (2026-12-27, to the three questions of the robot run's write-up)

> 25 yes 26 no 27 yeah free hand raw, in VR options we have to be able to set left and right hand smoothing strength for - few options,
> left hand smoothing and right hand smoothing for two handed guns, on/off single hand weapon smoothing - if on right hand smoothing will
> apply to pistols as well. free hand that is not holding on to a gun or holding a gun has to automatically have smoothing turned off. no
> crazy individual tuning per weapon options like b178 had. have you already done the VR options in-game screen? if not, then this time
> please don't use Dukes own windows, use the one like you made for holsters on screen so we have all the freedom to design the layout.
> also i think the scope still has to be remade for this version of reframework

The questions were: 25 "should revolvers get the accuracy rule too?", 26 "does a hand on the slide count as both hands?", 27 "smoothing is
on the right hand only (a free left hand stays raw): fine, or the left as well?".

## 2. What changed in the source

| what | where | how well known |
| --- | --- | --- |
| The M1851 Wolfsbane and the Handcannon PZ are ruled like the magazine handguns (`ruled()`: PISTOL shape and a magazine or a cylinder; the Rocket Pistol, the knife and the throwables are not) | accuracymath.h, accuracy.cpp | `[compile-verified 2026-12-27]`, accuracytest 426 checks, 0 failed |
| A left hand on the slide (SLIDE or SLIDE_LEFT) is ONE hand's numbers (`steadies()`); the grip and the magazine spots still give both hands | accuracymath.h, accuracy.cpp | `[compile-verified 2026-12-27]`, the same test |
| smooth.txt: `right <0..10>`, `left <0..10>`, `single <0|1>`; no file = 4, 4, 1. The number per gun of 2026-12-26 is not read any more (one warning line); its old first line "<on> <strength>" is read as `right` | smoothmath.h, smoothgate.cpp, smoothgate.h | `[compile-verified 2026-12-27]`, griprule test 43 checks, 0 failed |
| `single 0`: a pistol or a revolver is raw; a long gun keeps the right hand's strength | smoothmath.h | the same |

The pistol-in-two-hands quarter (RE8-295, Tefa's pick of 2026-12-26) is kept.

## 3. What is NOT established

- None of it has run in the game. The robot check owed: three shots with a revolver per hold; one shot with the hand on the LEMI's slide
  (the cone of one hand); `single 0` gives "the gun hand is RAW (a single-hand gun ...)" for a pistol and "smoothed" for a rifle.
- **The left hand's number does nothing.** `[inferred-static]` In rebuild 2 a left hand on the gun is placed by the plugin in the gun's own
  frame (leftgrip) and rides the gun the smoothed right hand carries; it does not steer the gun, and praydog's own two-handed dock is
  switched off (nodock.h). A free left hand is raw by Tefa's rule. So there is no left controller whose shake reaches anything. The number
  is read and kept for the options screen; it starts to matter only if the left hand is made to steer a long gun (not built, asked Tefa).
- A revolver's hold with spare rounds in the left palm was not looked at: with the hand on the grip it reads as both hands.

## 4. Two jobs Tefa set, not started

- **The VR options screen (RE8-234), re-designed:** not the Duke's shop windows; our own room screen, read as "the way the weapon tablets
  are made" (tablets.h). Rebuild 2 has no options screen yet. Open design point: the tablets show numbers by small number models; labels and
  sliders need a way to be drawn. RE8-344 = the three smoothing settings on it (the file they write is done).
- **The scope (RE8-345):** rebuild 2 has no scope code at all; the old one is the plugin of `re-village-scope-vr`, built against an older
  REFramework than the nightly 01451 the game folder has had since 2026-11-25.

## 5. Added 16:3x the same day: the robot run on b322 (library b316), pretend headset, nobody wore anything

Tefa's rule of the same afternoon: "please just check the mod as you go ... just log in the rows that have not been tested by me just yet".
So the build was installed (b322 = b321 plus section 2) and checked at once. New kept test: `tools/sim/accround.py`.

| check | result |
| --- | --- |
| the Handcannon PZ, one hand, standing (loaded first by `breechround.py handcannon`, 10 of 10) | ruled at 75 %; three shots 1.09 / 0.45 / 0.70 deg inside the 1.25 deg cone `[verified-live 2026-12-27, simulator, n=3]` |
| the M1851 Wolfsbane | ruled at 75 % (state only); NOT fired: it was empty `[measured, n=1]` |
| the LEMI, left hand on the slide (dock 2) | one hand's 75 %, a shot 0.82 deg off `[n=1]` |
| the LEMI, left hand on the seated magazine | both hands' 100 %, a shot 0.00 deg off `[n=1]` |
| smooth.txt `single 0` | read within 3 s; the LEMI's hand RAW, the M1897's smoothed at 4; the file gone again: the LEMI smoothed at 4 `[n=1, log lines]` |
| reloadsuite short | 15 of 15 |

Traps: an empty revolver only clicks ("dryclick: ... it is empty"), no bullet is made, so the shot counter stays: load it with breechround
first. `playround.py bombhip` must run FIRST after a fresh start: a gun given before it takes the left hip's quick slot and it then fails
six checks by its own rule (seen here, passed alone after a restart). reloadsuite.sh's first argument is a FILE, not a folder.
Not run: a revolver with the left hand on its grip; the moving rows; the Wolfsbane fired.

## 6. Added 17:xx: does a long gun follow the left hand that holds it? No. (b322, robot, pretend headset)

Tefa on the left hand's smoothing: "don't understand, it does already. what i understand is you talking about LG docked on the gun that is a
long weapon". Measured with the new `tools/sim/steerround.py`: the F2 in the right hand, the left hand docked on its grip (dock 1, LG held),
the left controller moved 10 cm to the side and then 10 cm up while the right one stayed: the gun turned 0.07 deg and moved about 1 mm; the
game's left hand stayed on the gun (about 1 mm). `[measured 2026-12-27, simulator, n=1]` This agrees with section 3's reading of the source.
So the left hand on a long gun is as steady as the gun, which the right hand's number steadies; the left number has nothing to act on unless
the left hand is made to steer the gun. Asked Tefa which he wants. Also from him the same hour: the options screen "yes in the style of
weapon cards" (RE8-234).
