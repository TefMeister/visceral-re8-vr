# 2026-12-26 (d): the robot run of the ten pieces (b319, b320, b321)

The same `/pd` session as note `2026-12-26c`, after Tefa's "yes please" to starting the game. Village on the OpenXR Simulator,
VR Bench's robot hands, the church save (`church-lemi`), the hand wall ON (`wall.txt` 1 6.0 6.0 7.0 1). Nobody wore anything.
Builds: b319 (library b313) = b318 + the ten pieces; b320 (library b314) = b319 + the smoothing fix; b321 (library b315) = b320
without the robot's probe script, and it is what the game folder holds. Source: `e500735` (the fix), `75c8d0c` (the tests).

## 1. A fault found in the first quarter of an hour: the smoothing's put-back did nothing (RE8-227)

`lua/visceral_re8_smooth.lua` swaps the VR mode's two right-hand offsets before each hand solve and puts them back after it. It
kept what `re8vr.right_hand_position_offset` handed out "as it came". That is a VIEW of the VR mode's own numbers, not a copy
`[measured: 1236 of 1236 solves read back the swapped value after the put-back]`. So the put-back wrote the swapped offsets over
themselves, `visceral_re8_aim.lua` saw offsets it had not written and took them as "the base now" every frame (66,559 "taken as
the base" lines in 20 minutes), and the gun hand walked away: after 15 minutes the offset was 0.22 0.83 -0.76 m (it is
0.04 0.07 0.02) and the gun hung about a metre above where the controller was `[measured]`.

What it looked like, so the next reader knows the signature: the left hand's zones that ride a joint (slide, magazine) sat 35 to
42 cm from the gun's well; "LG took the slide ... the hand started 468.8 mm from its hold"; no gun in the game's picture; old
tests failing with the hand "on" a zone that was nowhere near the gun.

Fix (b320): the kept offsets are copies (`Quaternion.new`, `Vector4f.new`); and once a run the script reads back what it put
back and switches itself off with a FAILED line when it does not hold (`smooth: the put-back holds ...` in the log is the proof
line) `[verified-live 2026-12-26, n=3 starts]`. After it: 2 "taken as the base" lines in a whole run (the two at load).

The no-game test (`tools/smoothtest.lua`) could not have seen this: the fault is in how the VR mode's table hands out values.

## 2. What the robot saw on b320

| piece | result | how |
| --- | --- | --- |
| F-691, RE8-338 (hand wall beside grip zones) | fixed `[verified-live, wall ON, n=1 per zone, LEMI magazine n=3]` | `zoneround.py lemi`, `m1911`: every zone wakes at its edge, docks, works (14 lines each, 0 FAIL); `gripround.py` 24 of 24; the wall's line "it gave way beside a grip zone in N pictures" |
| F-693, RE8-339 (holsters after a restart with FLY on) | fixed `[verified-live, n=1]` | FLY on, game closed and started: "kept where it is now (the player is in play)" comes again after the load; `playround.py holsters` PASS with FLY on |
| RE8-270 a and b, RE8-275 | as designed `[n=1 each]` | long RG at the knife's spot = knife; short RG at a gun's spot with the knife in hand = that gun; long RG with the knife in hand at its spot = away; short RG at the spot whose slot holds the knife = nothing |
| RE8-220 (the game's cross hidden) | NOT PROVEN | the hook is in; the cross never came up for the robot (right stick, weapon changes), so the hide never had to work. F-705 |
| RE8-296 (two shells a grab) | works `[n=1 each case]` | `shelltest.py two all` on the M1897: 30 checks, 0 failed |
| RE8-293 (the throw) | works `[n=1 each]` | `throwround.py` (new): still = no throw; mid-swing = 2.0 m/s, 104 cm from the hand. The landing sound is not built |
| RE8-286 (long guns: hand on the magazine + LT) | works `[n=2 guns]` | F2 and SYG-12: B leaves it in, docked + LG + LT takes it out |
| RE8-227, RE8-295 (smoothing, guns only) | works `[n=1]` | a 12 mm shake of the robot's right hand: the pistol hand shakes 4.4 mm, the knife hand 8.6 mm; the hand's middle within 0.6 mm; "strength 1.0 (both hands on the pistol: a quarter)" with the left hand docked |
| RE8-230 (handgun accuracy) | works `[n=3 shots each]` | one hand standing 75 % (shots 0.74 to 1.13 deg off, cone 1.25), both hands 100 % (0.00 to 0.02), one hand walking 50 %, running 30 % |
| RE8-268 (the hand's return after a shotgun's own reload) | measured `[n=1]` | up to 0.94 m from the controller's place during the reload; 0.68 m at one reading, 1 mm at the next, 0.27 s later (the state file's step): under 0.3 s |
| `reloadsuite.sh short` | 15 of 15, from a fresh start | with the five corrected tests below |

## 3. Five robot tests corrected (they were wrong, not the mod)

- `playround.py` `dock_mag` and `potround.py`'s swap steered the WRIST onto the magazine's zone. The zones measure the palm,
  about 5 cm beside it, so the palm landed in the slide's big zone. They passed on b318 only because the hand wall's old fault
  (F-691) pushed the palm across. Now by the mod's own distance (`zones_state.json` `hand_cm`), from below.
- `maground.py` and `rackround.py`: a long gun's magazine by the left trigger (`maground.release`, `PISTOLS`).
- `playround.py bombhip`: a bomb the game filed in a quick slot counts as empty for the grip (RE8-275): both presses leave it in
  the hand.

## 4. Not established

- How any of it feels: nobody wore b319 to b321.
- RE8-220: whether the game's cross shows at all in rebuild 2 and whether the hide holds.
- RE8-230: both hands while moving; revolvers (not built on purpose, a question for Tefa).
- RE8-296: the edge counts (one shell carried, a full gun, an empty gun's pump).
- RE8-268: whether the return is a glide or a jump (one reading apart).
- The smoothing with a real hand's shake (the robot's shake is a place shake only, no turn: the script's own 10 s proof line
  never printed for that reason).

## 5. Traps met

- The switches (`off.txt`) are read once at the start: a switch test costs a restart.
- `puppet.py glide` and `puppet.py set` at the same moment can lose the race for the command file (a traceback from `save`,
  the glide stops where it was). `throwround.py` lives with it; a retry in `save` would cure it.
- `tools/sim/__pycache__/` must exist in a fresh clone or `robot_boot_slot.sh` cannot write the save hashes (it says so and
  goes on).
- `builds.py snap` with the probe script in the game folder files the probe too (b320 has it; b321 is the clean one).
- `/pd` does not start games; this run did on Tefa's word in the session, under the `/pd` claim.
