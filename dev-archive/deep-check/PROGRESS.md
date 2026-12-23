# Deep check: progress

`/dc` reads this mod's own code area by area, with no game running, and writes what is wrong into `FINDINGS.md`.
A file whose code has not changed since the commit named here is skipped next time; one that has changed gets only
`git diff <that commit> -- <file>` read.

Paths are under `dev-archive/rebuild2/native/src/` unless they begin with `lua/` (`dev-archive/rebuild2/lua/`).
Only rebuild 2 is read; the old build (`dev-archive/native/`) is not checked, only looked up.

## The areas (by what the player would notice)

| Area | Lines | State | Read at | Findings |
| --- | --- | --- | --- | --- |
| Guns, reload, the left hand on the gun | 6,593 | **read 2026-12-23** | `2f6fea0` (b309) | DC-001 to DC-011 |
| Hands and fingers, posing, tablets | 4,761 | not read: **the next run** | | |
| Doors | 1,024 | not read | | |
| Body and walking | 782 + Lua | not read | | |
| Cutscenes and carrying Rose | 537 | not read | | |
| The bridge, the menus, our edits in praydog's script | 1,033 + our edits | in part, as callers | `2f6fea0` | |
| Recorders and the game bridge | about 1,000 | not read | | |

## The machine's pass, 2026-12-23 (at `2f6fea0`)

- A clean build of a copy in a scratch folder with the compiler's deep analysis on: built; 49 warning lines. In the area read:
  one real kind, `rack.cpp` 121, and it cannot happen. Leads for the other areas: `doorsounds.cpp` 86 (entry 10 of a table of
  0 to 9), `gamevalues.cpp` 126 (a text that may lack its end mark), "wrong operator" at `fingers.cpp` 64, `fingerwall.cpp` 391,
  `handpose.cpp` 232, `carryarms.cpp` 76, `sleephands.cpp` 50; `carryarms.cpp` 180 (a comparison that is always the same);
  `fingerwall.cpp` 454 and 455 (a name hidden by another); the shared `gamebridge/bridge.c` 111, 141, 440, 448, 450, 455, 497
  (the same file as Silent Hill 2's, same leads there).
- The mod's own tests: maths, wall, fingers and the ease test all passed; the lean replay builds (it needs a recording to run).
- Scripts: all 25 Lua files pass the syntax check.
- File sizes: none over 800 lines (`reload.cpp` stands at 799).

## Guns, reload, the left hand on the gun: the files

Read whole, 2026-12-23, at `2f6fea0` (each `.h` with its `.cpp`):

`ammo` `armstretch` `base` `bbutton` `boltright` `eject` `floormag` `gate` `gun` `haptics` `holsters` `jointwriter`
`leftgrip` `magtune` `nodock` `partmove` `pool` `poolmake` `quickcross` `rack` `ready` `reload` `reloadparts.h` `shells` `trigger`

## Read as callers of this area (findings were not hunted in them)

Whole: `bridge` `switches` `paths.h` `plugin.cpp` `poolshow.h`. In part: `gunpick.cpp` (the drawing and putting away),
`lua/visceral_re8_bridge.lua` (lines 60 to 175), `lua/re8_vr.lua` (only the lines that use our numbers).

## The other areas' files (for the split)

- **Hands and fingers, posing, tablets:** `tablets` `poolshow` `gunpick` `fireclip` `puppet` `handpose` `fingers` `fingerwall`
  `fingermath.h` `fingersettings` `wall` `wallmath.h` `solids` `gunshapes` `approach` `kick`
- **Doors:** `doors` `doorsounds`
- **Body and walking:** `bodyturn` `bodyposer` `spinestill` `leanfix` `leanmath.h` `leanrec`; `lua/visceral_re8_origin.lua`
  `lua/visceral_re8_ease.lua` `lua/visceral_re8_legs_probe.lua` `lua/visceral_re8_aim.lua`
- **Cutscenes and carrying Rose:** `gamearms` `carryarms` `sleephands`
- **The bridge, the menus:** `lua/visceral_re8_bridge.lua`, our edits in `lua/re8_vr.lua` (against praydog's own)
- **Recorders and the game bridge:** `rec` `begone` `gamevalues` `gamebridge/` `json_mini.h`; `lua/visceral_re8_carry_rec.lua`

## What reading could not judge

How a reload feels and is timed, whether a hand looks right on a part, whether a buzz is pleasant, the real cost in time per
picture, and anything the game does by itself after our call.
