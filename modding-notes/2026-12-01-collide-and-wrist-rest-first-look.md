# 2026-12-01: hands, body and guns that bump into each other, and a gun rested on the wrist: the first look

Tefa's idea (mod-ideas `games/re-village.md`, "Hands, Ethan's body and the guns bump into each other"): invisible
shapes on the forearms, hands, guns and magazine; the gun can lie on the free wrist (a torch in the left hand);
resting = steadier aim, a buzz on contact, the shot's rumble on both controllers while docked. His condition: the
shapes must ride the hands and guns exactly, every frame.

## What was measured today (no game run; two existing walk files from rebuild 2)

`dev-archive/rebuild2/tools/hand_ride.py <walk.csv>` (new): compares the drawn hand with the real controller, both
in the head's own space, on frames with free hands, both controllers tracked, no cutscene, no game arms.

| run | frames used | drawn hand vs controller | forearm length | jumps, controller calm |
|---|---|---|---|---|
| 2026-11-29 23:22 (a gun out in 10,690 frames) | 16,364 | same frame; match 0.87 L / 0.92 R | 26.8 cm, varies 0.01 cm | 8 L / 3 R |
| 2026-11-30 00:02 (no gun) | 18,703 | same frame L; R best at 1 frame "ahead" (0.83) | 26.8 cm, varies 0.01 cm | 8 L / 6 R |

- The drawn hands move in the same frame as the controllers `[measured, n=2 runs]`. The R "ahead by one" in the
  second run is most likely the head pose and the game camera being read at slightly different moments, not the hand
  leading `[hypothesis]`.
- The forearm is rigid (elbow to hand 26.8 cm, both arms): a fixed-size tube fits it `[measured]`.
- A handful of hand jumps per quarter hour while the controller is calm: the shapes would jump with the drawn hand
  (they are built from it), so they stay on what is seen.
- The wrist rest never happened in either run (right hand never closer than 25 cm to the left forearm): untested.

## Not known yet
1. Whether the GUN follows the hand in the same frame: the walk file has no gun position.
2. Whether anything moves the hands or gun after our reading point (PrepareRendering, post): what is read = what is
   drawn? Proof: the shapes drawn as outlines in the headset, plus a per-frame gap log (target zero).
3. Whether Ethan's left forearm sits where Tefa's real one is: needs a run with the right controller resting on the
   real left wrist for ~10 s, gun out.

## Next (PD, then one short headset run)
Recorder columns for the gun's position and turn (read only; `gunreport.cpp` in b178's source is the reference),
then the 10-second wrist-rest run.

## b196 (same evening): the recorder writes the gun in hand
- `rec.cpp`: walk file version 3. Every picture, read at PrepareRendering post with the hands: `gun_ok`, the gun in
  the head's space (`wv_*`), and the gun's place and turn in the RIGHT HAND's own frame (`wh_*`, `whq_*`). Lookup:
  b178's chain (PlayerUpdater -> get_playerGun -> get_equipWeaponObject -> WeaponGunCore's owner GameObject ->
  Transform), again every 0.25 s for swaps; one log line `recorders: the gun in hand is <name>` per change.
- Also learned: praydog's final hand solve runs at PrepareRendering **pre** (`re8_vr.lua`, `update_hand_ik`, after
  our bridge's `pre_hands`); LockScene only moves the muzzle data and the crosshair. So our read point is after the
  last hand move `[inferred-static]`.
- Built clean (scans, maths check, ease test), installed, saved as `collide wrist rest/v0.1.0-b196`. Never run.
- `hand_ride.py` now prints, for a walk file of b196 or later, the gun's biggest move in the hand's frame from one
  picture to the next, and the same while the hand moves fast (a move that grows with hand speed = a picture behind).
- The install named `reframework/autorun/visceral_re8_legs_probe.lua` as on no list: the RE8-099 probe, already known.

## The first run on b196 (21:18, ~30 s, no gun; Tefa: "hands went through each other ... no friction")
Nothing stops the hands yet (b196 only records); what the walk file says, `walk-20261201-211853.csv`:
- the drawn hands moved in the same frame as the controllers, match 0.97 / 0.97 (better than the old files) `[measured, n=1]`
- closest the drawn wrists came: 11.7 cm, while the real controllers were 11.3 cm apart at that moment; on average the
  drawn wrists sit 4.0 cm further apart than the controllers `[measured, n=1]`
- so Ethan's wrists sit about where the controllers are at their closest, and his hands (fingers reach well past the
  wrist joint) already overlap when the controllers' bodies knock: why they pass through each other. With shapes, his
  hands would meet a little BEFORE the real controllers do.
- No wrist rest in this run (right hand never under 11.7 cm from the left forearm line): that check is still owed.
Next: the first real wall, hands only (hand vs hand, hand vs the other forearm), with a see-through outline test mode. `MODEL: FABLE` (design).

## The shotgun run on b196 (21:23-21:38) and b197
Tefa: *"shotgun didn't collide with my wrist"* (expected: nothing stops anything yet). `walk-20261201-212351.csv`:
- **the gun was read in 0 of 41,067 weapon pictures**: my lookup asked for `app.PlayerUpdater` only; b178's `comp()`
  also tried the name + "FPS". Fixed in **b197** (all four names; a log line once if the updater or the weapon is
  still missing). Built clean, installed, saved as `collide wrist rest/v0.1.0-b197`. Unworn.
- the wrist rest DID happen: the right wrist came to 5.9 cm from the left forearm's bone line, under 10 cm in 268
  pictures `[measured, n=1]`. Usable for the design: how close the drawn arms get when the real ones touch.
- with the shotgun out the left hand follows its controller poorly (match 0.40, 237 jumps): the two-handed grip moves
  it to the gun, not a lag `[hypothesis]`. The right hand: same frame, match 0.82.
- `hand_ride.py` now skips a cut-off last line.
