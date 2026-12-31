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
