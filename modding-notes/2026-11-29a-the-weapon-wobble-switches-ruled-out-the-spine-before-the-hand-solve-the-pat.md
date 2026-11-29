# 2026-11-29a: the weapon wobble: six switches ruled out, the still stomach moved before the hand solve; the pat on the stairs

Build PC, Fable, an ordinary session with Tefa in the headset (01:00 to 01:48), then desk work with the game closed.
Builds: b190 (the late save of the game folder as worn 2026-11-27), b191, b192. Board rows RE8-101, RE8-103.

## 1. What was tried in the headset (b190, each flipped live, confirmed by the bridge's log line, one at a time)

Tefa drew the Lemi, walked, ran, and answered after each. The wobble was there every time.

| switch | result |
| --- | --- |
| nothing changed (baseline) | wobble there `[verified-live 2026-11-29, n=1]` |
| `camoff` 0 (the camera glide off) | still there |
| `steps` 0 (the body slides instead of stepping) | still there |
| `lean` 0 (the lean fix measuring only) | still there |
| `blip` 0 (the loader's flag stands) | still there |
| praydog's "Movement Shake" ticked on | the same |
| praydog's "All Other Camera Shakes" ticked on | the same |

`[verified-live 2026-11-29, n=1 each]`. So it is not the body work of 2026-11-26/27 and not the shake boxes.
Tefa's question whether a tick from an earlier run could have been written into our files: checked, no. Every tuning
file of ours in the game folder dates from 2026-11-26 21:17 to 21:29 except `bodyplace.json`, and nothing of ours
reads the game's shake values `[measured, file dates and a search of the source]`.

Tefa on when it began: "really don't know if it ever was [steady] since we started from zero now ... i do not
remember it being there in the old build, i would have noticed it".

## 2. What the walk file of the same run says (walk-20261129-005806.csv, 81,000 pictures)

The game's right hand against the right controller, both in the head's own space, change per picture:
standing 0.06 cm median, walking 0.16, running 0.09 (p99 under 1.5 cm) `[measured]`. Split by how far the head is
off the body while moving: under 2 degrees 0.11, 2 to 10 degrees 0.06, over 10 degrees 0.13 cm. The hand joint
sits a steady 8.0 cm from the controller (the grip offset) in all three. While moving the head is off the body by
9.9 degrees (median), 18.4 (p90), up to the 25 degree dead zone.

So the recorder again sees a steady hand where Tefa sees a wobble. Tefa's report is the observation; the
recorder's joint places are suspect.

## 3. The lead: a parent of the arms is turned AFTER the loader's last hand solve `[inferred-static]`

- The loader solves the hands three times a picture; the last is at PrepareRendering **pre** (`re8_vr.lua`).
  The hand's place is the camera's place plus the controller's offset from the headset (praydog's
  `RE8VR::update_hand_ik`, read from the public source).
- Our plugin writes its joints at PrepareRendering **post**: after that solve. One of its parts, `spinestill`
  (2026-11-26), turns Spine_0 back by half the head's angle off the body and Spine_1 forward by the same.
- The two turns are about two different up axes (the hip's and Spine_0's own). Spine_0 tilts with every stride
  (its forward tilt while moving: -5.9 to +5.0 degrees, p10 to p90, the walk file). So the turns do not cancel:
  what is left is about a degree with the head 25 degrees off, which is about a centimetre at the hand, changing
  with the stride and with the head's angle. Nothing puts the hands back after it.
- That fits Tefa's words: "an irregular wobble", "sometimes more sometimes less", walking and running, the knife
  too. It also fits "not in the old build": the old build had no such part and placed its hands later.
- It fits the steady recorder only if a joint's place is not worked out again after its parent is turned
  `[hypothesis]`. The script's own comment of 2026-11-27 on the collar bones already says a joint written after
  the hand solve "would drag the hands".
- Not seen on film: the one second read from the working video of 2026-11-27 was Tefa standing still.

## 4. b191: the still stomach before the hand solve (built, scanned, installed, never run)

`lua/visceral_re8_bridge.lua` `spine_step`, called from `B.pre_hands` (right before the loader's last hand solve):
the same two turns with the same numbers. The plugin's `spinestill` stands down while the new bridge slot
`S_SPINE_SCRIPT` (33) is 1. Live switch, `bodyplace.json` `"spine"`: 2 = before the solve (new default), 1 = after
it (the plugin, as up to b190), 0 = off.

What the headset test decides:
- 2 steady, 1 wobbles: the lead is right, done.
- 2 and 1 wobble, 0 steady: the stomach part is the cause but turning it earlier is not enough (the solve reads
  stale joint places); next design: solve the hands once more after our writes.
- all three wobble: not the spine; next is the halving of the plugin's other parts with `off.txt`.
- Also to look at with 2: standing, look left and right: the stomach must stay still. If it turns the OTHER way
  now, the game's own twist arrives later in the picture than our turn-back.

Not carried over: `off.txt`'s `spinestill` switch does nothing while the script has the job.

## 5. b192: the pat on the stairs (RE8-103; script only, never run)

Tefa: "the little scene where Ethan pats Rose on the stairs normally, this time there was no patting, right hand
did not move at all".

The log of that run `[measured, n=1]`: Rose carried from 01:39:01 to 01:39:51; at 01:39:21 the loader's cutscene
flag comes up with NO event running and the camera type goes 0 -> 2, back to 0 at 01:39:27. That is the pat.
The blip fix (`"blip": 1`, 2026-11-26 late, built for the running stop) keeps the flag down through any no-event
moment, so the plugin's carry arms, which stand down for a cutscene, go on holding the game's arms still
`[inferred-static]`. The pat played on 2026-11-26 afternoon, before the blip fix (RE8-090).

Fix: while the game's own arms are showing (the bridge's `S_GAME_ARMS`), a no-event flag is put back up for the
game. `bodyplace.json` `"carryblip": 0` switches the rule off. A first try (the tail of a story scene) was thrown
away the same hour: the pat does not follow a story scene, the flag drops in between.

Also seen in that log, not acted on: no-event flags with a camera type change in the village (0 -> 5 for about a
second, four times; 0 -> 2 for 2.7 s once at 01:45:12). Likely the jump down, the vault and the slide (RE8-098).

## 6. Other things of the night

- The game ran poorly at the start: an orphaned `find /` left by another session at 23:08 had one processor core
  for two hours; the graphics card read 94% with 13 of 16 GB in use (Blender open). Stopped on Tefa's word; "much
  better now".
- The game folder had matched no saved build since 2026-11-26: saved late as b190, the walk recordings put on the
  skip list (FAULTS row, fixed).
