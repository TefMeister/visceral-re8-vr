# 2026-12-22 reader: RE8-225, "the magazine's look follows its rounds", as the old build (b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/` (`magdisp.cpp` 134 lines, `magdisp.h`, `reload_pose.cpp`, `reload_throw.cpp`,
`settings.h`) and `dev-archive/native/lua/visceral_re8_magthrow.lua`. Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. What it is for

Tefa, 2026-10-31 (quoted in `magdisp.h:1-3`): "we need to change the mag that goes in full from the pouch when the gun
is empty, also the mag in hand changes to the empty model when that one last round is fired. the empty mag model should
only be the one that comes out of the gun when all but one ammo is depleted."

The fault behind it: the magazine in the left hand was the GUN's own mesh (its `Magazine` joint moved to the hand), and
the game draws a magazine's rounds from the GUN's round count. So a fresh pouch magazine held next to an empty gun
looked empty, and a pulled-out magazine turned empty the moment the chambered round was fired
(`modding-notes/2026-11-05b-the-magazine-looks-as-full-as-its-own-rounds.md:17-19`) `[reported]`.

## 1. How Village draws a magazine's rounds

All on the gun's `app.WeaponGunCore` (old `player::now().gun`; rebuild 2 `gun::now().core`) and the gun object's
`via.render.Mesh`. Read from the saved type list, then confirmed live on the LEMI on the simulator
(`2026-11-05b...md:7-16`; `engine-research/ENGINE-DOSSIER.md:91-96`) `[reported, measured 2026-11-05, n=1 gun]`:

| what | name | the LEMI's value |
| --- | --- | --- |
| the mesh parts that vanish when the magazine is empty (the rounds) | field `switchVanishEmptyPartsDisp` (a List of part numbers; `get_Count`, `get_Item`) | one part: **50** |
| whether that list is in use | field `IsEnableVanishEmptyPartsDisp` (bool) | on |
| the game's own switch | method `execSwitchVanishEmptyPartsDisp()`, run by the game from the GUN's count | 2 or 1 loaded: part 50 on; 0 loaded: off |
| the magazine itself as a mesh part | field `NormalMagazinePartsNo`, or `NormalMagazinePartsNoCustomized` when `get_customizeMagazine()` is true (old `reload_pose.cpp:144-150`) | **1** (stays on at 0 loaded) |
| a second magazine part | field `SecondMagazinePartsNo` / `...Customized`, flags `IsSecondVanishEmpty`, `IsSecondVanishNoEmpty` | **11**; its flag says "vanishes when empty" but the game kept it ON at 0 loaded, so the flag is not this switch: left to the game |
| one mesh part on / off, and read back | `via.render.Mesh.setPartsEnable(part, bool)` (the 2-parameter overload), `getPartsEnable(part)` | - |

Only the LEMI was run. "Every gun's list and second part are logged once per gun ...: a gun with no such parts gets
nothing written" (`2026-11-05b...md:45-46`) `[reported]`; no other gun's list is written down anywhere I found.

## 2. What the old code did, step by step (`magdisp.cpp`)

Called as `magdisp::point()` at THREE points of the frame: LateUpdateBehavior post, PrepareRendering post and
BeginRendering pre, "after reload's joint writes" (`magdisp.h:16`). `MAGDISP_ON = true` (`settings.h:543`).

1. **No gun: forget everything** (`:95`). **A new gun object: read its facts once** (`read_facts()`, `:38-60`): the
   vanish list (at most 64 entries), `IsEnableVanishEmptyPartsDisp`, the second part by `get_customizeMagazine`, the two
   second-part flags; one log line; and the first 8 vanish parts written to bridge slots for the thrown copy (`-1` =
   none). A gun with neither a vanish list nor a flagged second part is left alone (`any()`, `:27`, `:97`).
