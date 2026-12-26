# 2026-12-22 reader: RE8-230, handgun accuracy from how it is held and how fast the player moves, as the old build (b114-b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/accuracy.cpp` (169 lines), `accuracy.h`, `reload.cpp:1124-1130` (`left_at_gun()`),
`settings.h:328-335`. Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. Tefa's rule

2026-11-11 (`accuracy.h:3-5`): "one handed running is 30%, walking is 50%, standing still is 75%, extra mag in hand,
running is 40%, walking is 65%, standing still is 85%, both hands on the gun - LG docked on the mag, running is 50%,
walking 80%, standing still 100%"; earlier the same day: "gripping the gun with an empty hand has 100% no bullet spread
accuracy".

| hold \ movement | running | walking | standing still |
| --- | --- | --- | --- |
| one hand | 30 | 50 | 75 |
| the left hand on the gun with a magazine in it | 40 | 65 | 85 |
| both hands on the gun | 50 | 80 | 100 |

(`ACC_PCT[3][3]`, `settings.h:329`.)

## 1. The lever (game side)

From the scope project (re-village-scope-vr dossier 9bk / 9bl, proven there on the sniper rifle) `[reported]`: the
game scatters a bullet's ROTATION before it builds the bullet. Two methods of `app.WeaponGunCore`, called one after
the other on the same thread for each bullet:

- `createBullet`: `argv[1]` = the gun, `argv[2]` = a `via.Ray`; its origin is a padded vec3 and **the direction sits at
  +16 bytes** ("scope dossier, 18 of 18 shots", `accuracy.cpp:79`).
- `createBulletImple`: `argv[1]` = the gun, **`argv[3]` = a pointer to the bullet's rotation (a quaternion), already
  scattered by the game**. Writing through that pointer in a PRE hook changes the bullet.

Both found by plain name (`find_method("createBullet")`, `:120-121`): if either has overloads, the first is taken
`[inferred-static; the note of 2026-12-19 warns of exactly this for reload()]`.

## 2. What the old code did, step by step

**Every frame** (`frame()`, UpdateBehavior pre, after `reload::frame()`; `:128-166`):
1. **Speed:** the player transform's `get_Position`, level distance (x and z only) since last frame over the time
   between; ignored when the time step is not within 0.001 to 0.25 s (reset to 0 at 0.25 s or more); a value of
   `ACC_SPEED_MAX_MPS` 12 or more is "a teleport (a load, a cutscene cut), not a speed" and is not taken; smoothed by
   `k = min(1, dt / ACC_SPEED_SMOOTH_S 0.20)`.
2. **Movement class:** `>= ACC_RUN_MPS 2.60` running; `>= ACC_WALK_MPS 0.30` walking; else still. The game's own
   speeds, read live from `app.PlayerMovement` on 2026-11-11: walking 1.66 m/s, running 3.43; hurt 1.40 / 2.30, "so a
   hurt run counts as walking" (`settings.h:332`) `[reported, measured]`.
3. **Which gun:** the table's `Reload::MAG` and `Shape::PISTOL` only (magazine handguns: M1911, LEMI, V61, S.T.A.K.E,
   Samurai Edge, USM-AI and their copies). Revolvers and every long gun keep the game's own scatter.
