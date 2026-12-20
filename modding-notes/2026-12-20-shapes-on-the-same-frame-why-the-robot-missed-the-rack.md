# 2026-12-20: the gun shapes on the same frame, why the robot's rack check missed the clipping, the app on a 16:9 screen

Build PC, Opus, Tefa at work ("pc all yours"): the four jobs that needed nothing from Tefa before the next headset session.
Robot runs on the OpenXR Simulator, Load Game slot 1 "Village - Church" (LEMI), b280.

## 1. F-488 / RE8-212: the gun shapes trailed the gun (b280)

Cause `[verified-live 2026-12-20, simulator, n=1]`: `gunshapes::place()` asks the pool for the tubes AFTER the joint
writer's flush (it needs the gun as drawn), but the pool had already placed its objects (`pool::pose()` runs before the
flush), so the tubes were placed by the NEXT frame's `pool::pose()`: one picture late. The finger shapes and the added hand
zones (`fingerwall::after_flush()`) had the same one-frame lag (their comment said so and accepted it).

Fix: `pool::pose_late()` after `gunshapes::after_flush()`: every ball asked since this frame's `pool::pose()` is placed now,
through `jointwriter::place_own_object_now()` (our own objects only, never a game joint: rule 3 stands). Plus a read-back
check in the log every 10 s (`gunshapes: same-frame check (F-488)`): the first shape's placed transform against where the
gun puts it this frame, and how far the gun moved a frame (what the old lag would have shown).

Proof: the robot swung the gun right and back (0.22 m in 0.4 s, 14 times): **the first shape drawn 0.00 mm from where the gun
puts it, every 10-s window (562-577 frames each), while the gun moved up to 33.5 mm a frame.** Pictures still and mid-swing:
the cyan bands hug the gun the same way (scratch, not kept). The first line of a run says ~99 m: the sphere had just been
made and was not shown yet (not placed); harmless. Not worn yet.

## 2. Why the robot said the rack hand touched (0-1.4 mm) and Tefa saw it clip and float

Read from Tefa's b279 run (log + `fingertrace.csv`, its clock tied to the log to the millisecond: t0 = 00:34:46.346):

| LEMI hold taken by LG | frames | index | middle | thumb |
| --- | --- | --- | --- | --- |
| slide-left (the new overhand hold), holding | 510 | 12.6 mm INSIDE the gun | 20 mm inside | 0 (touching) |
| slide-left, pulling the slide | 437 | 10 mm inside | 15.5 mm inside | 0.3 mm |
| slide (the OLD b178 hold, "part" row), holding | 141 | 97 mm away | 69 mm away | 118 mm away |
| slide, pulling | 213 | 83 mm away | 57 mm away | 112 mm away |

`[measured 2026-12-20, Tefa's run, n=1]` LG took slide-left 5 times and the old slide 2 times (the zone nearest in radii;
the game folder's `zones.json`, tuned 2026-12-18, has slide r 0.12 overlapping slide-left r 0.07).

Two reasons the robot missed it:
1. **It measured the wrong number.** `rackcheck.py` printed the wrap's `gun_mm`: only each finger's two OUTER bones
   (`fingermath.h` first_bone = 1; "the knuckle bone resting on the gun is the palm on the metal"). The knuckle bone was never
   measured. On the real LG path the robot sees the same as Tefa: **whole finger index -8.7 mm, middle -8.4 mm (inside), while
   the wrap's number says 0.8 / 0.9 mm** `[measured 2026-12-20, simulator, real LG path, n=1]`. The bends were the same as in
   Tefa's run (index -16.8, middle -13.9): the fingers are opened as far as the wrap takes them and the hand itself sits too
   deep. So the hold (`slide-left` in gripdata.txt) puts the palm into the slide; tuning it outward is Tefa's hand-tuning job.
2. **It forced the zone.** The check put the hand on slide-left by the app's puppet (`zone=slide-left`); in play the old
   `slide` zone wins some grabs and its b178 hold floats 6-12 cm off the gun ("way off to the left").

Tool fixed: `tools/sim/rackcheck.py` now prints "outer" (the wrap's) and "whole" (every bone) per finger and marks a frame
INSIDE when any bone is more than 1 mm in.

For Tefa's tuning session: the slide-left hold needs moving out of the slide (about 1-2 cm); the old slide row either gets
its own hold tuned or its zone made smaller / switched off on the LEMI so slide-left always wins (Tefa's choice).

## 3. RE8-191: the app on a 16:9 screen (enhanced-vr-presence 880aac8)

SORT LAYOUT puts the app right of the game, as wide as the room there: 1504 on Tefa's 3440 screen, about 640 on a 1920 one,
where everything scrolled sideways (the app is built for 1480). Now the window WRAPS when it is narrower than that
(`Reflow.cs`): each row's groups move onto lines of their own, wide things get narrower, boxes wrap inside, everything below
moves down; the finger table on Hand poses lays itself out (one line per joint). Width test, every tab, 640 / 960 px: no
sideways scrollbar anywhere; back at 1496 the window is pixel for pixel what it was built as (one 1-px line on the title bar
edge differs: Windows' frame). Two tall tabs (Weapon, Collision) at the design width still show a sideways bar: the up-down
scrollbar takes 17 px of the 1480 (as before this change; not touched, so Tefa's wide layout is exactly as it was).

## 4. F-483 / RE8-193: the app "glitching like crazy at first" (not reproduced)

A start on the simulator: window after 0.65 s; it answers in 91 ms in its first second, then under 1 ms; CPU 87 % in the
first second, 24 % the next, then 2-5 %. The one visible change: "no game" for the first second, then the in-play panel.
Not what Tefa saw. So the app now keeps a start-up diary (`evp_start.log` beside the exe, the start before kept): window built
/ shown, the face, "in play", every freeze over 250 ms, every panel refresh over 60 ms, for three minutes. Next time it
glitches, the diary says what it was doing.