2. **Every point:** the gun's mesh is found (`gun_mesh()`, `:62-65`: the gun transform's GameObject -> `via.render.Mesh`)
   and whether the gun shows its second part NOW is published for the thrown copy (`:102-103`: the part number, +1000
   when shown).
3. **`rounds = reload::mag_rounds_out()`** (`reload_pose.cpp:423-432`): -1 while the magazine is seated; else the OUT
   magazine's own count:
   - the one pulled from this gun: what it left with (`g_mag_rounds`);
   - a fresh one from the pouch (in the hand or going in, not "the same magazine"): as full as the carried rounds allow:
     `min(capacity, carried + the dropped one's rounds)`; with infinite ammo, the capacity.
4. **Seated (`rounds < 0`)** (`:105-118`): if our look was on, `execSwitchVanishEmptyPartsDisp()` is called ONCE so the
   parts match the gun again, with a log line "magazine back in: the game's own look again". Otherwise nothing is
   written; the game's own pattern is only logged when the gun's count changes among 0, 1, 2 (learning).
5. **Out (`rounds >= 0`)** (`:119-131`): `want = rounds > 0`. Every point, every vanish part is written on (full) or off
   (empty) with `setPartsEnable` (`write_look()`, `:84-86`). Two looks only: full or empty, never "half".
6. **The fight with the game** (`:125-130`): the game's own switch may run between our points (a shot with the magazine
   in the hand, count 0): when we want "full" and the first vanish part reads off, a log line (at most one a second)
   "the game switched the rounds off: written on again", and the write of step 5 puts it back. On the simulator a
   pouch magazine beside an empty LEMI was switched off by the game three times and written on again each time
   (`2026-11-05b...md:35-36`) `[reported, n=1]`.
7. **The thrown / dropped copy** (the old Lua copy, `visceral_re8_magthrow.lua:233-245`): it shows the magazine part,
   the second part when the gun shows it, and the vanish parts only when its rounds > 0. The rounds come over the
   bridge at the hand-over (`reload_throw.cpp:79-81`: `rounds_look` or `mag_rounds_out()`).

Numbers: `VANISH_SLOTS = 8` (bridge slots), the list capped at 64, the "fight" line once a second, bridge slots
203-212 (`S_ROUNDS` 203, `S_SECOND` 204, `S_VANISH` 205..212; `magthrow.lua:26`). No timings, no tuning file.

## 3. What was seen, and what never was

Simulator, `tools/sim/magdisp_test.py`, 2026-11-05 (`2026-11-05b...md:31-43`) `[reported, n=1 each]`:
- LEMI fired empty, right B: "magazine out with 0 round(s): shown EMPTY"; the copy "(empty look)".
- A fresh pouch magazine with the gun at 0: "out with 12 round(s): shown FULL".
- Seated: "back in: the game's own look again (rounds 1)".
- Right B with 12 in: "drop with 11 rounds in it", "shown FULL"; the copy "(rounds parts on)".
- **Never exercised:** the chambered shot with the magazine in the hand (the very case Tefa named). **Never seen in a
  picture** (the hand sat low in the simulator's view). **Never worn**: the note ends `GATE: VR USER`.
- b067's first build had a fault fixed in b068 (the note's heading says so; it does not say what).

## 4. What rebuild 2 already has

- **Every COPY already follows its own rounds.** `pool.cpp:538-580` `set_look(Copy&, rounds)` is the old `mag2.lua` /
  `magthrow.lua` look, native: the magazine part (`NormalMagazinePartsNo[Customized]`), the second part when the gun
  shows it, the vanish list on only when `rounds > 0`; with a log line "the second magazine looks loaded / empty". It
  is given the rounds by the caller: the spare in the hand `pool::mag_copy(s.p, s.q, cap)` (`reload.cpp:760`), the old
  magazine in the palm `g_extra_rounds` (`:763`), the falling one `g_extra_fall_rounds` (`:769`), the ones lying on the
  floor `k.rounds` (`floormag.cpp:130`) `[inferred-static]`. So old step 7 is done, and for more magazines than b178 had.