4. **Hold:** `at_gun = reload::left_at_gun()` (`reload.cpp:1124-1130`): the hand is docked on the magazine, OR (a gun we
   handle and LG held and (the game's own two-handed grip flag, bridge `S_GRIPPING_WEAPON`, OR the left controller
   within `ACC_AT_GUN_M` 0.12 m of the well zone's centre)). Then: not at the gun = ONE; at the gun with a magazine in
   the left hand = MAG; else BOTH. "A magazine merely carried, away from the gun, is one hand (my reading of 'gripping
   the gun with mag already in hand')" (`modding-notes/2026-11-11b-two-magazines-in-the-hand.md:71-73`) `[reported]`.
5. A log line when hold or movement changes (at most one per 0.5 s). The answers go into atomics for the hooks:
   hold, move, speed, the gun's core and weapon pointers, and `on` = a handgun, the bridge live, a gun present.

**Every bullet** (the two pre-hooks, `:75-113`):
6. `pre_create_bullet`: only for our gun (`argv[1]` equals the stored core or weapon pointer). Reads the ray's
   direction through a guarded read (structured exception handling: "a wrong guess about an argument must cost a
   skipped shot, never the game"), accepts a length of 0.5 to 1.5, normalises, keeps it in a thread-local with the
   `this` pointer.
7. `pre_create_bullet_imple`: only if the thread-local ray is set for the same `this`. Reads the game's rotation
   (must be unit length within 2 %). The CLEAN aim = the shortest turn taking +Z onto the ray's direction:
   `normalise({-d.y, d.x, 0, 1 + d.z})` ("the engine's own clean bullet rotation ... matched on every shot"); refused
   when `1 + d.z < 1e-4` (aiming straight along -Z).
8. `cone = (1 - percent / 100) * ACC_CONE_DEG 5.0`; a point picked evenly inside the cone: `theta = cone *
   sqrt(rnd)`, `phi = rnd * 2 pi`; the offset turn `{cos(phi) sin(theta/2), sin(phi) sin(theta/2), 0, cos(theta/2)}`
   about an axis across the bullet's own forward; the bullet's rotation = clean * offset, written back through
   `argv[3]`. **The game's own scatter is thrown away for these guns**: 100 % is dead straight, aimed or not.
9. Each of the first 40 shots (then every 25th) is logged: hold, movement, speed, percent, the cone, this bullet's
   angle off the aim, and the angle the game's own rotation had.

Numbers with no file: all of the above are constants in `settings.h`; `ACC_CONE_DEG 5.0` is marked "a first guess, not
felt yet".

## 3. What was seen, and what never was

`tools/sim/accuracy_test.py`, simulator + VR Bench, 2026-11-11 (`2026-11-11b...md:77-83`) `[reported, n=3 shots each]`:
one hand still 75 %: bullets 0.89-1.10 degrees off (cone 1.25); LG on the magazine 100 %: 0.00 degrees three of three,
where the game's own would have been 1.34-3.39; a spare docked 85 %: 0.26-0.64 of 0.75; walking 50 %: 2.45 of 2.50
(n=1). The LEMI's own scatter in VR on those shots: 1.06 to 3.39 degrees.
**Never:** a running shot; any other handgun; how 5 degrees FEELS; **never worn** (2026-11-19 check: "accuracy by hold:
magazine handguns only, the headset measurement still to shoot").

One side effect on record: the old robot tool counted shots by the "accuracy: shot" log line, which a revolver does
not write (`modding-notes/2026-11-23c-...md:12`).

## 4. What rebuild 2 already has

- **The speed, already worked out once per picture:** `ready::pace()` (`ready.h:23-28`): `speed_mps` (level, metres a
  second, a jump over `PACE_JUMP_M` counted as 0), `dt`, `ok`; used by `leanfix.cpp` and the recorders
  `[inferred-static]`. It is per picture (PrepareRendering post), not smoothed over 0.2 s: the port adds the smoothing.
- **The gun and its kind:** `gun::now().kind` with `reload == Reload::MAG` and `shape == Shape::PISTOL`
  (`gun.cpp:22-33`), `gun::now().core` (the `app.WeaponGunCore` the hooks compare `argv[1]` with).
- **The hold, better known than in b178:** `leftgrip::docked()` (which part of the gun the left hand is on:
  `Part::NONE` or a zone), `leftgrip::grip_held()`; `reload::state_code()` (`reload.h:62-63`: 2 = the magazine in the
  hand, +10 a spare, +20 the old one in the palm); bridge slot 60 `S_LEFT_ON_GUN`.
- **Hooks in the house style:** `eject.cpp` (a pre-hook comparing `argv[1]` with an atomic gun pointer, exactly the
  `ours()` test); rule 8 (`doorsounds.h:23-25`): a hook only reads its own argument, compares with values prepared on
  the main thread, counts. The old two hooks already had that shape, with one exception: they WRITE through `argv[3]`
  and LOG from inside the hook.
- **A shot is already noticed** for the kick (`fireclip::shot()`, `kick.cpp`) and for the rack (`rack.cpp` counts the
  rounds): a place to hang the per-shot log line outside the hook.

## 5. What rebuild 2 lacks, and what must change shape

1. **The two hooks and the cone:** nothing calls or hooks `createBullet` / `createBulletImple` in rebuild 2
   `[inferred-static]`. Written fresh as a part (e.g. `accuracy.cpp`, switch `accuracy`), hooks placed once from its
   frame step like `eject.cpp:38-45`.
2. **Rule 8 against the old hook:** the write through `argv[3]` is the feature itself and has to stay in the hook; it
   is a write to the call's own argument, not a game call, which is how `reload.cpp`'s hook already treats its return
   value. The LOG LINE must leave the hook: the hook stores "shot n: percent, angle, the game's angle" in a small
   atomic record and the frame step prints it. The random number generator is shared state touched from the hook: keep
   it thread-local or seed a per-hook one.
3. **The hold's three classes on rebuild 2's states** (my mapping, to check with Tefa's words in section 0):
   - BOTH = the left hand docked on the gun's magazine or a grip zone with LG held (`leftgrip::docked() != NONE`),
     nothing in it;
   - MAG = the same with a spare magazine in that hand (state code +10) or the old one in the palm (+20);
   - ONE = everything else, including a magazine carried away from the gun.
   b178's third test, "LG held within 12 cm of the well", was a stand-in for a dock that did not exist yet; rebuild 2
   has zones on every gun, so it can go `[my reading]`. Open for Tefa: does a left hand on the SLIDE (racking) count as
   "both hands"? b178 said yes only through the game's grip flag.
4. **While the right hand works a bolt / the gun is carried by the left hand** (boltright, today): handguns only, so
   not affected; say so in the part's header.
5. **Guns:** b178 covered magazine handguns only. The board row says "handgun accuracy", so the revolvers (Wolfsbane,
   Handcannon: `R::ROUND`, `S::PISTOL`) are a question for Tefa, not a given.
6. **A tuning file:** the nine percentages, the cone, the two speed limits and the smoothing in a data-folder file read
   every 2 s like the others (e.g. `accuracy.txt`), since "5 degrees" was never felt.
7. **The app's fly switch / puppet:** with the robot holding the gun the hold is whatever the robot's left hand does;
   the robot proof needs the three holds staged on purpose.

## 6. Proof on the robot (the old test's own format)

Per hold and movement class, 3 or more shots, reading the per-shot log line: every bullet's angle must be inside the
cone for that class, 0.00 at 100 %, and the line must show the game's own angle next to it (that it is different is the
proof the write took). The old tool is `dev-archive/native/tools/sim/accuracy_test.py`. A running shot was never
staged: the robot's stick held forward with the run button, a full magazine first.
