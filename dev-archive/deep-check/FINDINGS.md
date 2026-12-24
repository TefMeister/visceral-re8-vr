# Deep check: findings

One list, worst first: crash or lost save, wrong in play, slow, leftover. Written by `/dc`, which only reads: nothing
here was seen in a run unless its line says so. A line leaves the open list only as **fixed in build N**,
**cleared: why**, or **kept on purpose: whose words**. Owner: the game's next `/pd` or `/lm`.

CERTAIN = every step was read in the code. SUSPECTED = one step is not proven; the cheapest test that decides it is named.

Paths are under `dev-archive/rebuild2/native/src/`. "The logs" are the three kept ones of 2026-12-23 (b308 run 1 and 2, b309).

## Open

### Crash

- **DC-001 · SUSPECTED · crash at a load** `[inferred-static 2026-12-23]`
  What the player would see: the game closes at the moment a load begins (a death, loading a save). Rare, no pattern.
  Where: `base.cpp` 124-134 (`Call::set_value`, `Call::set_float`) and `jointwriter.cpp` flush. Every READ of the game goes
  through REFramework's checked call; every WRITE of a joint or a transform calls the game's function directly, and most
  targets are not asked "are you still alive" first (`ask_joint_world`, `ask_local_rotation`, `ask_bone_place` keep a bare
  address from the parts; only the hand targets, the carried gun and the pool's late placing are asked).
  Trigger: the player goes away between our two steps of one frame. That frame exists: b309, 13:21:37.360 to .379, seven
  reads of dead objects threw before the "player is gone" line. A part that hands its joints back when the hands stop being
  the player's (the rubber arms, the fingers, `g_extra_kept`) can write in exactly that frame.
  Against it: every load in the logs went by without a crash, and in b309 the failing reads stopped the parts before they wrote.
  Test: none needed: ask `is_managed` of the player's transform once at the top of `on_prepare_rendering`, and drop the
  frame's asks and `g_extra_kept` when `ready`'s generation changes. Two small guards; watch that `call resting` lines at a
  load go away.

### Wrong in play

- **DC-002 · CERTAIN · on the board: RE8-252, F-542 · rounds lost** `[inferred-static 2026-12-23]`
  What the player would see: some bullets are simply gone after putting a gun away in the middle of a reload.
  Where: `reload.cpp` new_gun (347-377).
  Trigger, two ways: (a) after the swap with a spare, the old magazine stays in the palm for as long as the left grip is
  held; put the gun away or take another one now (right grip in a holster spot) and all rounds of that old magazine go:
  `g_extra` is cleared and `g_extra_rounds` never reaches `g_kept`. (b) the gun's own magazine is on its way back in
  (INSERT, GUIDED, FINISH) when the gun leaves: its rounds are set to 0, neither seated nor kept.
  Letting the magazine fall in the same places keeps the rounds, so the loss is not meant.
  How to prove: LEMI with 9 of 10, spare from the pouch, swap, keep LG, RG in the holster: count loaded + carried before and after.
  Belongs with shape B (RE8-223, RE8-251), which rewrites this counting: build it in there, not on its own.

- **DC-003 · CERTAIN · on the board: RE8-253, F-543 · a spare magazine that cannot go in** `[inferred-static 2026-12-23]`
  What the player would see: a fresh magazine in the left hand, B pressed before that hand reaches the gun, the old
  magazine drops, and the fresh one will not go in however it is held to the gun. Letting go and fetching another works;
  dipping the full hand into the pouch again shows TWO magazines in it.
  Where: `reload.cpp`, state NOMAG (621-638): only the OLD magazine is taken at the well; the SPARE has no branch.
  Trigger: LG at the pouch with the gun's magazine still in, then B with the left hand away from the gun.
  The old build had it: "the spare becomes the ordinary magazine in the hand and seats at the well by itself"
  (`modding-notes/2026-11-11b-two-magazines-in-the-hand.md`). Lost in the rebuild; no note says on purpose.
  How to prove: the robot: spare, B away from the gun, hand to the well: today nothing. Cure idea: in FALLING / NOMAG a held
  SPARE becomes the magazine in the hand (`g_same` false, armed).

- **DC-004 · CERTAIN · on the board: RE8-254, F-544 · the spent case does not fly** `[inferred-static 2026-12-23; the delay measured in the logs]`
  What the player would see: shoot a shotgun and pump it fast: no shell comes out at that pump. It comes at the next one.
  Where: `eject.cpp` with `rack.cpp` pump_frame. The game asks for the case some time AFTER the shot: M1897 0.50, 0.53 and
  0.55 s, W870 0.43 and 0.54 s, F2 0.85 to 0.89 s (n=6). `by_hand()` at the back of the pump throws only a case already
  asked for. The robot pumps many seconds later, so its checks could not show this.
  Three more ways the same case stays in: the last round (the gun is empty, "no pump due", so the pump that follows throws
  nothing; with the F2 the rack after the new magazine throws nothing either); the gun put away between the shot and the pump
  (its waiting case is forgotten: b308 run 1, 12:40:05).
  How to prove: robot, shot, pump at the back 0.3 s later: no "spent case is thrown now" line. Cure idea: remember "a shot was
  fired, no case thrown yet" at the shot itself; the part at the back throws, and the game's late request is then swallowed.

- **DC-005 · SUSPECTED · a holster works in cutscenes and menus** `[inferred-static 2026-12-23]`
  **CONFIRMED AND FIXED 2026-12-25** (dll `0c57964e251e`, note 2026-12-24c section 4): the case open, RG at the hip changed the gun; now `ready::Snapshot::screen_open` stops holsters, pouches and B's tap. A film: built the same way, not seen.
  What the player would see: right grip near a shoulder or hip during a film, or with the inventory open, and a weapon is
  drawn or put away.
  Where: `holsters.cpp` frame (187-217): it asks only "is the script alive", never "are the hands the player's"; nothing
  further down asks either (`gate.cpp`, `gunpick.cpp` equip_item / put_away). The old build stood down in a cutscene. The shell
  pouch of the shotguns (`shells.cpp` frame) has the same gap, with less to go wrong.
  Not proven: what the game does with a weapon change at such a moment.
  Test: pretend headset: inventory open, RG in the right hip spot; then the same in a film. Or add the check (one line). Note:
  the tablets have that check and still opened in the New Game film, so look at what the flag says there first.

- **DC-006 · SUSPECTED · the knife's spot puts a grenade away** `[inferred-static 2026-12-23]`
  **CONFIRMED AND FIXED 2026-12-25** (same build): both throwables tried went away and no knife came; melee is asked by number now.
  What the player would see: a pipe bomb or mine in hand, right grip at the knife's spot: the bomb goes away and the knife
  does not come; a second press brings it.
  Where: `holsters.cpp` draw_from, `melee_back`: "something in hand that is not a gun, and this slot holds something that is
  not a gun" counts as the same weapon.
  Not proven: that a throwable in hand is seen the way the knife is (a transform, no gun part).
  Test: a throwable in hand, RG at the knife's spot, read the "holsters:" line.

- **DC-007 · SUSPECTED · a crooked magazine after a holster trip** `[inferred-static 2026-12-23]`
  **DISPROVED 2026-12-25** (`playround.py trip`, LEMI, n=1): the seat after such a trip is 0.01 mm and 0.00 degrees from the old one.
  What the player would see: a gun put away while its magazine was in the hand; later the fresh magazine sits askew in it.
  Where: `reload.cpp` frame, the branch for "came back without its magazine" (498-501): the seat is taken from wherever the
  magazine joint stands at that moment, and nothing says it was put back first.
  Against it: the LEMI in b308 run 1, put away with the magazine on the floor (12:49), had the same seat as always at 12:54.
  Putting it away with the magazine IN THE HAND was not in the logs.
  Test: magazine in the hand, gun away, gun out, a fresh one in, look. Add the seat's numbers to that log line (every other
  way in logs them).