- **The rounds of the gun's own magazine while it is out:** `reload.cpp:44` `g_mag_rounds` ("the rounds in the
  magazine that is out (when it is the gun's own)"), `:39` `g_same`, set in `take_rounds_out()` (`:256-262`, which also
  takes the rack's kept rounds with it). This is old `mag_rounds_out()`'s first half `[inferred-static]`.
- **The gun's facts:** `gun::now().core`, `gun::now().custom_mag` (`gun.h:38-39`: "b178 magdisp.cpp"), the gun's mesh
  (`pool.cpp:560` reads the gun mesh's `getPartsEnable`).
- **Where the gun's own magazine is drawn while out:** `reload.cpp:673-678` (PrepareRendering post, through the joint
  writer): the gun's own `Magazine` joint (and `Magazine_second`) asked to a world place, i.e. the magazine in the
  hand is still the gun's own mesh, exactly the case old `magdisp` was written for `[inferred-static]`.

## 5. What rebuild 2 lacks (this is the port)

1. **The gun's OWN magazine, out of the gun, still looks as full as the GUN's count says.** Nothing in rebuild 2
   writes the gun mesh's vanish parts (`setPartsEnable` is called only on copies, `pool.cpp:552, 577`)
   `[inferred-static]`. So with the magazine pulled out by hand (states "in the hand", "released", "falling" while it
   is the gun's own joint), the two faults of section 0 are back for that magazine: it empties when the chambered round
   is fired, and it shows the gun's look, not `g_mag_rounds`.
2. **The game's switch running in between** (old step 6) and **`execSwitchVanishEmptyPartsDisp()` once at the seat**
   (old step 4).
3. **A case b178 did not have, new with b292's rack rule** `[inferred-static]`: while a rack is due the game's record
   says 0 (`rack.cpp:40`), so the game's own switch hides the rounds of a SEATED magazine that in fact holds the kept
   rounds. On a gun whose slide is held back that is the moment the top of the magazine can be seen through the open
   port `[hypothesis: whether part 50 shows there was never looked at]`. The port's rule would be: seated and
   `rack::due()` -> full look, written after the game.

## 6. Shape of the port, to rebuild 2's rules (a suggestion)

- A small new part (e.g. `maglook.cpp` / `.h`, switch `maglook`), or a function inside `reload.cpp` next to `:673`
  (reload.cpp's size should be checked first; pool.cpp is at 800 lines and is not the place).
- **One point, not three:** PrepareRendering post only (plugin.cpp's "nothing of ours runs at BeginRendering", rule 1),
  after `reload::pose()`. Whether one point is enough against the game's own switch is the open question: old step 6
  exists because the game switches at its own moment; if the game's switch runs after PrepareRendering post, one
  frame of "empty" would show. The old log line ("the game switched the rounds off: written on again") is the
  measuring tool: keep it, and count how often it fires per shot with the magazine out.
- **What it needs from `reload`:** one reader, the old `mag_rounds_out()`: -1 seated, else `g_mag_rounds` for the gun's
  own magazine. (A fresh pouch magazine is a pool copy in rebuild 2, already right.) Plus `rack::due()` for 5.3.
- **Mesh-part writes are not joint writes and not requests:** they are neither the joint writer's (rule 1-3) nor the
  gate's (rule 5) by the letter. `pool.cpp` already writes parts on its copies outside both. Writing the GUN's own
  mesh parts is new for rebuild 2: say so in the design line and keep it to this one part `[my reading of the rules]`.
- **Proof on the robot:** the old test's five lines (section 3) as log lines, plus the one never run: magazine out by
  hand with rounds in it, fire the chambered round, read "written on again" and take the 360 view picture of the
  magazine in the hand (the vanish part is the visible proof: part 50 on the LEMI).
- **Per gun:** log each gun's list once (the old line), then put the lists in the note: only the LEMI's (50, second 11,
  magazine 1) is known.
