# 2026-12-22f: the right hand works the F2's bolt (b297 to b303), the bolt stays shut after a shot, the W870's shell joint

RE8-223 (and one line of RE8-207). Build PC, `/lm`, the OpenXR Simulator with the robot's hands. Nothing here was worn by Tefa.

## What was built

**`boltright.cpp` (new, rebuild 2's rules; the old build's `rack_right.cpp` only read).** On a bolt gun (F2, F2 Mercenaries):
LG on the front grip + LT held make RG ready; a fresh RG press sends the right hand from the grip onto the bolt's joint in
0.15 s. While it is there the rifle is carried by the LEFT controller (it trails it, 63 % of the way in 0.40 s), the left
hand stays docked on the front, the right controller pulls the bolt, and no shot is handed to the game. RG let go: the hand
glides back (0.15 s), then the rifle and the hand ease back onto the right controller over 0.30 s; LG let go in the middle:
the same in 0.12 s.

- The bolt's one number and its lift stay `partmove.cpp`'s: the right hand is its THIRD source (`boltright::pull_u()`),
  beside the app's slider and the left hand.
- The gun's transform is written by the joint writer alone: `jointwriter::carry_gun_now()` writes it at once (so every part
  that runs after it reads the carried rifle) and once more at the end of `flush()` after the arms are solved;
  `put_gun_back_now()` puts the gun's own place on its parent back at the end. Nothing at BeginRendering.
- The right hand: `ask_hand_target(Owner::BoltRight, ...)`. The left hand's dock frame is the grip ON THE CARRIED RIFLE
  (`boltright::gun_hand()`, one line in `leftgrip.cpp`), not the right hand's target.
- Tuning without a rebuild: `boltright.txt` in the mod's data folder, five numbers (the hand's nudge on the bolt x y z in
  cm in the gun's axes, palm 1 / wrist 0 on the bolt, the hand turns with the lift 1 / 0). Default `-4 0 0 1 1`.
- Switch `boltright` in off.txt.

