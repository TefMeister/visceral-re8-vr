# 2026-12-25 reader: RE8-225, the magazine's look follows its rounds: the code, and what differs from the 2026-12-22 note

By the background reader of the 2026-12-25 live session. No game was run, nothing installed, nothing committed.
Adds to `2026-12-22-reader-re8-225-magazine-look-follows-its-rounds.md`; **section 1 corrects it in two places**.
Code: `staging/visceral-re8-vr/reader-2026-12-25/magrounds/` (new files + `magrounds.diff` against `08d35fe`), put in by
`staging/visceral-re8-vr/reader-2026-12-25/apply.py`.

State: `[compile-verified]` a scratch copy of the whole plugin builds and links with this part and the sounds part (RE8-226) in,
on `08d35fe` and on the project's uncommitted source of 20:23. `[verified-numerically]` `magroundstest`: 56 checks, 0 failed; three
deliberate breaks of the rule each fail it. **Never run in the game.**

## 1. What differs from the 2026-12-22 note

1. **CORRECTION: "a fresh pouch magazine is a pool copy, already right" is wrong for a gun with no magazine in it.** There the fresh
   one is drawn with the GUN's own Magazine joint and `g_mag_rounds` is 0 until it is home (`reload.cpp`), so following
   `g_mag_rounds` alone would show every fresh magazine empty. The new `look_rounds()` says "full" for a fresh one. `[inferred-static]`
2. **CORRECTION: DC-008 is only half fixed.** The magazine that came out of the gun keeps its rounds on the floor (seen 2026-12-25). A
   FRESH one that is dropped still lands looking empty: `drop_mag()` hands over `g_mag_rounds`, which is 0 for it. `look_rounds()`
   cures that too. It is the look only; the ammo count is not touched. `[inferred-static]`
3. **Why the old part never held: the game rewrites the parts every frame.**
   - `[measured, kept logs of 2026-11]` b178 with the gun at 0: at all 67 follow-up looks (15 magazines out, four guns) the rounds were
     switched off again, one a second, each at the first frame the old code was allowed to look; up to 36 s on end.
   - `[inferred-static, re8.exe]` `app.WeaponGunCore.execSwitchVanishEmptyPartsDisp` (0x141e74430) is called from the gun's
     `lateUpdate` (0x1406b0a60), its only direct caller. It does nothing unless `IsEnableVanishEmptyPartsDisp` is true and the list is
     not empty; else it switches every listed part off at count <= 0, on otherwise. It is the only function found that reads the flag
     and the list together.
   - So the new part does not fight: it holds that flag false while the look is ours. A field write: no hook, no gate request.
4. **"Never exercised" (the chambered round fired with the magazine in the hand) did happen in November:** seven times, LEMI and M1911,
   0.95 to 203 s after the magazine came out `[measured, kept logs]`.
5. **Every gun's list is known, not only the LEMI's** `[measured, kept logs 2026-11 to 2026-12]`:

   | rounds part | guns |
   | --- | --- |
   | 50 | LEMI, M1911, F2 |
   | 2 | Samurai Edge |
   | none (one look only) | V61, SYG-12, WCX, S.T.A.K.E, USM-AI, Dragoon; W870, M1897, GM 79, Wolfsbane, Handcannon |

   The Mercenaries and Shadows of Rose copies are not in the logs.

## 2. Who writes the mesh parts

- The gun's own: the game while the flag is true, `magrounds.cpp` while it is false. One writer at a time, told apart by the flag.
- The copies (spare, old, on the floor): `pool.cpp`, as now, but it takes the list from `magrounds::parts()`. It must: the gun's flag
  reads false while a magazine is out, and every copy would look empty.
- `gunrounds.cpp`'s own write of these parts never happens in practice: the three guns that open have the list off `[measured]`. It
  can stay; the two never act on the same gun.

## 3. Plug-in points (all in `magrounds.diff`)

| file | what |
| --- | --- |
| `plugin.cpp` | `magrounds::frame();` after `rack::frame()` (it needs reload's and rack's word of this frame); include, comment |
| `reload.cpp`, `reload.h` | `look_rounds()`, `rounds_out()`, one word in `drop_mag()`. **reload.cpp is then exactly 800 lines, the limit** |
| `pool.cpp` | the list from `magrounds::parts()` (-14 +5 lines) |
| `puppet.cpp` | one line for `evp_state.json` (that file was named hands-off: leave it out if it is in the way, nothing depends on it) |
| `CMakeLists.txt`, `build.sh` | the source and the test |

`python apply.py magrounds <rebuild2 folder>` looks only, `--write` does it. Places are found by their text, so it goes in before or after
the sounds part, and beside the uncommitted `breech.cpp` / `gateload.cpp` edits. One place missing = nothing is written.

## 4. What the first run must look at

1. LEMI (or M1911, F2) drawn: "magrounds: the LEMI: 1 mesh part(s) are its magazine's rounds (the first: 50)".
2. **The proof of the lever:** magazine pulled out with rounds in it, the chambered round fired. "its rounds are SHOWN" once and no
   "SOMEBODY switched" line, `magrounds.again` 0 in `evp_state.json` = the game honours the flag. That line with "still false" = the flag
   is not enough; then the way is a hook that skips the game's switch for the gun in hand.
3. Empty gun, fresh magazine from the pouch: brass at its lips on the way in, seated, and until the rack.
4. The gun emptied, its magazine pulled: no brass. Then let it drop: still none on the floor.
5. A FRESH magazine dropped: brass on the floor (DC-008's other half).
6. Seated: "the look is the game's again: rounds shown with N in the gun", no blink.
7. Two magazines: the spare full, the old one by its own rounds.
8. V61, SYG-12, WCX, S.T.A.K.E, USM-AI, Dragoon show no difference: not a fault.

Not known: whether anything else in the game reads that flag `[hypothesis: nothing visible]`; a crash or a load with a magazine out is
harmless, since the flag belongs to that gun object and a new one starts true `[inferred-static]`.
