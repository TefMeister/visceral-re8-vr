# 2026-12-19: the LEMI's own collision shapes, fingers that close onto the gun, the overhand rack, the eased let-go (b267-b272)

Build PC, Opus, the OpenXR Simulator with the robot's hands, the Church save (LEMI). Tefa's ask of the day (one job for the
EVP app, board rows RE8-198 to RE8-204): *"place the collision zones to follow fingers as accurately as possible and for
slide rack, go through the hand placement frame after frame, rotating around the weapon to see that Ethan's hand is always
touching the weapon with all the available 3 fingers of his left hand, but not clipping through, and moving slightly when
he pulls the slide down, then the hand animation of letting go of the slide so fingers open quickly but smoothly"*. Tefa's
answers before the start: frame checks by numbers with pictures where needed ("yes whatever you have to do and take as
long as you need"), the sounds made new ("make new ones").

## What was built

| ID | What | Build | Where |
| --- | --- | --- | --- |
| RE8-198 | The gun's own collision shapes: tubes riding the gun's joints (Slide, Magazine, Body ... or the gun itself), per gun, `gunshapes.json`; drawn WITH depth (cyan), so a shape shows only where it stands out of the metal; every finger of both hands measured to them | b267 | native `gunshapes.cpp`; app `GunShapes.cs` (Collision tab: add, copy, other side, pick, the joint, size, length, x y z, turn, tilt, the mouse drag) |
| RE8-198 | The LEMI's 47 shapes FITTED to its real surface: `gsprobe.py` pushed a 3 mm ball out along 143 lines through the gun (Ethan's hands hidden) and noted where cyan first showed; `gsfit.py` holds the table, `gscheck.py` measures it: mean 0.77 mm from 116 surface points, 102 within 1.5 mm | b267 | `tools/sim/gsprobe.py`, `gsfit.py`, `gscheck.py`, `lemi-surface-2026-12-19.json`; seed `data/gunshapes.json` (keep) |
| RE8-199 | The LEFT fingers meet the gun's shapes; while the left hand holds a gun part or a magazine (or the app's puppet holds LG) each finger CLOSES onto the gun until its two outer bones touch (0.5 mm of air, `collide.air_gun`), and is pushed out if they go in. The knuckle bone resting on the gun counts as the palm on the metal | b268-b271 | `fingerwall.cpp`, `fingermath.h` (`wrap_next`, `toward_of`, `measure_tubes`), `collide.gun_fingers`, `collide.air_gun` |
| RE8-200 | The overhand rack hold: palm over the slide's left top edge, index and middle hooked over the top onto its right side, thumb on the left; placed by numbers (`placer.py`), learned as the LEMI's `slide-left` hold; its finger pose `LEMI @ slide from the left.json` (DEGREES: F1 -5, F2 -45 / -38, F3 -35 / -28); the rack's keys lift the hand 3-4 mm and tip it back up to 6 degrees mid-pull | b269-b271 | `data/gripdata.txt`, the game's `tracks.json` (`3046` `rack-left`), the pose file |
| RE8-201 | Letting go: each left finger eases back to its pose over 0.25 s (fast at first, settling softly) | b272 | `fingerwall.cpp` (`release_bend`) |

## Proofs [verified-live 2026-12-19, simulator, robot, n=1 each]

- The fit, six sides: `pictures-2026-12-19/re8-198-lemi-shapes-six-sides.jpg` (only thin cyan bands), before: `re8-198-first-guess-six-sides.jpg`, bare gun `re8-198-lemi-bare-six-sides.jpg`.
- The rack, every third frame 0..60 (21 frames): index 0.0-1.2 mm, middle 0.7-1.4 mm, thumb 0.0-0.9 mm from the slide: touching on every frame, never inside. The slide went back 45 mm and the hand rode it.
- Pictures at frames 0, 30, 60 from six sides each (scratch); the final hooked pose at frame 30: `pictures-2026-12-19/re8-200-rack-frame-30.jpg`.
- The let-go at frame 60: index -20.5 -> -0.2 degrees, middle -16.1 -> -0.1, thumb 3.3 -> 0.0, in 0.19 s, in shrinking steps (5.6, 2.4, 2.4, 1.9 ... 0.2).

## Things learned

- The game's script view (Lua, `get_Position` on the player's joints) reads the hand BEFORE the mod moves it (52 cm off); the mod's own after-flush numbers are the truth (`gunshapes.lh_gun` in the state file, `lhand.py`).
- Hand pose files are in DEGREES (a -0.6 "curl" is nothing).
- `install.sh` writes `data/gripdata.txt` over the game's copy: a hold changed in the game folder alone is lost at the next install.
- Ethan's hands are hidden for measuring by `set_DrawSelf(false)` on `pl1000HandR` / `pl1000HandL` (their mesh's DrawDefault does nothing); the player's own DrawSelf hides the gun too.

