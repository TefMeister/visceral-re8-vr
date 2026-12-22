# 2026-12-22 reader: the F2's bolt running by itself after a shot, and why the W870's shell copy fails

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, built or deployed; no source
file was changed. The diffs below are suggestions, NOT applied.
Old build = `dev-archive/native/` (b178: C++ in `src/`, its Lua in `lua/`). Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or note says it (quoted or cited);
`[hypothesis]` = my guess, not read anywhere.

## Q1. The game's after-shot motion (24xx) and the F2's bolt

### 1.1 How the old build stopped it

- **Where:** only in `dev-archive/native/lua/visceral_re8_sounds.lua`. Nothing in `dev-archive/original-lua/` does it
  (Andyalpa's originals: a search for 24xx / set_Frame / getLayer finds only `set_Speed 1.0` resets in
  `re8_vr_holster.lua:5676-5694`), and nothing in the old C++ does it (`foley.cpp:19` names 2400..2499 "shot motion" but
  only silences sounds with the palm on the Wolfsbane's hammer) `[inferred-static]`.
- **Two cuts, both on a motion LAYER, both "jump to the end", neither freezes anything:**
  1. *By sound* (`sounds.lua:299-312`, build 8): inside the pre-hook on `app.WwiseWeaponMotionSequence.weaponTrigger` /
     `manualTrigger`. When the layer handed to the call has `get_MotionID` with `floor(id / 100) == 24`, the sound is one
     of the held gun's "hand-owned" ones (codes 1-8 of `GUN_SOUNDS`: slide, pump, bolt; `hand_owned()`, `:197-205`) and
     the headset is on: `layer:call("set_Frame", layer:get_EndFrame())` and the sound is skipped
     (`sdk.PreHookResult.SKIP_ORIGINAL`). Worn: this came too late, "frame 31 of 70 (its first hand-owned sound)"
     (`modding-notes/2026-10-24b-first-wear-grab-palm-clicks.md:165-166`) `[reported]`.
  2. *By time* (`sounds.lua:570-590`, build 9; called from `re.on_pre_application_entry("UpdateHID", ...)`, `:592-593`):
     every frame, the PLAYER's `via.motion.Motion` -> `getLayer(UPPER_LAYER)` with `UPPER_LAYER = 1` (`:32`, "the
     player's upper-body motion layer"); if `floor(get_MotionID / 100) == 24` and `get_Frame >= after_shot_cut_frame`
     and `get_Frame < get_EndFrame - 0.5`: `layer:call("set_Frame", EndFrame)`.
- **What "frame 8" is:** `after_shot_cut_frame = 8` (`:63`, overridable from `sounds.json`, `:73`): the layer's own clip
  frame (`TreeLayer.get_Frame`), a threshold, "right after the shot's kick" (`:571-573`) `[reported]`. The LEMI's shot
  clip is 42 frames in about 0.7 s (`modding-notes/2026-12-09-spheres-found-...md:48-49`) `[reported]`, so frame 8 is
  roughly 0.13 s after the trigger `[inferred-static]`.
- **Motion ids:** the whole 24xx family, by `floor(id / 100) == 24`; no single id is named. Seen: 2422 on the M1897
  (70 frames) and on the LEMI's shot; **the rifle's after-shot motion is 2400, not 2422**
  (`2026-10-24b...md:165-166`) `[reported]`. Careful: 24xx is not only shots. 2420 is in the plain take chain
  ("2100 -> 2106 -> 2420") and the V61 shows "2422 (an empty-gun idle)"
  (`modding-notes/2026-11-04-the-games-fingers-on-our-hands-every-gun.md:13`); old `foley.cpp:14` treats 2421 as an
  aim motion `[reported]`. The old cut did not tell these apart.
- **Which weapons:** the by-time cut runs only when the held gun's `GUN_SOUNDS` row (its own or its `VARIANT_OF` base)
  has code 3 (pump back) or code 5 (bolt up) (`:577-578`): 3036 M1897 (+ 3084, 3147), 3021 / 3085 W870 TAC (through
  `VARIANT_OF`, `:545`), 3042 F2 (+ 3087) `[inferred-static]`. The gun number comes from bridge slot 97. Only with
  `vrmod:is_hmd_active()` (`:195, :576`).
- **What it was for, and what was NOT shown:** Tefa's ask was the body's animation ("the rifle's bolt and gun turn, the
  shotgun's shell guard, its sound and the flying shell", `2026-10-24b...md:153-154`; then "still plays about a second
  of the game reloading animation before snapping back into my hand", `:164`) `[reported]`. The cut is on the BODY's
  layer 1 only. No note says the gun's own `Slide` joint stopped because of it. The old C++ did not hold the joint at
  rest either: `rack.cpp:335` writes it only with a hand on, travel or turn above 0, or `g_hold_closed`
  `[inferred-static]`. So "the old cut stopped the bolt joint" is `[hypothesis]`, unproven.

### 1.2 What rebuild 2 does today

- `partmove.cpp:284`: with nobody pulling, `g_p = g_game_p` and nothing is written ("the hand on the part rides the
  game's own slide"; `partmove.h` line 25 of its header: "Nothing is written while nobody pulls") `[inferred-static]`.
- The lift then follows the game: `partmove.cpp:301` `up = (hold && !g_stroke_over) || g_p > BOLT_HOME`. The game's
  after-shot motion pushes `g_game_p` past 0.08, so our own lift turns the bolt up and down with nobody on it. This is
  the "bolt is up / down" seen in the log (`modding-notes/2026-12-22e-...md:51-53`) `[inferred-static]` + `[reported]`.
- `fireclip.cpp` does NOT clip anything in play. It holds a shot on a frame (speed 0 + `set_Frame`, `:118-124`) or
  slows the scene only while the app has FIRE armed (`:232-250`); otherwise it only watches the gun's layer 0 to learn
  which clip is the shot, for the kick (`:197-231`) `[inferred-static]`. It does already have every call a cut needs
  (`getLayer`, `get_MotionID`, `get_Frame`, `get_EndFrame`, `set_Frame`, the gun's and the body's Motion, the
  float-or-double read `floatish()`), and `fireclip.h:22-24` says a layer's frame and speed are "the clip's own
  playback", allowed by rule 5. It runs at UpdateBehavior pre, before the motion is worked out (`fireclip.h:22`).
- Which clip moves the gun's `Slide`: the shot starts the gun object's OWN clip on its layer 0 together with the body's
  24xx (`fireclip.h:7-9`) `[reported]`. `Slide` is a joint of the gun object (`survey-log.txt:91-98`), so it is most
  likely the gun's own clip that moves it, not the body's layer 1 `[hypothesis]`.

### 1.3 The cleanest equivalent

**Step A (the bolt itself, inside the rules as they stand): partmove keeps the part shut while its action is due and
nobody holds it.** The joint writer runs at PrepareRendering post, after the motion, so its write is what is drawn; the
`closed` path (`partmove.cpp:273-277`) already does exactly this for a racked slide. Suggested shape, not applied:

```diff
 // partmove.h
+// 2026-12-22: a pump / bolt gun's part is due (rack.cpp): with no hand on it, it is kept at rest whatever the game's
+// own after-shot motion does to its joint
+void keep_shut(bool on);

 // partmove.cpp
+bool g_keep_shut = false;
+void keep_shut(bool on) { g_keep_shut = on; }
 ...
-    if (!hold && g_closed) {   // 2026-12-22 (rack.h): racked: shut, though the game still draws its empty-gun lock
+    if (!hold && (g_closed || g_keep_shut)) {
         g_p = std::max(0.0f, g_p - dt / SLAM_S);
         g_driving = true;
-        by = "closed";
+        by = g_closed ? "closed" : "kept shut";
 ...
-    if (turning) {
+    if (g.kind->bolt && g_rest_rot_ok) {   // a bolt's turn is written whenever its place is: the game's motion may turn it too
         const float h = BOLT_TURN_DEG * g_turn * 3.14159265f / 360.0f;

 // rack.cpp, pump_frame(), beside the S_BLOCK_FIRE write (and `false` on the early return)
+    partmove::keep_shut(owed);
```

Why it works `[inferred-static]`: `g_p` is forced to 0, so `up` at `:301` is false and the lift no longer follows the
game; `g_driving` is true, so the joint is asked for every frame through `Owner::PartMove`; a hand taking the part still
wins (`hold` is checked first, and `g_p0 = g_driving ? g_p : g_game_p` at `:259` starts the pull from 0). The rotation
line matters: today a driven part with no lift is written with `ask_local_position` only (`:317`), which would leave a
turn the game's clip put on the joint.

Why it might not be enough:
- It hides the joint, not the motion. The motion's sounds (the F2's GRAB_LEVER, PICKUP_I, PICKUP_H, HAND_RELOAD_A,
  `sounds.lua:462`) still play with no bolt moving, and the body layers' arm and finger animation still runs. In the
  old build that was the visible fault ("a second of the game reloading animation"). In rebuild 2 the arms are on the
  controllers, so it may show little; nobody has looked `[hypothesis]`.
- The last round: `rack.cpp:72` sets `owed` only when `loaded > 0` after the shot. If the game still runs the bolt
  after the last shot, that one run is not covered `[inferred-static]`; whether it does is not written anywhere.
- `g_rest_rot` is read once at `look()` (`partmove.cpp:178`). A gun first seen mid-motion would keep a turned "rest"
  `[inferred-static]`; the bind turn would be safer if the engine gives one (not checked).
- Only the F2 was seen doing this today. For the pump guns the same call would also hold the pump joint; the M1897's
  Carrier, Hammer and the W870's LoadingGate joints would still move with the motion `[inferred-static]`.

**Step B (only if A leaves sounds or arm motion): the old cut, moved into `fireclip.cpp`.** About a dozen lines in
`frame()`, idle state only (never while the app holds or slows a shot): gun in hand is `kind->pump || kind->bolt`,
hands are the player's, body layer 1's id is 24xx, `get_Frame >= 8` and `< EndFrame - 0.5` -> `set_Frame(EndFrame)`.
Read these before building it:
- Cut the BODY layer only, as the old build did. The kick follows the gun's own clip frame
  (`kick.cpp:113` -> `fireclip::shot()`), so ending the gun's layer 0 early would end the kick early `[inferred-static]`.
  That also means step B alone may not stop the bolt joint (1.1, last point): A is the part that does.
- The spent case: `eject.cpp:31, 60-62` throws by hand only a case whose game-side `ejectCartridge` call was caught
  first. If the game makes that call from the after-shot motion later than frame 8, a cut would lose the case. The old
  note says the throw comes "at the shot" (`eject.h:3`) `[reported, never proven by eye]`. Check the log's
  "case stays in the gun at the shot" time against the shot before and after.
- Key it on a real shot (fireclip's own `g_shot_now`, or the round count dropping) and not on the 24xx family alone:
  2420 / 2421 / an idle 2422 exist (1.1).
- The old by-sound half (skip the hand-owned sound in the `WwiseWeaponMotionSequence` hook) is a second hook; rebuild 2
  has no sound part yet, so it belongs with that, not here.

## Q2. "the copy has no Magazine joint: no second magazine for the W870 TAC"

### 2.1 Why

- `pool.cpp:623`: for a single-round gun the copy's carried joint is looked up by ONE name, `L"Bullet"`; when it is
  missing, `:625` fails the copy for good with the "no Magazine joint" line `[inferred-static]`.
- The M1897 has that joint; the W870 does not. Gun survey 2026-10-24 (`dev-archive/recon/2026-10-24-gun-survey/`):
  - M1897 `ri3036` (`survey-log.txt:52-63`): root, Body, Reload_Slider, vfx_muzzle, **Bullet**, EmptyBullet, Carrier,
    Hammer, Trigger, Bolt, Bayonet, Cartridge.
  - W870 `ri3021` (`survey-log.txt:151-158`): root, Body, Slide, Trigger, vfx_muzzle, LoadingGate_FK_0,
    **ShotgunCartridge_FK_0**, Cartridge. No `Bullet`. `[reported]`
- The old build knew: `dev-archive/native/src/reload.cpp:113-117` tries `Bullet`, then `ShotgunCartridge_FK_0`;
  `visceral_re8_shell2.lua:34` the same list; "the shotgun has one loose shell joint (W870 `ShotgunCartridge_FK_0`,
  M1897 `Bullet`)" (`modding-notes/2026-11-11-two-shells-and-a-palm-of-rounds.md:14`) `[reported]`. The second name was
  not carried over to rebuild 2.
- The rest of the copy is already right for the W870: `pool.cpp:551` shows mesh part 50 for `ri3021` / `ri3085`
  ("part 50 is the shell alone", `2026-11-11...md:40`, measured flat, n=1) and the Body joint goes 100 m away
  (`pool.cpp:773`) `[inferred-static]` + `[reported]`. A copy made this way took the W870's shell joint in the old build
  ("copy made for gun 3021 (part 50) ... body joint found", `modding-notes/2026-11-15c-...md:8`) `[reported]`.
- **A second place has the same miss:** `shells.cpp:127` finds the gun's own port joint by `L"Bullet"` only. On the
  W870 `g_bullet` is null, so `port_ok` (`:183`) is never true: with only the pool fixed, the shell would show in the
  hand (`:205` sets `g_shell_ok` before the port check) but could never reach the port and go in `[inferred-static]`.

### 2.2 The smallest change (not applied)

```diff
 // gun.h (one list, used twice)
+// a single-round gun's loose shell joint: the M1897's "Bullet", the W870's "ShotgunCartridge_FK_0" (gun survey 2026-10-24)
+inline const wchar_t* const SHELL_JOINTS[] = {L"Bullet", L"ShotgunCartridge_FK_0"};

 // pool.cpp, step_copy()
-    c->mag = jointwriter::joint_by_name(c->transform, round_gun ? L"Bullet" : L"Magazine");   // RE8-207: a shotgun's shell rides "Bullet"
+    if (!round_gun) c->mag = jointwriter::joint_by_name(c->transform, L"Magazine");
+    else for (const wchar_t* n : gun::SHELL_JOINTS) if ((c->mag = jointwriter::joint_by_name(c->transform, n)) != nullptr) break;   // RE8-207
     c->mag2 = jointwriter::joint_by_name(c->transform, L"Magazine_second");
-    if (c->mag == nullptr) { c->stage = Stage::FAILED; LOGW("%s pool: the copy has no Magazine joint: no second magazine for the %s", TAG, g.kind->name); return; }
+    if (c->mag == nullptr) { c->stage = Stage::FAILED; LOGW("%s pool: the copy has no %s joint: no second magazine for the %s", TAG, round_gun ? "shell" : "Magazine", g.kind->name); return; }

 // shells.cpp, find_joints()
-    if (g.generation != g_gun_gen) { g_gun_gen = g.generation; g_bullet = g.transform ? jointwriter::joint_by_name(g.transform, L"Bullet") : nullptr; }
+    if (g.generation != g_gun_gen) {
+        g_gun_gen = g.generation;
+        g_bullet = nullptr;
+        if (g.transform != nullptr) for (const wchar_t* n : gun::SHELL_JOINTS) if ((g_bullet = jointwriter::joint_by_name(g.transform, n)) != nullptr) break;
+    }
```

### 2.3 What is still open after it

- **Is the W870's shell joint at the loading port when at rest?** `shells.cpp` uses the gun's own shell joint as the
  port: its place is where the shell goes (`:183-184, :208-209`), its +z is the way in (`:218`). For the M1897 that
  holds: `Bullet` rests at local 0 -0.015 -0.013 (`modding-notes/2026-10-18-manual-reloads-from-re7.md:138`)
  `[reported]`. For `ShotgunCartridge_FK_0` no rest place is written down anywhere I could find (the survey lists
  names and parents only). If it rests somewhere else, the shell will show but the port will be in the wrong spot;
  `LoadingGate_FK_0` would then be the joint to try for the port `[hypothesis]`. One log line of the found joint's
  name and local place at `find_joints()` settles it on the first run.
- A copy that failed stays failed for that gun object until the scene changes (`copy_for()` returns a FAILED slot,
  `pool.cpp:583`) `[inferred-static]`: test on a fresh start, not on a running game that already logged the failure.
