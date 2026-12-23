# 2026-12-23: yesterday's work checked by the robot (b308), five faults found, four fixed (b309)

Build PC, `/lm`, the OpenXR Simulator with the robot's hands, the church save (`church-lemi`). Tefa's request: "start lm
testing everything you have done so far". Nothing here was worn by Tefa. **b309 is installed.**

## What was checked on b308

All `[verified-live 2026-12-23, simulator]`, n=1 each unless it says otherwise.

| What | Tool | Result |
| --- | --- | --- |
| RE8-222 magazine out and in, all ten magazine guns | `maground.py` | PASS 10 of 10 |
| RE8-222 the dropped magazine on the floor (M1911) | `floorround.py` | PASS by the numbers (its picture showed only a jacket) |
| RE8-223 rack after an empty gun, all nine slide / handle guns (LEMI, M1911, V61, USM-AI, STAKE, Samurai Edge, WCX, Dragoon, SYG-12) | `rackround.py` | PASS 9 of 9 |
| RE8-223 pumps: M1897, W870 | `pumpround.py` | PASS |
| RE8-223 the F2's bolt, left hand and right hand, empty and with rounds | `boltproof.py`, `boltrightround.py [rounds]` | PASS |
| RE8-223 a save loaded while a rack is due (b306's fix) | `rackdue.py`, `restart_save.py` | PASS (10 kept rounds let go) |
| RE8-207 the M1897's shell at the normal hold | `shell_two` (scratch) | FAIL 5.5 cm short; in with the gun 10 cm closer: the arm, not the port (below, F-537) |
| RE8-246 the thumb's flick | `flicklook.py` | SEEN: the biggest bend read is 14.0 degrees, the thumb's last two bones move a few pixels in the picture; which way it reads and whether it is enough is Tefa's to judge |
| RE8-219 / RE8-238 the Spheres tab's spheres in the game | `spherelook.py` | SEEN: a world sphere in its own red, a sphere on the left index finger with its node on a thin line, the picked one white. The body sphere was NOT shown: the test used the name "chest", which is no joint (the names are the game's: `Spine_2`, `L_Thigh`) |

## The faults, and b309

- **F-534 / RE8-247. B on the F2 with 2 rounds left was taken for a shot** (the count goes 2 to 1), so the bolt was due.
  Cause: `rack.cpp`'s watch takes any one-less change as a shot. Fix: `rack::ours(change)`, called by `reload.cpp` in the same
  gate ask that takes the rounds out. b309: 2 to 1 by B, nothing due `[verified-live, n=1]` (`bnotashot.py`).
- **F-535 / RE8-248. From the fourth gun on, the spare and the floor magazine were not made** ("no room for one more second
  magazine"): 6 slots, two per gun since b296, never freed. Fix: 44 slots (the whole gun table needs 41; one is made only when
  its gun is held), and after a load the same gun takes its old copies over (`Copy::kind`). b309: copies made for the 4th to
  6th gun, no refusal in the run; after a load the LEMI took both over and its magazine is DRAWN on the floor (picture
  `pictures-2026-12-23/b309-lemi-magazine-on-the-floor-after-a-load.png`) `[verified-live, n=1]`.
  Giving slots back was NOT chosen: the pool never destroys a finished object, and a second `set_Material` crashed the game
  on 2026-10-30.
- **F-536 / RE8-249. A load kept the rounds and missing magazines of before it** (the LEMI came back without its magazine and
  the next one held 3 free rounds). Fix: `reload.cpp` lets both go when the player object is new, as `rack.cpp` does since
  b306. b309: "4 kept round(s) and 2 missing magazine(s) of the old one are let go", the LEMI back with its magazine in
  `[verified-live, n=1]`. Known price: the prologue swaps the player object about 3 s after story event c10e300_00
  `[measured, n=4 runs]`; rounds dropped just before that and not yet reloaded are lost there `[inferred-static]`.
- **F-537 / RE8-250. A held shell or magazine stayed behind when the arm stretched** (past the arm's own 0.549 m). Cause:
  `shells::pose` and `reload::pose` read the hand before `armstretch::pose` moves it. Fix: `armstretch::shift(left, hand)` says
  how far this frame's stretch will move the hand (the same target, the same ease); both add it. The stretched hand is
  shoulder + k * (hand - shoulder), because every bone from the elbow down grows by the same k and no turn changes.
  `heldfar.py`, reach 0.46 to 0.93 m, the thing's distance from the hand:

  | | b308 | b309 |
  | --- | --- | --- |
  | M1911 magazine | 9.9 to 34.6 cm | 12.3 cm throughout |
  | M1897 shell | 13.3 to 36.3 cm | 13.2 to 13.3 cm |
  | M1897 shell while the hand moves out and back (36 samples) | not measured | 13.2 to 13.3 cm |

  **It was also why the M1897's shell stopped short**: at the normal hold it now goes in, loaded 0, 1, 2
  `[verified-live, n=2]`.
- **NOT FIXED: the kept rounds are one pot for all guns** (`g_kept`, reload.cpp). The M1911 dropped 7, the LEMI dropped 9; the
  LEMI's next magazine took 10 and the SYG-12's took the other 6: pistol rounds became shotgun shells
  `[verified-live 2026-12-23, n=1, b308 run 2, 13:06 to 13:12]`. The approved shape B of RE8-223 (rounds wait in the carried
  ammo of their own kind) is the place to fix it, for dropped rounds too.

Also run on b309, all PASS: `pumpround.py` M1897 and W870, `boltrightround.py` with and without rounds, `maground.py` STAKE and V61,
`floorround.py` LEMI twice. No new kind of exception; about 7 at each load, at the instant the player is swapped (older than b308).
NOT re-run on b309: the other eight guns' magazine round and the nine racks.

## Not established

- Nothing was worn. The flick's look, the bolt's feel, the pump's feel and the zones stay Tefa's.
- The LEMI's magazine while its save screen or the pause menu is open: a B tap there drops the magazine behind the menu
  `[verified-live, n=3 taps]`. Harmless so far, not on the fault list; a "menu open" signal would stop it.
- fireclip took a shotgun reload clip (14) for a firing clip once.

## Tools

New: `rackdue.py`, `restart_save.py` (the last save again from play, about 15 s), `heldfar.py`, `flicklook.py`, `spherelook.py`,
`bnotashot.py`. Changed: `pumpround.py` counts the mod's own "a shot:" lines and lets an empty shotgun load itself first;
`rackround.py <gun> empty` shoots the gun empty first; `floorround.py` takes its picture from beside the magazine with the
free camera. **A tool that says FAIL on a gun with rounds in it is not a finding:** three of the first FAILs were that.

## My own mistakes

- One A too many while loading opened the typewriter's save screen, and three checks ran behind it (KNOWN.md already warned).
  They were repeated with it closed. No save was written.
- I took "B Close" on that screen for the right B and called it a fault. It is the gamepad's B: the LEFT controller's X here,
  as the note of 2026-12-22h already says.
