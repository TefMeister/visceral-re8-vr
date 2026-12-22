# 2026-12-22 reader: RE8-228, calm arms (the relaxed hand with no weapon out, one forearm pose), as the old build (b178) had them

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/righthand.cpp` (231 lines), `righthand.h`, `forearm.cpp` (155), `forearm.h`,
`settings.h`. Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. What the two files are

| file | Tefa's words | what it does |
| --- | --- | --- |
| `righthand.cpp` | 2026-11-01: "stop right hand animation open/close when walking with no weapon out"; 23:3x: "left hand is still animating while walking" | four things in one file: (1) a free hand's fingers held on a relaxed pose, (2) a slow finger sway, (3) the firm grip on a gun, (4) the trigger finger's pull |
| `forearm.cpp` | 2026-11-01: "left forearm is teleport swapping between poses when using the rifle and needs to be just one single forearm pose" | the left forearm's four twist joints kept on one pose while a gun is out, then turned with the hand's twist in a controlled way |

Both wrote joints directly (`set_LocalRotation`) at PrepareRendering post and AGAIN at BeginRendering pre ("once more,
after the arm solves": `righthand.h:13-14`, `forearm.h:14-15`).

## 1. `righthand.cpp`, step by step

Joints: the 15 finger joints per hand, `R_` / `L_` + `IndexF1..3`, `MiddleF1..3`, `RingF1..3`, `PinkyF1..3`,
`Thumb1..3` (`:26-35`). Game calls: `via.Joint.get_BaseLocalRotation` (the skeleton's own rest turn: "Village's relaxed
curl"), `get_LocalRotation`, `set_LocalRotation`.

**(1) The still hand** (`struct Still`, `:43-99`; `render_point()`, `:194-210`):
- Right hand: wanted while in play (bridge live, `S_CAN_USE_HANDS`, no cutscene) and NO weapon is out
  (`s.weapon == nullptr`).
- Left hand: wanted while in play and the left hand is free: LG not held, no rack under way, no finger clip playing on
  it, no magazine or round in it, the Wolfsbane's gate does not own it, Hand Poser does not hold it (`S_POSER_HELD`).
  The game's own "gripping" flag was left out on purpose: "it flickers while LG is up" (`:203`).
- A change of "wanted" counts only after it has lasted `STILL_DEBOUNCE_S` 0.25 s (Tefa 2026-11-02: "left hand is
  twitching when walking, not animating anymore but jittery": the want flipped many times a second) (`:60-64`).
- The blend `k` runs 0..1 over `RIGHT_STILL_SEC` 0.2 s, on an ease; each finger joint = nlerp(the game's current turn,
  the target, ease(k)), written after the animation. The target is the joint's `BaseLocalRotation`, read once per
  joint.

**(2) The sway** (`:74-82`; Tefa 2026-11-02: "both need a subtle finger sway that is not tied to movement just natural
subtle hand movement"): the target is the rest turn times a small turn about the joint's own z:
`FINGER_SWAY_DEG 2.5 * w * (0.6 sin(t * 0.9 + f * 1.3 + phase) + 0.4 sin(t * 0.37 + f * 2.1 + phase * 0.7))`, `w` = 0.6
knuckle / 1.0 middle / 0.8 tip, `f` = the finger's number 0..4, the left hand's phase 2.4 so the hands never move
together (waves of about 7 s and 17 s). **Only with nothing in hand at all** (Tefa 2026-11-09: "while a gun is in hand
and no button is pressed, hand must still not move slightly and subtly, that is only when there is nothing in hand at
all"): with a gun out the free left hand is held still with no sway (`:210`, the last argument).

**(3) The firm grip** (`struct Firm`, `:105-165`; Tefa 2026-11-09: "hand pose on the gun must always be the pose it has
when a shot has just been fired, firmly on the grip, right now after a shot is fired, about 3-5 seconds later the hand
loosens and starts the subtle movement animation"):
- `FIRM_CAPTURE_S` 0.12 s after a live shot (`recoil::last_shot_s()`), within a 0.5 s window, the right hand's 15
  finger turns are read and kept PER GUN ID (in memory, until the game closes).
- From then on, whenever that gun is in hand and the right hand has no other job (not on the bolt, not at the
  Wolfsbane's cover or lifted, no finger clip, not `S_IS_RELOADING`, the GM 79's latch thumb not in use), the fingers
  are eased (`FIRM_EASE_S` 0.15 s) onto the kept turns every frame. Before a gun's first shot of a session its hand is
  the game's.
- b152: while RT is down and `FIRM_TRIGGER_FREE_S` 0.25 s after, the three index joints are neither held nor read (so
  the trigger finger can move); a capture taken mid-pull reuses the older index turns, or is skipped if none exist.

**(4) The trigger finger** (`trigger_pull()`, `:216-247`, b152): while RT is held with a gun, the three right index
joints are bent further about their own z by `TRIGGER_PULL_DEG {4, 20, 10}` (knuckle, middle, tip), eased over
`TRIGGER_PULL_S` 0.07 s, as the LAST write of the frame. A lesson in it: BeginRendering comes twice a frame on Two
Frame Sequential, and bending what was already bent doubled the pull (measured); the base is read once per frame number.

## 2. `forearm.cpp`, step by step

Joints: `L_Forearm_Twist_0..3`, `L_Forearm`, `L_Hand`. Game calls: `get_LocalRotation`, `get_LocalPosition`,
`get_Parent`, `set_LocalRotation`.

The measured fault (`forearm.h:3-6`) `[reported, simulator, 2026-11-01, n=1]`: when the right hand let go of the rifle's
bolt, `L_Forearm_Twist_1..3` jumped 100 degrees in one frame, then 51 and 52: "the game works the twist joints out from
the left hand's turn, and a quick turn flips them".

1. **When:** a weapon is out (any weapon id; a new id starts over). Nothing with no weapon.
2. **Settle:** `FOREARM_SETTLE_FRAMES` 45 frames after the draw, the four twist joints' local turns are read and kept
   ("the draw settles first: its pose is the one kept") (`:128-139`).
3. **b094, the plain hold:** those turns are written back every frame at both points, until the gun is put away or
   changed.
4. **2026-11-09, the twist follows the hand** (`FOREARM_TWIST_FOLLOW_ON`): the kept pose becomes the ZERO of a twist.
   - `learn_layout()` (`:54-93`): `L_Hand` must hang from `L_Forearm`; the forearm's long axis = the hand's local place,
     normalised (refused if shorter than 2 cm); each twist joint's parent (the forearm or another twist joint) and its
     place along the axis give its share: 0 at the elbow .. 1 at the wrist, times `FOREARM_TWIST_SHARE` 1.0. A joint
     whose parent is neither is only held.
   - `hand_twist()` (`:41-48`): the hand's local turn split into swing and twist about that axis:
     `2 * atan2(dot(q.xyz, axis), q.w)`, wrapped to (-pi, pi].
   - `follow()` (`:96-108`), ONCE a frame, at BeginRendering pre ("on the solved hand: two reads at two moments would
     rock the twist back and forth", `:147`): the twist wanted = the hand's twist since the gun settled, unwrapped to
     the value nearest the current one ("never a jump across +-180"), capped at `FOREARM_TWIST_MAX_DEG` 150 either
     way, and approached by at most `FOREARM_TWIST_RATE_DEG` 20 degrees a frame (a log line when the hand turned more
     in one frame, at most 20 lines).
   - `write()` (`:110-121`): each twist joint = its held turn (in the forearm's frame) turned about the axis by
     twist * its share, converted back to its parent's frame.
5. LEFT forearm only. The right forearm and both upper arms' twist chains were never touched.

## 3. What is written about how it went

- The still hand, the debounce and the sway each answer a worn report of Tefa's (quoted above). The free hand's
  "docked by the game, put back" flicker that caused the twitch was traced to `smooth.cpp` firing 65,905 times in a
  17-minute worn run (`modding-notes/2026-11-10-the-free-left-hand-was-drawn-from-an-old-reading.md:8`) `[reported]`.
- The firm grip, b152's trigger finger, and the forearm's follow have no "worn, good" line that I found: the code
  comments quote the asks, not the results `[inferred-static: absence]`.

## 4. What rebuild 2 already has

- **(1) the still hand: built, differently.** `fingers.cpp` / `fingers.h` (2026-11-26): per hand, once the player has
  stood still for `REST_STILL_S` 1.0 s with that hand empty, the 15 finger turns are read ONCE (the game's own
  standing fingers) and asked of the joint writer every frame while the hand is empty and the hands are the player's
  (`Owner::FingersRest`, the lowest owner: any hand part outranks it). It stands down for a cutscene, the game's own
  arms, a resting controller, and for the right hand while it holds a weapon `[inferred-static]`.
  Differences from the old: the rest pose is the game's standing fingers, not `BaseLocalRotation`; no ease in or out
  (`RIGHT_STILL_SEC`); no debounce; no sway.
- **(4) the trigger finger: built.** `trigger.cpp` (RE8-209): the gun's own `Trigger` joint turns and the right index
  curls with RT, through `fingerwall.cpp`, with its own file `trigger.txt` `[inferred-static]`.
- **The right hand on the gun:** `fingerwall.cpp` + `gunshapes.cpp` (RE8-208): the right fingers stop on the gun's
  shapes and close onto the grip; `handpose.cpp` puts a hand at a spot on Hand Poser's pose. These are rebuild 2's
  answer to "firmly on the grip" and outrank anything captured from a shot `[inferred-static]`.
- **The joint writer** (rules 1-3): one ask per joint per frame, in a fixed owner order, written once at
  PrepareRendering post. `jointwriter::ask_local_rotation(Owner, joint, q)`, `read_local_rotation`.
- **The twist joints are already known and written by one part:** `bodyposer.cpp:23, :126` finds `<part>_Twist_0..3`
  for the Body Poser's width (a SCALE on the first twist joint, and the twist joints' places for the length);
  `modding-notes/2026-12-11c-body-poser-on-rebuild-2.md:10-11` lists the chains (`L_Forearm_Twist_0..3` etc.) with the
  measured bone lengths (forearm 0.2817 m) `[reported]`.

## 5. What rebuild 2 lacks (this is the port)

1. **The left forearm's one pose and the controlled twist: nothing of it exists.** No rebuild 2 part reads or writes a
   twist joint's TURN `[inferred-static]`. Whether the 100-degree flip still happens in rebuild 2 is not written
   anywhere: the left hand is now placed by `leftgrip` / `jointwriter::ask_hand_target` and the arm is solved again
   at the flush, so the game's own twist maths sees a different hand than in b178 `[hypothesis]`. **Measure before
   building:** log `L_Forearm_Twist_1`'s frame-to-frame turn during `boltrightround.py` (the old fault's own moment:
   the right hand leaving the bolt) and a left-hand dock / undock; a jump over about 30 degrees in one frame is the
   fault.
2. **The sway** (nothing in hand only) and **the ease / debounce** of the still hand.
3. **The firm grip** as b178 had it. Probably NOT to port as it was: it holds a pose captured from the game's own
   shot animation, and rebuild 2's rule since 2026-12-20 is that Tefa makes the hand poses and the fingers meet the
   gun's shapes. Ask before building; the old numbers are in section 1 if he wants it.

## 6. Shape of the port, to rebuild 2's rules (a suggestion)

- **Forearm:** a small new part (`forearm.cpp`, switch `forearm`), `pose()` at PrepareRendering post, AFTER the parts
  that ask hand targets and before `jointwriter::flush()`. Two things change against b178:
  - b178 read the hand's twist at BeginRendering, after the last solve. Rebuild 2 runs nothing there (rule 1) and the
    arm is solved again INSIDE the flush, so at `pose()` time the hand's local turn is last frame's solve or praydog's
    pre-solve. Options: read the twist in an `after_flush()` (as `wall` and `bodyposer` do) and write the twist joints
    one frame late (the rate limit of 20 degrees a frame already makes it lag by design), or work the twist out from
    the hand TARGET that `jointwriter::asked_hand_target` will use. The first is simpler and matches the old "once a
    frame, on the solved hand".
  - **One writer per joint:** `bodyposer` asks the twist joints' place and scale; the forearm part would ask their
    turn. `jointwriter.h:56` says a place-only ask and a turn asked by another part "can both stand"; a new `Owner`
    row is needed, placed by who should win (the sleeping arm's held turns, `SleepHands`, should stay above it).
  - Keep the numbers (45 frames, share 1.0, cap 150, 20 degrees a frame) in a tuning file, not in code.
  - The right forearm: boltright (today) moves the RIGHT hand quickly onto the bolt; if the flip is the game's maths
    it can happen there too. Build the part side-agnostic and switch the right on only if the measurement shows it.
- **Sway / ease:** inside `fingers.cpp`: the target per joint becomes rest * sway(t), blended in over 0.2 s, with the
  0.25 s debounce on the "empty" decision; sway only when `gun::now().transform == nullptr` and the bridge's
  `S_WEAPON` is 0 (nothing in either hand's job).
- **Proof on the robot:** the twist joint's largest one-frame turn before / after, over the same script; for the sway,
  two pictures of an empty hand 8 s apart with a still robot (the fingers differ by a few degrees) and a log line of
  the sway's current degrees.
