# 2026-12-11 (later): Body Poser on rebuild 2, as the Body tab (RE8-112, b223)

Build PC, `/lm` claim, Village on the OpenXR Simulator with the robot hands, "Village - Church"; Fable. Tefa: *"12 can you do
it now, i would like to spend the sunday testing"*. Design of 2026-12-08 carried to rebuild 2; its open question (does the
game's arm solve take new bone lengths?) measured first, with the test console.

## What the running game showed `[measured 2026-12-11, simulator, LEMI in hand, n=1 run each]`

- The arm: `Spine_2 > L_Shoulder > L_UpperArm > L_Forearm > L_Hand`; every arm joint's place is on its parent's X axis
  (forearm 0.2817 m, hand 0.2677 m, upper arm 0.1564 m from the shoulder joint). Twist chains hang beside:
  `L_UpperArm_Twist_0..3`, `L_Forearm_Twist_0..3`, `L_Thigh_Twist_0..2`, `L_Shin_Twist_0..1`. `R_Wep < R_Hand` (the weapon's
  parent joint), `L_Wep < L_Hand`.
- The game puts each joint's local place and scale back every frame (read before each of our writes: the rest values).
- **Lengths written in UpdateMotion:** the hand's stuck, the forearm's was put back before the solve: not a route.
- **Lengths written after praydog's solve, no new solve:** the hand 0.13 m off its target.
- **Lengths written at PrepareRendering post, then `app.AnimIK2Bone.calc` again:** the hand 0.00000-0.00002 m from its target
  at both x1.3, at upper x1.5 / fore x0.8, at upper x0.5 / fore x1.5. THE SOLVE READS THE LENGTHS AT CALC TIME. At both x0.7
  the arm (0.385 m) is shorter than the reach (0.524 m): 0.139 m short, the rubber arm's case.
- **Width by scaling the arm joint itself** (R_Forearm 1, 1.5, 1.5): the hand and the gun grew and skewed, a counter scale on
  the hand did not put the gun back where it was (picture): NOT a route. **On the first twist joint** (R_Forearm_Twist_0):
  the forearm thicker, hand and gun unchanged.
- **Hand size:** an even scale on R_Hand makes hand AND gun bigger (the gun hangs on R_Wep); with 1 / that on R_Wep the gun
  keeps its size and sits in the bigger hand.

## As built (b223)

- `jointwriter`: `ask_bone_place(owner, joint, local place, ik)`: written first in flush(), each arm whose bones changed is
  solved again (once, with a moved target if a part asked one). Owner `BodyPoser`.
- `bodyposer.cpp` (+ .h, the rules in its header): reads `body.json` 4x/s; shoulder length (the upper arm's own place),
  the twist joints' places x the bone's factor, width on the first twist joint (1, a, a), hand size + the Wep counter
  scale; a part back at 0 is written once as the game's own, then left. Lengths only while the hands are the player's.
- `armstretch.cpp` owns the elbow-to-hand joints as before: it now asks them BEFORE the solve x bodyposer's factor, measures
  the arm with the factor in, and stretches on top.
- The app: `TabBody.cs`, ten rows in two columns (shoulder; upper arm and forearm length / width / size; hand size; thigh
  and shin width), BOTH SIDES, undo / redo, RESET THE BODY; ticks for Q / E and the right stick.

## Proof through the tab `[verified-live 2026-12-11, simulator, n=1]`

- Upper arm and forearm +30 %: left hand 0.00001 m from its target, the right hand 0.00001 m from where it was; the mod's
  own line: "the hands are 0.0000 m (left) and 0.0000 m (right) from their targets".
- Both -30 %: hands still on target; "armstretch: the left hand's target is 0.524 m from the shoulder, the arm 0.385 m:
  x1.36" (the rubber arm on the tuned arm, no growth). Forearm width +40 %, hand size +30 %: picture (thicker forearm,
  bigger hand, the gun its own size, in the same place).
- RESET THE BODY: both hands 0.00001 m from the start.

## Not established

- How any of it looks worn: the elbow's place with other lengths, the skin at the elbow and wrist (the part of the mesh
  on the arm joint itself is not widened), a hand's size against the grip pose and the zones.
- Thigh and shin width, the shoulder row: built by the same route, not looked at in a picture (the robot's view shows
  the right arm only). The legs' twist chains are shorter (3 and 2 joints).
- Cutscenes: lengths go back to the game's own there by design; the moment of the change was not looked at.
- The hand wall still measures the forearm before the lengths go in.

## Later the same day: the recoil kick (RE8-133, b224) and the Moves controls on top (RE8-132)

- `kick.cpp` (rules in kick.h): keys on the shot's frames from `kick.json`, the right hand IK's target moved at once before
  the hand parts (`jointwriter::move_hand_target_now`), solved again at the flush. The gun's firing clip is the one FIRE
  held, else the clip starting within 0.15 s of the trigger going down (log: "this gun's firing clip is 1").
- `[verified-live 2026-12-11, simulator, n=1]` FIRE held, frame 0 against frame 2 (the built-in key 2.5 cm / 0.6 cm / 7 deg):
  the gun moved 0.0333 m, along its own z -0.0290 (so +z is the muzzle's way), its z axis turned 7.00 deg upward; the right
  hand moved 0.0257 m. With the left hand docked on the magazine: it moved 0.0244 m with the gun. LET GO: "the shot is over
  (the gun went 2.5 cm back at its furthest)".
- The app: the Moves controls sit under the slider in the always-shown band, the Moves tab is gone; the kick's keys on the
  Timings tab (TabKick.cs).
- Not established: the kick's feel worn; a free shot's kick seen in a picture (only its log line); other guns' clips.
- Seen: Tefa's own start by the icon at 14:20 also landed on New Game (the Auto Save now reads "Village of Shadows"): F-356
  is real for him too; the start script's menu steps need the picture check built in.