**A front grip zone on every long gun (`leftgrip.cpp`, b298).** A LONG gun with no kept grip hold had no front grip zone at
all (the zone had no anchor), so the F2's front could not be held in rebuild 2 `[verified-live 2026-12-22, n=1, simulator:
zones "part, mag, mag-hc, well" on b297, "grip" added on b298]`. The zone now sits 40 % of the way from the part's joint to
`vfx_muzzle`; the first LG there keeps "the hand as it came" as that gun's hold, as on a pump gun. This is new for the
WCX, the Dragoon, the SA-110 and the GM 79 too (not looked at on those).

**The bolt stays shut after a shot (`partmove::keep_shut()`, b302).** While the bolt is due and no hand has it, its joint
is written at rest (place AND turn) every frame, after the game's after-shot motion. The old build cut the body's motion
layer at frame 8 in a script instead (`engine-research/inbox/2026-12-22-reader-f2-aftershot-and-w870-shell.md`). Bolt guns
only; a pump gun's pump is not kept shut. Not looked at: whether the arms still play the game's bolt animation, and the
bolt's own sound.

**The W870's shell joint (RE8-207, b301).** `gun::SHELL_JOINTS` = "Bullet", "ShotgunCartridge_FK_0"; `pool.cpp` and
`shells.cpp` ask both.

## What the robot measured

| build | what | result |
| --- | --- | --- |
| b297 | never tried in play | the F2 had no front grip zone |
| b298 | `boltrightround.py`, both stages | the hand reaches the bolt, RT refused meanwhile, racked, bolted; but the rifle slid 8 cm forward at the take and the bolt pulled itself |
| b299 | probe lines | both controllers' WORLD places move 8.2 cm at RG with the robot still; RG alone moves the camera the same |
| b301 | `boltrightround.py rounds` | PASS |
| b302 | `boltrightround.py rounds` | PASS; after each shot "the bolt is due: kept shut and down", no "the bolt is up" until the hand takes it |
| b303 | `boltrightround.py rounds` | PASS; 0 exceptions and 0 refused joint asks in the log (b298 to b302: one exception per handover) |

- `[verified-live 2026-12-22, n=2, simulator]` (b301, b302) LG front + LT, RG: `boltright` on, the right hand 15.4 cm from
  where it was, the gun 0.0 cm; the right controller 9 cm back: pulled 1.00, lift 1.00, by "hand"; forward: 0.00 / 0.00;
  RG let go: off, the gun 0.0 cm from where it began. With rounds: 4 kept, racked, shot, second shot refused, bolted, the
  case thrown at the back, shot.
- `[verified-live 2026-12-22, n=1, simulator]` RT while the right hand is on the bolt: no shot.
- `[measured 2026-12-22, simulator]` **RG is the game's AIM**: the VR layer hands the right grip to the game as the left
  trigger (`re8_vr.lua`, "gripping right joystick causes left trigger"). On the F2 the scope picture comes up and the camera
  moves 8.2 cm forward while it is held (the body's place does not). Both controllers' world places jump with it. That is
  why b298's trailing rifle was left behind and its bolt pulled itself. Two fixes: `S_BLOCK_AIM` (bridge slot 65: while
  LG front + LT are on a bolt gun, or the hand is off the grip, the script does not hand RG over), and the rifle's
  trailing and the pull are measured in the ROOM (the controllers' room readings), so a step with the stick cannot pull
  the bolt either `[inferred-static for the stick; the aim case verified by the PASS above]`.
- `[verified-live 2026-12-22, n=1, simulator]` W870 TAC on b301: "the second magazine of the W870 TAC is ready" (the copy is
  made, no warning), a shell is in the hand at the pouch (state 1). `shelltest.py` did NOT get it to slide in: the port
  (the rest place of `ShotgunCartridge_FK_0`, 27 cm in front of the gun's origin) was not reached or is not where the
  shells go in. `[hypothesis]` `LoadingGate_FK_0` is the joint to try.

## Mistakes of mine, for the record

- b297 to b302 THREW FOR ONE FRAME AT EVERY HANDOVER: `start_handover()` logged through `say()` with a `%s` where a number
  was passed. REFramework caught it ("Exception occurred in on_post_application_entry callback (PrepareRendering)"), the
  rest of that frame's joint work was lost, and the next frame logged "fingers-rest asked for a joint fingers-rest
  already has". Found by Gold Digger's read of the run logs, fixed in b303 `[verified-live 2026-12-22, n=1, simulator: 0
  exceptions, 0 refused asks over a whole round]`. Lesson for every part: an exception line in the log right beside a
  "refused" line means one of OUR frame steps threw.

- b300 is NOT a build: `build.sh` stopped on the size scan (pool.cpp 801 lines) and my command went on to snapshot and
  start the game. Its number holds b299's files (said in its result line). The build step now stops the chain on a failure.
- The first robot round ran on an EMPTY gun (the app's `gun:` gives one): the game holds an empty gun's bolt back, so
  "pulled 1.00" meant nothing. The round that counts is `boltrightround.py <folder> rounds`.

## Where the hand sits on the bolt

Simulator pictures at nudge 0, +5 and -7 cm (x, the gun's axes): 0 puts the palm on the bolt's joint (the rifle's middle
line, left of the handle's knob), -7 puts the hand on top of the receiver. Default set to -4. The hand's pose on the bolt
is Tefa's to make (Hand Poser); the old build's kept pose is `dev-archive/hand-poses/archive/2026-11-06-before-defaults/guns/ri3042_Inventory @ right hand on the bolt.json`.

## Left over

- Tefa in the headset: the whole thing (RE8-223's test line on the board).
- The kept rounds do not survive a save while a rack is due (no save hook found; not looked for this session).
- The W870's shell at the port (above).
- A pump gun's pump still runs by itself after a shot if the game does that (not looked at).
