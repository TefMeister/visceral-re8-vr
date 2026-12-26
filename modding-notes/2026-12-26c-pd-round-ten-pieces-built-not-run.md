# 2026-12-26c: a /pd round on rebuild 2: ten pieces built and self-tested, none run

Build PC, 2026-12-26 18:30 to 19:0x, /pd, Fable. Asked by Tefa: "start PD work on everything that is queued up for the
village. do things in a logical order ... only pd work you can do now, then tests you can run yourself, then leave the vr
tests i can do for last"; and mid-session: "before running the game, please ask me".

**The game was not launched. Nothing here has been run in the game.** Installed in the game folder: still b318, untouched.
Everything below is in `dev-archive/rebuild2/`, built by `tools/build.sh` (all self-tests pass), DLL sha256 `9c53bf4b...ea5`
at commit `df95981`. Not installed, no build number taken yet.

## 1. What was built, in the order of the saved prompt

| ID | what | files | how well known |
| --- | --- | --- | --- |
| RE8-338 (F-691) | the hand wall gives way beside a grip zone of the gun in hand | `wall.cpp`, `wallmath.h` (`zone_yield`), `leftgrip.cpp` (`zone_gap`) | `[compile-verified 2026-12-26]`, the sums `[verified-numerically 2026-12-26]` (walltest) |
| RE8-339 (F-693) | the app's fly keeps the head for the holster spots only once in play, and lets it go at a load | `holsters.cpp`, `holstermath.h` (`HeldHead`) | `[compile-verified]`, rule `[verified-numerically]` (holstertest, 10 lines) |
| RE8-270 a, b | `second_items.txt`: right hip knife, right shoulder pipe bomb, left shoulder mine; with the second thing in hand a short press swaps for the spot's gun, the long one puts it away | `holsters.cpp` `means()`, `holstermath.h` `means_of`, `data/second_items.txt` | `[compile-verified]`, rule `[verified-numerically]` |
| RE8-275 | a quick slot holding the knife, a mine or a bomb counts as empty: the short grip is always a gun (the soft way; the game's slot is left alone) | `holsters.cpp` `slot_item()` | `[compile-verified]` |
| RE8-220 | `quickcross.cpp` / `.h` out of the build (kept in `archive/`); `crosshide.cpp` keeps the game's own cross hidden | `crosshide.cpp`, `plugin.cpp`, `CMakeLists.txt` | `[compile-verified]`; `[hypothesis]` that `set_Visible(false)` on the cross's layout panel holds against the game's own update |
| RE8-296 | one pouch grab takes two shells, both pushed in by themselves, LG held or not | `shellrules.h`, `shells.cpp`, `pool.cpp` (copy "which 2", COPIES 48), `handpose.cpp` ("two shells in hand"), `tools/sim/shelltest.py two` | `[compile-verified]`, rule `[verified-numerically]` (shellruletest, 722 checks) |
| RE8-293 | a magazine let go of leaves with the hand's swing and lands where it flies; the rounds banked as before | `throwmath.h`, `floormag.cpp` (`throw_speed`), `reload.cpp`, `reloadparts.h` (FALL_S 0.8 -> 1.6) | `[compile-verified]`, sums `[verified-numerically]` (magthrowtest) |
| RE8-286 | a long gun's magazine is let go by the LEFT TRIGGER with the left hand on it (LG held); B only on pistols. No glow (Tefa: "no faint glow") | `magrelease.h`, `reload.cpp` | `[compile-verified]`, rule `[verified-numerically]` (gripruletest) |
| RE8-227 | hand smoothing, guns only, never melee: the right hand; the plugin decides, a script filters and swaps praydog's two hand offsets around each solve and puts them back | `smoothgate.cpp`, `smoothmath.h`, `lua/visceral_re8_smooth.lua`, `lua/re8_vr.lua` (our entry, marked), bridge slot 68 | `[compile-verified]`; filter and offset swap `[verified-numerically]` (tools/smoothtest.lua, 12 checks) |
| RE8-295 | a pistol with the left hand on it keeps a quarter of its smoothing ("turned down by 75%") | `smoothmath.h` | rule `[verified-numerically]` |
| RE8-230 | handgun accuracy from the hold and the player's speed, Tefa's nine numbers; magazine handguns only | `accuracy.cpp`, `accuracymath.h` | `[compile-verified]`, sums `[verified-numerically]` (accuracytest, 421 checks); the lever itself `[reported]` from b178 and the scope project |

Each has its own switch in off.txt: `wallyield`, `heldplay`, `swappress`, `gunsonly`, `crosshide`, `twoshells`, `magthrow`,
`ltrelease`, `handsmooth`, `accuracy`. Off = as it was before this round.

## 2. F-691: the design, and what the wall's own record showed

`[measured 2026-12-26, the wall's own records of five runs, no new run]` With a gun out the pushes were mostly the pair
"right hand against the LEFT FOREARM" (4,800 to 32,500 pictures a run, up to 9.5 cm) and some "left hand against the right
forearm" (up to 8.3 cm). wall.txt as Tefa left it: hand ball 6 cm, forearm tube 6 cm: a reach of 12 cm round the right
wrist and forearm, which covers the magazine's bottom and the M1911's zones.

The design: the wall keeps all of its push while the left palm, AS THE CONTROLLER HOLDS IT (the drawn palm of the last
picture less that picture's push), is 4 cm or more outside the nearest fitted zone it could take; none from 1 cm in; a
straight line between, so the drawn hand slides onto the real one and never jumps. Both hands' shares are scaled. Nothing is
remembered. The wall's record has a new last column `yield`, and the log says every 30 s in how many pictures it gave way.

**Not established:** that the three stalls are cured. The measure is the robot's: `zoneround.py lemi` and `m1911` and
`gripround.py` with the wall ON. If a zone still stalls with `yield` at 0 in the record, the pusher is not the hand wall but
the solid shapes (`solids`) or the finger wall, and the derivation here is wrong, not a number in need of tuning.

## 3. What is NOT done, and why

- **RE8-268** (the left hand's return after a shotgun's own reload): measure first: needs the game (`reloadarm.py`).
- **RE8-341** (two-handed holds for the other pistols by numbers): `placer.py` works on the running game.
- **RE8-293's landing sound**: the game plays a sound on an object's own sound box; the lying copy has none. To be looked
  for with the game running.
- **RE8-270 c** (the map page flashing before the journal): not touched ("cure it only if that is cheap").
- **reload.cpp stands at exactly 800 lines**, the scan's limit. Two of this round's changes had to be written without
  adding a line. Its split is the next thing before any more reload work (board row).
- The ports RE8-228, 229, 232, 233, 235, 236 and the rest of the idea rows: not started. Tefa's rule of 2026-12-18: build,
  then test, in small batches. Ten untested pieces is already a large batch.

## 4. Traps for the robot run

- **Long guns' magazines no longer come out by B** (RE8-286). Any robot script that taps B on a rifle now fails by design:
  check `reloadsuite.sh` and the rifle rounds before reading a failure as a fault; `ltrelease` in off.txt restores B.
- **The gun hand is now smoothed** whenever a gun is out and the app's puppet is off: a robot measurement of the RIGHT
  hand's place lags by about 75 ms. For a run that measures it, put `handsmooth` in off.txt.
- **FALL_S is 1.6 s**: with the floor not known a dropped magazine is drawn falling twice as long before the state goes on.
- **A slot holding the knife is empty now** (RE8-275): a script that draws the knife by a short grip at the left shoulder
  must use the long grip or its card.
- **The bridge array grew to 69 slots**: the script and the DLL must be installed together (install.sh does).
- off.txt is read once at the game's start.

## 5. The robot checks, one line each

1. F-691: `zoneround.py lemi`, `zoneround.py m1911`, `gripround.py`, the hand wall ON; the wall's record shows `yield` under 1.
2. F-693: the app's FLY left on, the game closed and started: the holster spots and the pouch answer; the log line
   "the head the spots and the pouch hang from is kept where it is now (the player is in play)".
3. RE8-270 / 275: knife in hand at the right hip: short grip = the hip's gun, long = away; a short grip at a spot whose slot
   holds the knife = nothing, with its log line.
4. RE8-220: the game's own cross never shows; the log's "crosshide" lines.
5. RE8-296: `shelltest.py two all` (control, back, both, lgoff, away) from a fresh start; then the edge counts.
6. RE8-293: a magazine thrown by the robot's left hand lands away from the feet (`floormag.at` against the hand's place,
   `floormag.throw_v`); held still and let go, it falls straight.
7. RE8-286: a rifle: B does nothing; the left hand on the magazine + LG + LT: out. A pistol: B as before.
8. RE8-227 / 295: the log's pair "the gun hand is smoothed, strength 4" with a gun and "RAW (no gun in hand ...)" with the
   knife and with bare hands; the script's 10 s proof line; the aim the same with smoothing on and off after it settles.
9. RE8-230: per hold and movement, three shots: "this bullet x deg off the aim" inside the cone, 0.00 at 100 %.
10. `reloadsuite.sh short` still 15 of 15 (after the RE8-286 check of its scripts).