## Not established

- Anything worn. The other rack row (`part`, from the top) still has the old floating hold. Ethan's ring and little finger (lost) are skipped throughout.
- RE8-202 (the magazine into the hand), RE8-203 (the magazine against the gun), RE8-204 (sounds) not started.

## Evening (b274-b279): the shotgun, the right hand, the trigger (Tefa's second batch, "this is as much as i will let queue up before testing")

| ID | What | Build | Proven |
| --- | --- | --- | --- |
| RE8-205 | The M1897's 33 collision shapes (pump on its own joint `Reload_Slider`), fitted to 138 surface lines (`gsprobe.py m1897`, `m1897-surface-2026-12-19.json`): mean 1.7 mm off; the grip-wrist the loosest | b275 | pictures from four sides, hands hidden (thin bands) |
| RE8-207 | SHELLS BY HAND (`shells.cpp`): LG at the ammo pouch with a pump shotgun out = a shell between thumb and fingers (the pool's copy of the gun's own `Bullet`), placed FROM THE FINGERS (base on the thumb tip, nose toward index and middle), so it turns with the hand; the fingers close onto it. At the port (the gun's own `Bullet` at rest, 5 cm reach) it slides in over 0.45 s, the hand riding it (Owner::Reload) so the thumb stays behind the base, following 3 cm in and stopping at the mouth; the shell goes 6.5 cm in and is gone; the game's `reload(System.Int32)` adds one round. `shells.txt` (source copy, keep) | b274-b278 | robot, n=1: taken at the pouch, slid in, loaded 0 -> 1, carried 20 -> 19. Fingers on the shell: index / middle 0.0-0.9 mm; the thumb was 3.7 mm into the base (hold moved 5 mm, not re-measured) |
| RE8-208 | The RIGHT hand on the gun: its fingers stop on the gun's shapes and close onto the grip; the index (trigger finger) is only kept out of the metal | b274 | numbers only (middle / ring / little knuckle bones sit 2-3.5 mm into the LEMI's grip shapes: the game's own hold, bending cannot move them) |
| RE8-209 | The trigger moves with the pull: the gun's own `Trigger` joint turns back 22 degrees and the right index curls 35 onto it over 0.07 s (0.10 s back); the controller gives held / not held only (RE8-210: the real pull amount, later) | b274-b275 | pictures rest / pulled from both sides |
| test | `visceral_re8_test_shells.lua` (TEST ONLY): 20 shotgun shells whenever the M1897 is in the case and none are carried | b279 | not run (the same calls as the probe's give, which worked) |

Learned: `find_method` by a plain name takes the first overload (`reload()`), so a one-argument call needs the signature
(`reload(System.Int32)`). The robot's left arm reaches the M1897's port only with the gun pulled in low and close; with
the camera flying the app owns the left hand, so shell pictures need another way (none taken). The robot's hands must
keep their 2 mm wobble: a still controller counts as asleep.

Not done: RE8-206 the pump hold (the left hand on the M1897's pump has no placed hold yet); the shell stage seen in a
picture; RE8-202..204 (the LEMI's magazine, its collision, sounds).

## Tefa's headset test of b279 (2026-12-20 00:5x)

[verified-live 2026-12-20, n=1, Tefa in the headset]
- RE8-200/201/199, LEMI rack from the left: the hand is "really off, clipping through the gun and on the lemi right side
  slider, way off to the left". The robot's frame check (all 3 digits 0-1.4 mm from the slide) disagrees with what Tefa
  sees: the robot's check is the suspect one. Tefa tunes the hold by hand next session, with guidance.
- RE8-207, shells: "ammo comes out and goes smoothly into the gun", the hand holding the shell is wrong and needs hand
  tuning; "the idea works".
- RE8-209, trigger moves with the finger: "works" (closed). The analog trigger is spelled out on RE8-210: the finger
  curls from the first touch of the controller trigger, the shot fires at half, the full pull takes the gun's trigger to
  its end.
- RE8-198, gun shapes: "they look right, but i do need to fine tune them"; they trail behind the gun when it moves
  (F-488 / RE8-212). Lead [inferred-static]: `pool::pose()` runs before `jointwriter::flush()` in plugin.cpp, while
  `gunshapes::place()` asks for the tubes after the flush, so they are drawn one frame late.
- New idea RE8-211: the gun gives way when the left hand pushes it, the way the fingers of both hands give way.
- RE8-208 (right fingers into the grip): not answered.