- **DC-008 · CERTAIN · small, looks** `[inferred-static 2026-12-23]`
  **FIXED, seen 2026-12-25**: the M1911's magazine on the carpet shows brass at its lips.
  What the player would see: a magazine dropped with rounds in it lies on the floor as an empty one.
  Where: `reload.cpp` pose, FALLING (746): `floormag::land(..., 0)`; the old magazine dropped out of the palm (789) hands its
  real count over. The rounds themselves are safe. Goes with RE8-225 (the magazine's look follows its rounds).

- **DC-009 · CERTAIN · small, feel** `[inferred-static 2026-12-23]`
  What the player would feel: a buzz in the empty left hand when a dropped magazine reaches the floor.
  Where: `reload.cpp` set_state (120-125) pulses the left hand at EVERY step, also "it is gone".

- **DC-010 · CERTAIN, but only if two things meet in one frame** `[inferred-static 2026-12-23]`
  Where: requests are made one frame after they are asked (`gate.cpp`). (a) `shells.cpp` counts a shell as "on its way"
  (`g_pending`) and only the request takes it off again; a request dropped because the player just went leaves it, and every
  shotgun then counts as full one shell early until the game is restarted. (b) the magazine's and the shell's requests act on
  whatever gun is in hand by then; the rack's request checks the gun first. The logs show 0 dropped requests.
  Cure: clear `g_pending` on a new player; give (b) the rack's check.

### Slow

Nothing found that a player would notice. Not measured here: how long the small files take that are written or read again
during play (`zones_state.json` is written 4 times a second also when no app is open).

### Leftover

- **DC-011 · CERTAIN · words that are no longer true** `[inferred-static 2026-12-23]`
  `reload.h` 28-35 says the rack, the rumble and the floor are not built and the file "never run"; `pool.h` 26 and `magtune.h` 16
  "never run"; `holsters.h` "NOT built into the mod"; `floormag.cpp` `LYING = 3` "as many as the pool keeps copies for" (it keeps 44).
  Offered and called by nobody: `rack::due`, `eject::waiting`, `bbutton::held_s`, `nodock::on`, `gun::is`.

## Cleared while reading (so nobody hunts them again)

- "The shared part look-up rests 5 s after two failures, so the gun and the hands are blind": true, but it happens only as a
  player goes away, and the rest ended about 4 s after the new player came, in the fade (n=2 loads). cleared: no effect in play.
- "A magazine on the floor disappears when its gun is put away and drawn again": the gun stays the same object; only a load
  makes a new one, and a load clears the floor anyway. cleared by the logs.
- `rack.cpp` 121, the compiler's empty-pointer warning: cannot happen, the caller already needs a known gun.
- The crash at every close (RE8-214) has nothing to do with these files as far as reading shows: no cause found here.

## Fixed, cleared or kept

(none yet)
