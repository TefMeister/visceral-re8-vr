# Hand hold playbook: how a hand is put on a gun part, and every fix learned (living file, newest gun at the bottom)

Tefa, 2026-12-20: *"take notes of all the tuning and fixes we do, so you'll remember them for next guns"*. Read this
BEFORE placing any hand on any gun part (slide, pump, bolt, magazine, foregrip), in Village and in every other game
built the same way. Each gun adds a section at the bottom; a lesson that holds for every gun goes into the method.

## WHO DOES WHAT (Tefa, 2026-12-20 ~17:2x, standing)

*"what i ask of you is to just place the hand in the activation zone with all the functionality of what the weapons need
in every zone. i'll do the hand poses"*. Claude: every zone of every weapon docks the hand roughly in place and its job
works (rack, pump, magazine out / in, bolt...), checked by robot. **Tefa makes the poses** (mouse and keyboard in the EVP
app). The method below is for placing the hand roughly and checking it; do not spend time on finger poses unless asked.

## LEARNING FROM TEFA'S POSES (RE8-213, 2026-12-20)

- The EVP app's recorder logs every change Tefa makes (pose files, the hand's place, moves, zones, shapes, holds) to
  `<game>\reframework\data\hand_poser\pose_diary.jsonl`; **SAVE MILESTONE** (Hand poses tab) keeps a pose Tefa calls
  good in `hand_poser\milestones\<gun>\`; **SAVE COMPLETE** keeps a finished gun (all its poses, moves, zones, shapes,
  holds) in `hand_poser\complete\<gun> <time>\`.
- **Learn ONLY from the MILESTONE and COMPLETE saves** (Tefa 2026-12-21: *"just learn from the milestone ones and
  complete ones, i think me messing around with sliders and you trying to make sense of this might be maddening"*). The
  diary's slider-by-slider lines are Tefa trying things: never read them for meaning, never ask about them. They stay
  only as a record (to rebuild a pose that was lost).
- After a posing session: `python tools/sim/posediary.py summary [since <date>]` (what moved most, start -> end, the
  marks), then `posediary.py keep` (copies all of it into the repo's `pose-library/`), commit.
- Before setting up a new gun: read the COMPLETE gun of the same kind (pistol slide, pump, magazine...) and its
  milestones in `pose-library/`, and start the new gun's poses from them, not from guesses.

## The method (as of the LEMI, 2026-12-20)

1. **References first, before the game.** Real photos of people doing that exact move (web search: "<move> technique",
   instructor articles have the best photos). Note for each: where the palm / heel sits, which finger pads touch, where
   the knuckles are, where the THUMB is, what the hand does during the move and on letting go. Keep web photos LOCAL
   only (`D:\claude video game stuff\references\<game>-<move>-<date>`), never on GitHub.
2. **Pictures for missing angles:** local FLUX (`D:\ComfyUI models\comfy_gen.py`) with the hand LoRA
   `--lora flux_hand_holding_objects.safetensors:0.8` and the prompt starting with "hand" (won the same-seed test).
   Make ~12, keep only sane hands. Watch RAM (it dips to ~2 GB). **Wan 2.2 text-to-video did NOT work** for this (the hand
   went to the wrong end of the gun, no rack); if tried again, start it from a good still picture, not words alone.
   **Look at generated pictures and clips at full size, frame by frame, before calling them usable** (2026-12-20: a clip
   judged from small tiles was "completely wrong", Tefa).
3. **Write the hold down in numbers** in the gun's own frame (mm: +x the gun's left, +y up, +z the muzzle): the part's
   size from its collision shapes (`gsfit.py` table), Ethan's bone lengths from `lhand.py`, then where each knuckle,
   the wrist and the thumb go, with ~8-10 mm between a bone's line and the metal (finger thickness).
4. **Place it by numbers:** `placer.py place <wrist->knuckles way> <knuckle line index->middle> <middle knuckle mm>`.
   Note: the first vector is the WRIST-to-KNUCKLES direction (the back of the hand), not the fingers' direction.
5. **Turn the placed pose into the kept hold by maths** (no learn trick needed): with the hand docked on the old hold at
   frame 0, the right hand target in the gun frame is `R_gun = L * H^-1` (L = `ltarget_gun`, H = the old hold); the new
   hold = `R_gun^-1 * placed pose`. Script: `tools/sim/holdmath.py rig` then `holdmath.py hold`; write the line into
   `data/gripdata.txt` (repo) AND the game's copy (install.sh overwrites the game's from the repo).
6. **The finger pose file** (`hand_poser/guns/<gun> @ <spot>.json`, DEGREES): F1 = the knuckle (the wrap never moves it,
   so it decides whether the knuckle bone clips), F2/F3 the outer bones (the wrap closes them onto the metal).
7. **Check every frame** with `rackcheck.py <row> <move> 0 60 3`: the "whole" column, never the wrap's "outer" alone.
   **Also check against the OTHER hand**: `fingers.l_mm` in the state = the gap to everything (gun AND the right arm);
   `gunshapes.l_mm` = the gun only. The thumb went 12.5 mm into Ethan's right thumb while the gun-only number said 0.
8. **Then a real grab** (`rb.py seek <row> 3`, LG, puppet off) and **real fast pulls** (LT + the controller moved in
   0.5 s): the hand trails a fast part by a frame or two, so anything keyed on the pull shows up there.
9. **Pictures from both sides** with the part centred (`gunview.py shot`, or `partproof.py look left|right 25-40` for a
   live view; from the right side 40 cm, or the camera sits inside the right hand).
10. **Show Tefa live** before calling it done: the slow loop (`showloop.py` pattern below), from both sides.

## Fixes and traps (each one cost time once)

- **Two zones for one part = a random hold per grab.** Keep ONE natural hold per part; switch the extra zone off
  (`zones.json "<gun>" "<zone>" "on": false`) rather than leaving a floating hold.
- **Grip tightening:** close the KNUCKLES (F1) over the first ~30 % of the pull with keyed pose files
  (`<gun> @ <spot> @ <frame>.json`, keys on the move's track) and lift the hand 1-2 mm to make room; the wrap then curls
  the finger ends harder onto the metal by itself. Keep the closing small (LEMI: index -50 -> -62, middle -50 -> -56):
  a big close clips the knuckle bone for an instant on a FAST pull (the hand trails, the pose does not).
- **The thumb:** do not lay it forward along the gun's left side at grip height: **that is where the RIGHT thumb is**
  (right-handed grip). On the LEMI it now lies forward along the UPPER part of the slide's left side, above the right
  thumb, touching the slide: `L_Thumb1 [0, 30, 30]`, `L_Thumb2 [0, 30, -15]`, `L_Thumb3 [0, 0, 0]`.
  Ethan's left thumb axes (degrees): Thumb1 Y + swings it toward the muzzle, - toward the rear; Thumb1 Z + away from
  the gun; Thumb2 Y bends the end forward / down; Thumb2 Z - bends the end toward the gun; **Thumb3 does nothing**.
  The thumb's base sits by the wrist, so a thumb pointing back toward the shooter crosses behind the slide into the
  right hand; a thumb pointing up floats in the air. Search it by numbers (`tools/sim/thumbsearch.py`; score: the pad near the part's side, the
  gap to everything > -1 mm) rather than by eye.
- **Palm direction decides which way the fingers curl.** For Ethan's LEFT hand: palm normal = knuckle line (index->middle)
  x the fingers' way. Check it before placing: the first slingshot try had the knuckle line pointing down, the palm
  faced BACK and the fingers curled toward Ethan. Fingers pointing to the gun's right and curling forward need the
  knuckle line pointing UP (index below the middle).
- **The thumb's reach is set by the hold**: with the slingshot's high hand the thumb cannot reach down the slide's side;
  the best is along the top-left edge. Decide the thumb's spot BEFORE placing the hand, not after.
- **Leftover commands block things:** `placer.py` leaves `pose` set (the app's slider then does nothing): clear with
  `python evp.py set pose=` (`partproof.py free` clears it since 2026-12-20). `rackcheck.py` leaves the slider holding
  the part pulled: clear with `python evp.py set puppet=0 lg=0 zone= move= step=0` before a real pull.
- **Racking many times empties nothing by itself on the robot**, but a part stuck at "pulled 1.00 by app" is always the
  slider still set, not a locked slide.
- The mod's state file is written ~4 times a second: fast moves can only be sampled.
- The show loop for Tefa (`tools/sim/showloop.py`, stop with a `showloop.stop` file beside it): grab (lg=1, zone, move, step 0) -> step 0..60 in 3 s -> hold 1.5 s -> let go with
  `lg=0, move="", step=0` but the ZONE KEPT (an empty zone sends the hand to the pouch). Stop a loop by a stop file and
  wait for it to end before starting another (two loops fight).

## Zones shaped with nodes, and the grip animation zone (2027-01-01, b330; note `2027-01-01c`)

- A row of zones.json may carry `nodes` + `links` (the grip zone's shape) and `anim` + `anim_links` (the grip animation zone, about the part's own
  JOINT). Made in Enhanced VR Presence: SHAPE, NODE, ADD NODE, REMOVE NODE, LINK under the open row. A row with neither is the sphere / stretched zone
  it always was: nothing tuned moves.
- **Which point is measured:** a grip zone by the PALM as drawn (F-504); the animation zone by the CONTROLLER's point, 7 cm from the drawn hand. So a
  hold is judged where Tefa sees the hand, and the way in by where the controller is. Keep that in mind when a shape looks "too small" in the picture.
- The hand's way in is still HAND APPROACH (`near-<row>` in tracks.json, the `ready at <spot>` poses): the animation zone only moves its edge out.
  No `near-<row>` move = the animation zone does nothing, and the hand outside the grip zone stays "free".
- A key that TURNS the hand turns it about the hand's target: the controller's point swings (2 cm for 20 degrees), so near the edge a turned key can
  carry the point out of a thin shape. Shift first, turn in the last frames.
- The game draws a shaped zone as ONE tube (its first link) or sphere (its first node). The whole shape is the window's picture.
- Proof by numbers: `tools/sim/shapeproof.py` (held / anim / plain / app). It copies zones.json and tracks.json away and puts them back.
- Before any robot run: exactly ONE `puppet.py run` in the process list (a second one makes the hand jump to the hip every second; F-822).

## Guns done

### LEMI (ri3046), slide from the left: the overhand claw (2026-12-20, b281 + the thumb fix)
- Real hold: a claw over the slide's REAR (behind the ejection port, in front of the rear sight); the back of the hand
  up the left side, knuckles 10-15 mm above the top-left edge, index and middle across the top and hooked down the right
  side (pads on the rear serrations), thumb along the upper left side, forward.
- Hold: `hold ri3046_Inventory slide-left -0.05704 -0.09846 0.01652 0.521387 0.225671 0.816256 0.104662`
  (placed `place -0.49,0.87,0 0,0,1 20,76,8`). Pose: index/middle F1 -50, F2 -80, F3 -25; keys @18/42/60 F1 -62 / -56;
  track `rack-left` keys 0 / 18 (+1.5 mm) / 42 (+1.5 mm, -2 deg) / 60 (same). The `slide` zone is back ON
  (Tefa wants the right-side rack too: the slingshot below; nearest zone centre decides).
- Result: every bone 0-1 mm from the slide on every frame; thumb clear of the right hand through the pull; on the grab
  frame alone the middle fingertip brushes the right trigger finger (3.7 mm), gone from frame 12.
- Tefa watched it live on the robot (17:0x): thumb fixed (it went through the right thumb), then "close enough for me
  to fine tune it with mouse and keyboard".
- Note: `2026-12-20b-lemi-rack-claw-from-real-references.md`.

### LEMI (ri3046), slide from the right: the slingshot pinch (2026-12-20 17:1x, Tefa chose "2" over the mirror claw)
- Real hold: the hand behind the slide's rear, palm forward-down, index (and the middle above it) hooked round the
  slide's right side at the rear serrations, thumb on the left; the strong hand punches the gun forward.
- Hold: `hold ri3046_Inventory slide -0.02837 -0.11780 0.09385 -0.525292 -0.753814 -0.348032 -0.186300`
  (placed `place -1,0,0 0,0.87,0.5 5,77,-30`: wrist->knuckles to the gun's right, knuckle line up-forward, the middle
  knuckle above the slide's rear). Pose `LEMI @ slide.json`: index F1 -30 F2 -75 F3 -30, middle F1 -30 F2 -70 F3 -30,
  thumb `Thumb1 [0,30,15]`, `Thumb2 [0,0,-40]` (along the top-left edge; it cannot reach the side from this hold).
  Track `rack` unchanged (b178's keys: -7 deg at 0).
- Result: index, middle and thumb 0-0.9 mm from the slide on every frame (index 2.3 at full pull); the index tip
  touches Ethan's right hand 3.6 mm on frames 0-20. No squeeze keys yet.
- Waiting: Tefa fine-tunes it with mouse and keyboard (EVP app), like the left one.
- Script: `tools/sim/setslidehold.py "<hold line>"` writes a hold line into the game's gripdata.txt.
