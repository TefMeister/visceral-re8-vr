# 2027-01-01, /pd (Fable): what grows in our own code over a long run, and where our code costs time each frame (RE8-320 second half, RE8-362 step 1)

[ID RE8-320] [ID RE8-362]. **Sections 1 to 4: the game was not launched, nothing in them has been run in the game.** Read: every file of rebuild 2's
plugin (`dev-archive/rebuild2/native/src`, 17,758 lines) for what is made and kept, its clock and its file writes; the eleven scripts in
`dev-archive/rebuild2/lua`; the data folder in the game folder as b326 left it. Follows note `2026-12-31c` (only the graphics card's memory climbs).

## 1. What grows with time in our own code

### 1.1 The plugin's clock gets coarse the longer the game runs: FOUND, FIXED IN SOURCE (b328, section 5)

`now_s()` (base.cpp) counted the seconds since the plugin loaded **in a float**. A float has 24 bits, so its smallest step grows with the count
`[verified-numerically 2027-01-01]`:

| the game has run | the clock's smallest step | one 72 Hz frame's length read off it: typical / worst error |
| --- | --- | --- |
| 15 minutes | 0.06 ms | 0.2 % / 0.9 % |
| 68 minutes to 2 h 16 | 0.49 ms | 1.2 % / 3.4 % |
| 2 h 16 to 4 h 33 | 0.98 ms | 1.8 % / 7 % |
| 4 h 33 to 9 h 06 | 1.95 ms | 1.7 % / 14 % |
| past 9 h 06 | 3.9 ms | 14 % / 17 % |

Eleven places took one frame's length as the difference of two such numbers: the player's speed (`ready.cpp`, which feeds the lean fix, the hand
wall's controller speeds and the handgun's spread by speed), the body turn, the carry arms, the finger sway, the trigger pull, the part pull, the bolt,
the breech (two) and the Wolfsbane's loading (two). A speed is a distance divided by that length, so its error is the table's error; an easing step
gets uneven by the same share. `[inferred-static]` that this is seen at all: before two hours it is one or two percent and most of these are smoothed.
**It is a real "worse the longer it runs" fault and the only one of ours found, but it is small, and it is NOT shown to be what Tefa feels.** The test
that would show the derivation wrong: the walk file's `dt_ms` column late in a long run on b326 against the same on b328; on b326 it must show only
multiples of the table's step, on b328 any value.

Not changed: the ~150 other uses of `now_s()` are "has a tenth of a second passed" questions, where a millisecond or two is nothing. The walk file's own
`t_ms` column is the same float (a recorder's number, left). The bridge's turn stamp (+1 a frame in a float) stops counting after 16.7 million frames,
51 hours at 90 a second: noted, left.

### 1.2 The walk recorder piles files onto the disk: FOUND, NOT CHANGED (needs a decision)

`rec.cpp` writes one line of about 100 numbers **every frame, in every build, always on** into `reframework/data/visceral_re8/walkrec/walk-*.csv`:
57 MB a quarter hour, then that file is full; a new one after every load or every put-down controller. Nothing ever removes them.
**In the game folder now: 288 walk files, 6.43 GB, since 2026-11-26** (plus 143 hand-wall files, 0.18 GB, written because `wall.txt` is on, and the
finger trace, 21 MB, written over each run) `[measured 2027-01-01]`. That is 180 MB for every hour played. It costs disk, not frame rate: the write is
buffered and goes to disk once a second (90 lines) on the game's own thread, which can hitch when the disk is busy `[hypothesis]`.
Not deleted in this session: they are recordings, and removing 6 GB from the game folder is Tefa's word. Proposed on the board: the walk file only when
a file `walkrec.txt` asks for it (as the hand wall's does), and the recorder keeps the newest 20 files.

### 1.3 Small things that are kept and never given back: FOUND, harmless in size

- Each sphere of the pool takes a fresh holder for its model every half second until the model takes, one for its material and one for its white
  colour map; none is released when the sphere goes with its scene (`pool.cpp` step_ball / paint, `poolmake::holder_of`). A few dozen small objects a
  load, each holding our own shared file, which we keep for the whole run anyway `[inferred-static]`.
- The bridge script holds the player's movement object and its settings once per player object (`visceral_re8_bridge.lua`, the run-end hook:
  `add_ref` with no release). One small object a load `[inferred-static]`.
- `doors.cpp` remembers doors by their address in two sets for the whole run (names logged, doors that refused). Tiny; but an address can be used again
  by another object after a load, so a new door can inherit "refused" `[hypothesis]`: a correctness risk, not a memory one.

### 1.4 What does NOT grow (read, so nobody reads it again)

- **Nothing of ours is made on the graphics card over and over.** The plugin makes no textures, no render targets and no Direct3D objects of its own
  (no such call in any file). What it puts in the scene: the pool's spheres (one object and one mesh part each, made once, let go and made again only
  when their scene went), at most 48 magazine / shell copies (taken over by the same gun after a load, never made twice), the tablets' and options
  screen's pieces (`poolshow.cpp`, the same rules), three shared files asked for once. All bounded by fixed tables `[inferred-static]`.
- The made-text table (`managed_string`) and the by-name call table (`dyn_entry`) are keyed by the fixed names in the source: they stop growing
  after the first minutes.
- Every list of the joint writer, the gate, the shapes and the zones is emptied or replaced each frame; the per-gun tables are keyed by gun id.
- The scripts: praydog's ray cast makes two small query objects a frame without holding them (the loader frees those); our own scripts hold one float
  array made once.
- **So the half gigabyte an hour on the card (note 2026-12-31c) is not ours by anything that can be read.** It is the game's own streaming or
  REFramework's; the standing test (the same save 30 minutes still, with the mod and without) is still the one that would say which `[inferred-static]`.

## 2. Where our own code costs time each frame, worst first (RE8-362 step 1)

**None of this is measured: the order is by what the code does each frame, and the sizes are estimates from counting calls** `[inferred-static]`
(a call into the game through the loader costs in the order of a microsecond; from a script two to five). A frame at 72 Hz is 13.9 ms; the typewriter
house was held by the processor, not the card (2026-12-12), so processor time is what counts. The off / on / off runs of the row's step 2 are what
turns this list into numbers; `off-live.txt` can already switch every native part, the scripts need their own switch.

| # | what | why it costs | what it would save | who sees a difference |
| --- | --- | --- | --- | --- |
| 1 | **praydog's hook on every hit controller's update** (`re8_vr.lua`, `app.HitController.update`, for the knife swing) | the script is entered twice for EVERY object in the scene that can be hit, every frame; outdoors with enemies and breakable things that is the largest count we have, and it grows with exactly what Tefa named ("open areas outside"). Only the held weapon's own controller is ever used | most of it: hook only while a melee weapon is in hand, or do the swing check once a frame from the plugin | nobody: the knife works the same |
| 2 | **praydog's hook on every flat-screen element drawn** (`re8_vr.lua`, `on_pre_gui_draw_element`) | two calls into the game and a new text made for every element of every menu and HUD page, every frame | most of it: compare the element's object against a table filled once, not its name | nobody |
| 3 | **the carry recorder script** (`visceral_re8_carry_rec.lua`), a probe of 2026-11-26 that still runs every frame | four samplers a frame, each through protected calls with fresh small functions; about 20 to 30 calls into the game a frame plus rubbish for the script's collector | all of it: take it out of files.txt (it only writes log lines) | nobody; the log loses its `carry` lines |
| 4 | **the walk recorder and the two BeG0nE recorders** (`rec.cpp`) | about 50 calls into the game and 100 numbers turned into text every frame | the walk file's half: behind `walkrec.txt` (section 1.2). The BeG0nE recorders stay (the rule: wired in while a mod is in development) | nobody |
| 5 | **the finger shapes and the gun's shapes** (`fingerwall.cpp`, `gunshapes.cpp`): both hands' finger joints read and the shapes placed every frame, drawn or not | the largest block of our own calls each frame: two hands of finger joints, position and turn | a share: skip the hand that is nowhere near a gun or the other hand | nobody if the skip is right; needs the robot |
| 6 | **every call by name** (`base.cpp` dyn_ptr / dyn_value, 100 places; `component()`, 33; `field_data`, 19) | each call builds a text key and walks a table before the game is called; `component()` asks for the type by name each time; `field_data` walks the type's fields by name each time | a little on each of several hundred calls a frame: keep the found method / type / field beside the caller | nobody |
| 7 | **the switch questions and the file checks** (`switches::off`, about 45 a frame; the tuning files' dates) | small: a set look-up each; the file dates are asked once or twice a second, not each frame (checked) | next to nothing: left alone | |

What is NOT ours and was not read for cost: REFramework's own VR drawing (both eyes), the game. The row's step 2 measures those.

## 3. What is not established

- Not one number in section 2 is measured. The order of 1 and 2 against 3 to 6 is my reading of how often each runs, not a profile.
- Whether the hit-controller hook really fires for scenery as well as enemies in Village: read from the hook's shape (it sits on the class's own
  update, no filter), not counted in a running game.
- Whose the card's climbing memory is (section 1.4).

## 4. Files

The fix of 1.1: `base.h` / `base.cpp` (`Step`), and one line each in bodyturn, boltright, breech (2), carryarms, fingers, gateload (2), partmove,
ready, trigger. All 22 no-game tests and the four script tests pass `[compile-verified 2027-01-01]`.
