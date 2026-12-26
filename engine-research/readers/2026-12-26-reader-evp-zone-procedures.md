# Robot test procedures, gun by gun and zone by zone, and the installed build checked by hash

2026-12-26, the session's reader. Read only: nothing launched, nothing changed in the game folder, no build, no commit.
Read in full this time: `leftgrip.cpp`, `partmove.cpp`, `rack.cpp`, `reload.cpp` + `reloadparts.h`, `shells.cpp`, `breech.cpp`,
`breechmath.h`, `gateload.cpp`, `boltright.cpp` (all under `~/github-backups/visceral-re8-vr/dev-archive/rebuild2/native/src/`), and the
robot scripts in `rebuild2/tools/sim/`. `fireclip.cpp` was not needed for any zone and was left at its header.
Tags: **[read in source]** = the code or script says so (nothing here was seen running); **[inferred]** = my conclusion from several places.
Supersedes one line of `2026-12-26-reader-evp-link-map.md`: the Handcannon PZ has NO "well" row (see gap G8).

---

## 0. THE GAPS FIRST

### 0a. Gun x zone pairs no script tests

| # | Gap | Tag |
|---|---|---|
| G1 | **"The zone wakes at its edge" is tested by nothing, for any gun.** Every script steers the hand to within half (or 0.7) of the radius of the middle and only then presses LG. A sweep from outside that reads `zones_state.json` `hand_cm` against `r_cm` has to be written. `rb.py seek <key>` is the nearest thing (it walks the left controller until `hand_cm` is under a stop value) but gives no verdict. | read in source |
| G2 | **`slide-left` (all six pistols): no script docks on it or racks from it.** `pullproof.py slide-left` pulls on whatever gun is in hand and prints numbers, with no PASS line and no round counted. | read in source |
| G3 | **`mag-hc` (the big magazine): nothing.** No script fits a custom magazine, so the row is never live. | read in source |
| G4 | **The magazine taken out and put back by the robot's OWN hand** exists for the LEMI only (`playround.py trip`) and, as a spare, for the M1911 (`spareround.py`). `maground.py` covers all ten magazine guns but with the APP's hand placed by a pose, not a hand that comes into the zone. | read in source |
| G5 | **`grip` (front grip) on WCX, Dragoon, SYG-12: nothing.** Only the F2's is taken (`boltrightround.py`), the M1897's and W870's as the pump, the GM 79's in `breechround.py`. | read in source |
| G6 | **The shell port: `shelltest.py` only**, one shell, the gun must already be in hand, no PASS line (it prints the counts). W870 and M1897 are not told apart by it. The port is not a zone: nothing reports "awake", only `shells.port_d`. | read in source |
| G7 | **`reloadsuite.sh` runs `boltrightround` without `rounds`**: the F2's bolt is only looked at empty there. The rack and the shot with the right hand need `python boltrightround.py - rounds`; the left hand on the bolt is `python pumpround.py f2`. | read in source |
| G8 | **Handcannon PZ: no place to "put a round in" as a zone.** Its rounds go in at the DRUM (`part`) with LT; `breech::well()` answers only for the GM 79 and the Wolfsbane. So gun x zone for the Handcannon is one row. | read in source |
| G9 | **Wolfsbane: the drum's own zone taken by LG with the cover SHUT is tested by nothing** (the script goes straight to B, LG, carry). | read in source |
| G10 | **Rocket Pistol (3115): no zones, no test, not in any script's gun list.** Knife and throwables: none by design. | read in source |
| G11 | **Every script needs the EVP app CLOSED** (the keeper `evp.py run` and the app both write evp.json; the scripts' `gun:` and `rounds:` commands are overwritten by the app's file). So none of them can run as a test "through the app" as they stand. | read in source |
| G12 | **The scripts' ammo-pouch point is fixed** at room (-0.20, 1.08, -0.02) = the OLD pouch (20 left, 62 down, 2 ahead, 15 cm). The installed `reload.txt` says `7 8 -35 -66 2 20`: middle at (-0.35, 1.04, -0.02), 20 cm big. The robot's point is 15.5 cm from that middle: still inside, by 4.5 cm. Any Holsters-tab test that moves or shrinks the pouch breaks every reload script until it is put back. | read in source + inferred |
| G13 | **Rounds of a magazine gun are not in the state file.** `shells.loaded / carried` are -1 unless a pump shotgun is in hand; `breech.loaded / carried` exist only for the three breech guns. For the ten magazine guns the counts come from the log lines (below), from `rack.kept`, or from the live connector (`potround.py count` does it through the probe). | read in source |
| G14 | **Gun collision shapes exist for two guns only** in the installed `gunshapes.json`: LEMI (47) and M1897 (33). On the other 13 the fingers have nothing to stop or close on (`wrap.on` stays false). | read in source (installed file) |
| G15 | **A robot's first LG on a part with no kept hold WRITES a hold into `gripdata-learned.txt`; its first dock under a magazine writes `reload-learned.txt`.** Every script keeps both files and puts them back at exit (`maground.keep_learned / put_learned_back`); a new test must do the same, and the running game still remembers the robot's hold until it closes. | read in source |

### 0b. Part B, what differs unexpectedly

**Nothing differs.** Every file of the build `RE8-270\v0.1.0-b311 - b317 ...` that should be installed is installed byte for byte (details in section 5).
Three things worth knowing all the same:
- `wall.txt` and `holsters.txt` are in the game folder but NOT in the build's snapshot: a fresh install from that snapshot would run on the built-in numbers. Installed `wall.txt` is `1 6.0 6.0 7.0 1`: **the hand wall's grey spheres are switched ON**; installed `fingerwall.txt` ends in `1`: **the pink finger shapes are ON too**. Both will be in every picture until switched off.
- The repo's own `rebuild2/data/` folder is NOT what is installed: `reload.txt`, `fingerwall.txt`, `breech.txt`, `gunshapes.json`, `tablets.txt` differ there (the repo's are newer or older by a few lines). The build snapshot is the truth for the install, not `data/`.
- `walkrec\` in the game folder holds 344 recorder files, 4.9 GB (239 walk, 105 wall), and `fingertrace.csv` is 14 MB. Housekeeping, not a fault.

---

## 1. THE RULES EVERY ZONE SHARES

### 1a. How a zone wakes (`leftgrip.cpp:386-449`, `:327-339`) [read in source]

- **The hand's point** = the PALM as drawn: half way from the left wrist to the middle finger's knuckle (the finger wall's palm tube). Only when the finger wall has no arms (or `fingerwall` is in off.txt) is it the controller's point. The app's own hand (HAND ON) is measured at its controller point. **`lhand_w` in evp_state.json is the WRIST joint, not this point**: it sits a few cm from what the zone goes by.
- **The zone** = a middle (`anchor + the gun's turn x offset`) and a radius `r`; stretched: a line of `len` through the middle along the gun's x, y or z, and the distance is to that line.
- **Inside** = distance <= r. **Which zone** = of the fitted zones the hand is inside, the one whose middle (or line) is NEAREST. `mag` and `mag-hc` do not count while the magazine is out of the gun.
- **Anchors:** `part` and `slide-left` = the part's joint as it will be drawn (Slide, else Handle, else Lever; pump guns: Slide or Reload_Slider; breech guns: Cylinder / the barrel's top); `mag`, `mag-hc` = the Magazine joint; `grip` = the kept hold's place in the gun hand's frame when there is one, else the pump's joint (pump guns), else 40 % of the way from the part's joint to the muzzle (long guns); `well` = the magazine's seat (magazine guns), the chamber end (GM 79), the cover's joint + 3 cm back (Wolfsbane).
- **Where to read it:**
  - `zones_state.json` (4 x a second): `"zones":[{"key":"slide","on":true,"r_cm":12.0,"hand_cm":7.3}, ...]`. `hand_cm` is the very distance the rule uses (-1 = not known); inside = `hand_cm <= r_cm`. **Its keys are the file's names: `slide`, not `part`**; `"on"` means fitted; `"spot"` is the docked part's number. `python rb.py zone slide` prints one.
  - `evp_state.json`: `zones[]` = `{id ("part" ...), w[3] (middle, world), r, fitted}`, no hand distance. `lspot` turns to `ready at slide` / `ready at slide from the left` / `ready at magazine` / `ready at front grip` the frame the hand is in a zone and holds nothing; log line `handpose: left hand at 'ready at slide' (LEMI)`. That is the cleanest "it woke" signal.
  - `near.row / near.depth` (0 at the edge .. 1 in the middle) only where the gun has a `near-<row>` move in tracks.json (installed: the LEMI's `near-part` alone).
  - Picture: the zone's solid sphere swaps to its see-through twin while the hand is inside (`leftgrip.cpp:553`), when the sphere is shown at all.
- **The well is different:** it wakes for the MAGAZINE in the hand, not the hand: `mag_w` against the well's middle, inside r, and only after that magazine has once been more than r + 3 cm away (`reload.cpp:537-539, 608-613`). `zones_state` `well.hand_cm` is that distance while a magazine is in hand. GM 79: the round's place at the fingertips (`breech.fingers_w`) against the chamber end. Wolfsbane: the RIGHT controller against the cover.

### 1b. The dock and the let-go (`leftgrip.cpp:560-604`, `:485-489`, `:516`, `:535`) [read in source]

- **Docks:** LG PRESSED (its edge) with the hand in a zone, nothing docked yet, no round or case in the hand. Automatic (no fresh press, LG already held) only in four cases: a spare magazine brought into `mag` (`reload.cpp:577-580`); Handcannon rounds brought to the drum (`breech.cpp:266`); the Wolfsbane's carry (`gateload.cpp:352-356`); the app's HAND ON.
- **Proof:** `dock` in evp_state (0 none, 1 grip, 2 slide = "part", 3 slide-left, 4 mag, 5 mag-hc); `zones_state.spot` the same number; `lspot` = `slide` / `slide from the left` / `magazine` / `front grip`; log `leftgrip: LG took the <part> of the <gun> (the kept hold | NEW: the hand as it came, kept; glides on over 0.10 s)` and up to 16 lines `leftgrip: glide ... of the way`.
- **Lets go:** LG up (`leftgrip: the left hand let go of the <part> (LG let go)`); the gun changed; no gun / hands not the player's; the magazine left the gun while docked on it; right B with the hand under the magazine (`B: the magazine comes out onto the hand`: the hand then rides the magazine, `dock` 0, `mag` 1).

---

## 2. THE RECIPES (referred to from the gun tables)

Buttons are the robot's (`puppet.py set lg=1`, `puppet.py tap b 0.12`, `puppet.py glide left x,y,z seconds`). Directions are the GUN's own axes: +x its left, +y up, +z to the muzzle. All [read in source].

**R-RACK (slide / charging handle, left hand).** Needs a rack DUE to prove a round: a magazine seated into a gun with 0 rounds in it.
1. Before: `rack.due` true, `rack.kept` = N > 0, `part.game_p` near 1 on a gun that locks open.
2. Hand into `part`, LG (dock 2), then LT held: log `partmove: the hand's pull is live (LT on the docked part), from P % pulled`; `part.by` = "hand".
3. Move the controller along -z (back, toward the shooter): 4.5 cm is the whole travel; `part.p` must reach >= 0.85 (the scripts step 3 cm at a time until 0.95). Log `rack: the <gun>'s part is pulled (P %): let go and it is racked`.
4. LT up, LG up. Log `rack: the <gun> is RACKED: N round(s) in, it fires again (a of b from the carried ammo, c held here)`. After: `rack.due` false, `part.p` < 0.05, RT fires (`rack: ... a shot` only on pump / bolt guns; on a pistol `kick: the shot is over (the gun went X cm back ...)`).
- With no rack due the same moves pull the part and let it run home; nothing is counted.

**R-RACKL (pistols, from the left).** The same with the hand in `slide-left` (dock 3); the move is `rack-left`. No script.

**R-PUMP (pump guns; the F2's bolt by the left hand).** Shells in the gun.
1. RT: a shot; log `rack: the <gun>: a shot: its pump is due (n round(s) in it; no shot until it is worked)`; `rack.pump` true. RT again: no shot.
2. Hand into the row that has the move (`partmoves[0].row`: `grip` on the pump guns, `part` on the F2), LG (dock 1 or 2), LT, controller 8 cm along -z (F2: 4.5 cm; the bolt lifts first, `part.turn` 1) until `part.p` >= 0.85: log `rack: the <gun>'s pump is back (P %): forward again and it is worked` and, with a case in it, `the spent case is thrown now`.
3. Forward again until `part.p` <= 0.30 (or let go): log `rack: the <gun> is PUMPED` (F2: `BOLTED`) `: it fires again`; `rack.pump` false.
4. RT: a shot. Counts: `shells.loaded` goes down by one per shot.

**R-BOLTR (F2, the right hand).** Left hand on `grip` with LG (dock 1) + LT; then RG pressed: log `boltright: RG with LG + LT on the front of the F2 Rifle: the rifle is carried by the left hand ...`; `boltright.phase` "on", `k` 1. Right controller 9 cm back: `part.p` >= 0.85, `part.turn` 1, `part.by` "hand". Forward: `part.p` <= 0.1. RG up: `phase` "off", the gun within 3 cm of where it began.

**R-MAG-OUT (magazine guns).** Hand into `mag`, LG (dock 4). Right B TAPPED (under 0.25 s; `tap b 0.12`): `mag` 0 -> 1, log `reload: <id> magazine: seated -> released, on the hand (B with the hand docked under it)` and `reload: the magazine leaves with N round(s), M stays in the chamber (carried K)`. Move the controller more than 8 cm (reload.txt's 2nd number) from where it was at B, any way (the scripts go down, -y): `mag` 2, log `... -> in the left hand (pulled out)`. LG up before 8 cm: back in. LG up after: it drops (`mag` 3, then 4 after 0.8 s; `floormag.n` 1).
- Nobody docked + B tap: it drops at once (`B with no hand under it: it drops`).

**R-MAG-IN.** A magazine in the hand (`mag` 2; LG held all the way): take it more than well r + 3 cm from the well's middle, then bring `mag_w` inside r: `mag` 5 for 0.25 s, then 0; log `... -> going in (at the well: it goes in)`, `... -> seated (it is home)` and `reload: a kept | fresh magazine is in: N round(s) now (a of its own or kept, b from the carried, c was in the chamber, capacity d)`, or, into an empty gun, `reload: a fresh magazine is in an EMPTY gun: N round(s) wait for the rack ...` + `rack.due` true. (A gun whose `mag-insert` track has a finish mark goes 6 -> 7 -> 0 instead; the installed tracks.json has no finish mark on any gun.)
- A FRESH magazine: LG pressed with the left CONTROLLER inside the pouch and the gun's magazine out (`mag` 4): `mag` 2, log `LG at the pouch: a fresh magazine in the left hand`. With the magazine still IN: a SPARE (`mag` 10), log `LG at the pouch: a SPARE magazine in the left hand`; brought into `mag` it docks by itself (dock 4), B, pulled 8 cm: the spare goes in by itself, the old one stays in the palm (`mag` 20+).

**R-SHELL (pump shotguns).** Shells carried, room in the gun, nothing docked.
1. Before: `shells.loaded` L, `shells.carried` C, `shells.in` I.
2. Left controller inside the pouch, LG pressed (or already held coming in): `shells.st` 1; log `shells: a shell is in the left hand (loaded L of cap, carried C)`.
3. Bring the SHELL's middle within 5 cm (shells.txt 7th number) of the port: `shells.port_d` < 0.05; `st` 2; log `shells: the shell is at the port (X cm): it slides in`.
4. 0.45 s later: log `shells: the shell is in: one round added (loaded L+1, carried C-1)`; `shells.in` I+1.
- LG up before the port: `shells: LG let go: the shell goes back to the pouch`. The first shell into an EMPTY gun makes the pump due (R-PUMP step 2 before it fires).

**R-DRUM (Handcannon PZ).** Rounds carried (`rounds:12`).
1. Hand into `part` (the drum), LG (dock 2). LT held: log `breech: LT on the drum: drag it 5 cm out to the left`. Left controller 5 cm (script: 7) to the gun's LEFT, measured against the right controller: `breech.open` true, `k` > 0.95; log `breech: the drum is OPEN (loaded a, b spent case(s), c empty)`.
2. **Muzzle up 30 degrees or more with the drum open:** log `breech: muzzle up: n spent case(s) fall out`; `breech.cases` 0, `emptied` > 0. **Without this step the pouch gives nothing**: the hand takes `min(emptied, carried)`, and a gun that was given empty counts every chamber as holding a spent case.
3. LT up, LG up. Left controller into the pouch, LG: `breech.hand` "rounds", `rounds` = min(emptied, carried), `in_palm` = rounds - 1.
4. LG still held, hand back into `part`: docks by itself (dock 2). Each LT tap: log `breech: a round is in (loaded n of cap, carried m, k left in the hand)`; `breech.loaded` +1.
5. LT with none left in the hand: `breech: LT with no round in the hand: the drum is SHUT`; `open` false, `k` < 0.02. (Or a flick of the gun hand right or up with the left hand off the drum.) No shot while open.

**R-BARREL (GM 79).** Grenades carried.
1. Right B tap: `breech.latch` true; log `breech: the latch is OPEN`.
2. Hand into `grip` (front grip) or `part` (the barrel's top), LG (dock 1 or 2), LT, left controller 2 cm (script: 3) DOWN in the room (it is measured as how far the left hand is under the gun hand): log `breech: LG + LT on the barrel's front grip (0 % open)`, `a nudge down: the barrel goes the rest by itself`, `the barrel is OPEN (loaded a, b case in it)`; `open` true, `k` > 0.99. LT up, LG up.
3. Pouch, LG: `breech.hand` "live"; log `LG at the pouch: a grenade in the left hand (a spent case | nothing in the barrel, n carried)`.
4. Bring the round at the fingertips (`breech.fingers_w`) inside the `well` (7 cm unless zones.json says): the animation takes over, LG or not: log `the grenade is at the chamber (X cm): the spent case comes out, it goes in`, then `a round is in`; `loaded` 1; with a case swapped out `hand` "case" until LG is let go (`the spent case is thrown away`).
5. LG at the chamber with an empty hand and a spent case in it: the case comes out. LG + LT there with a live one in: `LG + LT at the chamber: the live round comes out`, `loaded` 0, `hand` "live".
6. Shut: LG + LT on `grip` or `part`, 2 cm UP: `the barrel is SHUT`, and the latch shuts itself (`latch` false). No shot while the latch is open or the barrel off its seat.

**R-GATE (Wolfsbane).** Rounds carried.
1. Right B tap: `breech.open` true (`"kind":"gate"`); log `gateload: right B: the cover is OPEN (loaded a of b, c spent case(s)): LG anywhere takes the gun in the left hand`.
2. LG pressed anywhere: `phase` "held"; the gun must not jump (under 2 cm).
3. RIGHT controller into the pouch, RG pressed: `rounds` = min(room, carried); log `RG at the pouch: n round(s) in the right hand`.
4. RG still held, right controller inside the `well` (the cover, 10 cm): `docked` true; log `the right hand is at the cover (X cm): RT puts one in`.
5. Each RT tap: log `RT: a round is in (loaded n, carried m, k left in the hand)`, then `the left hand turns the drum one chamber (t turn(s))`; `loaded` +1, `turns` +1. A tap during the turn is kept and done right after.
6. The last one in: `phase` "return" -> "handover" -> "off", `open` false, the gun within 3 cm of where it began. RG up early: the rounds go back. LG up: the gun goes back to the right hand, the cover stays open. B: shuts.

---

## 3. GUN BY GUN

Numbers are the INSTALLED zones.json's (the gun's own over "default"; "default" does not count for the three breech guns). "Item" = the id for `gun:<item>`.
Common preconditions for every row: Village in play on the pretend headset (`robot_boot_slot.sh church-lemi`), `python puppet.py run` going, `python evp.py run` going, **the app closed**, the hands the player's (no cutscene, no menu).
A gun put in hand by `gun:<item>` comes EMPTY, with a box of two magazines' worth of its rounds in the case (only when the case held less): `gunpick.cpp:101-130` and the scripts' own notes [read in source]. More rounds: the test command `rounds:<n>` (n <= 200) gives n carried rounds of the gun in hand's kind; log `puppet: rounds: n of kind k asked for: given; carried a -> b`.

### LEMI, weapon 3046, item 97158149 (the church save's gun: it comes WITH rounds)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (slide, right) | Slide joint + (-29, -1, -48) mm, r 12 cm | LG; kept hold in gripdata.txt | R-RACK | `python rackround.py LEMI empty` -> `PASS (kept N, the part shut after the rack: True)` | "empty" fires it dry first (up to 24 pulls, until `part.game_p` > 0.6) |
| `slide-left` | Slide joint + (25, 31, -58) mm, r 7 cm; overlaps `part`: the nearer middle wins | LG; kept hold | R-RACKL | **none** (`python pullproof.py slide-left 5 5` prints the pull, no verdict) | rack due for a real proof |
| `mag` | Magazine joint + (-68, -39, -21) mm, r 4.6 cm (small) | LG; kept hold in the installed gripdata-learned.txt | R-MAG-OUT, R-MAG-IN | `python maground.py LEMI` -> `LEMI     PASS  dock 4, out [...], back [...], end 0` then `1 of 1 pass` (the app's hand); the robot's own hand: `python playround.py trip` | magazine seated |
| `mag-hc` | starts from `mag`'s numbers; live only with the custom magazine fitted | LG | as `mag` | **none** | the custom magazine fitted (no route in any script) |
| `well` | the magazine's seat + (-1, 0, 0) mm, r 16 cm ("default"'s size) | none (no hand docks here) | R-MAG-IN | inside `rackround.py`, `spareround.py LEMI`, `guideproof.py` | a magazine in the hand |

Also for this gun only: `python handtuneproof.py` (free, near, hold, mag, show), `python keyproof.py`, `python guideproof.py`, `python potround.py swap`.

### M1911 3040 (item 2735256250), V61 Custom 3047 (1157345091), S.T.A.K.E 3050 (3875003266), Samurai Edge 3122 (949611560), USM-AI 3124 (3132227914)

One table: the five have the SAME numbers in zones.json, copied one to the next (that alone makes "misplaced" likely on some of them: worth a picture each, `python zonelook.py <folder> look M1911 V61 STAKE Samurai USM-AI`). None has a kept hold: the first LG on each part learns one.

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` | Slide joint + (-43, 74, -48) mm, r 12 cm | LG; no kept hold: "NEW: the hand as it came, kept" | R-RACK | `python rackround.py M1911` (V61, USM-AI, STAKE, Samurai) -> `PASS (kept N, ...)` | given by the script: empty, so the rack is due after its magazine |
| `slide-left` | Slide joint + (76, 81, -75) mm, r 10.9 cm | LG | R-RACKL | **none** | |
| `mag` | Magazine joint + (66, -88, -10) mm, r 10.9 cm | LG | R-MAG-OUT, R-MAG-IN | `python maground.py M1911 V61 USM-AI STAKE Samurai` -> one `PASS` line a gun, `5 of 5 pass` (the app's hand). Own hand: `python spareround.py M1911` -> `PASS` (the spare swap); the others **none** | magazine seated (`spareround` exits if the gun came without one) |
| `mag-hc` | from `mag` | LG | as `mag` | **none** | custom magazine fitted |
| `well` | seat + (-1, -125, -25) mm, r 9 cm (the bottom of the grip) | none | R-MAG-IN | inside `rackround.py <gun>` | a magazine in the hand |

### F2 Rifle, weapon 3042, item 4186049118 (bolt action)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (the bolt) | the bolt's joint + (-40, -35, -5) mm, r 7 cm | LG | R-PUMP with the bolt (after EVERY shot), R-RACK after a magazine into an empty gun | `python pumpround.py f2` -> `PASS (shots 1, 1, 2; pumped True)` (left hand); `python boltproof.py [folder]` (the app's hand; its own note says the robot's own hand lands in the magazine's zone on this gun) | rounds in the gun |
| the bolt by the RIGHT hand | no zone: armed by dock 1 on `grip` + LT, then RG | - | R-BOLTR | `python boltrightround.py` (looks only) -> last line `PASS`; `python boltrightround.py - rounds` (rack, shot, refused, bolted, shot) -> `(kept N, racked True, strokes True True, shots 1 1 2, bolted True)` then `PASS` | left hand on the front grip |
| `mag` | Magazine joint + (0, -30, 0) mm, r 6 cm | LG | R-MAG-OUT, R-MAG-IN | `python maground.py F2` -> `F2       PASS ...` | |
| `mag-hc` | from `mag` | LG | as `mag` | **none** | |
| `well` | seat + (0, -30, 0) mm, r 8 cm (same middle as `mag`: the magazine must go 11 cm away before it is taken again) | none | R-MAG-IN | inside `boltrightround.py - rounds` and `boltproof.py` | |
| `grip` (front) | no kept hold: 40 % of the way from the bolt's joint to the muzzle, + (0, -25, 0) mm, r 10 cm | LG; learned at the first grab | the two-handed hold only; the base for R-BOLTR | inside `boltrightround.py` ("the left hand at the front: dock 1") | |

### WCX 3049 (item 3003110346), Dragoon 3125 (2146816802), SYG-12 3048 (241847407)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (charging handle; WCX "Handle", Dragoon "Lever", SYG-12 "Slide") | the joint + "default"'s (-2, -1, 2) mm, r 8 cm | LG | R-RACK | `python rackround.py WCX` (Dragoon, SYG-12; the suite's short form: `rackround SYG-12 empty`) -> `PASS (kept N, ...)` | empty gun + magazine |
| `mag` | Magazine joint + WCX (0, -30, 0) r 7; Dragoon (0, -50, 20) r 7; SYG-12 (0, -80, 0) r 9 cm | LG | R-MAG-OUT, R-MAG-IN | `python maground.py WCX Dragoon SYG-12` -> a `PASS` line each | |
| `mag-hc` | from `mag` | LG | as `mag` | **none** | |
| `well` | seat + (-1, 0, 0) mm; WCX and Dragoon r 16 cm ("default"), SYG-12 r 9 cm | none | R-MAG-IN | inside `rackround.py` | |
| `grip` (front) | no hold: 40 % toward the muzzle + WCX (0, -30, 0), Dragoon (17, -35, 0), SYG-12 (0, -35, 0) mm, r 10 cm | LG | the two-handed hold only | **none** | |

### W870 TAC 3021 (item 738899953) and M1897 3036 (item 2838037082), pump shotguns

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `grip` (the pump; the ONLY row) | W870: the pump's joint ("Slide"), no offset, built-in r 10 cm (its tuned "pump" row in zones.json is read by nothing). M1897: ON its kept hold from the installed gripdata-learned.txt (45 cm from the gun hand's target), r 10 cm | LG; W870 learns a hold at the first grab | R-PUMP | `python pumpround.py W870` / `M1897` -> `PASS (shots 1, 1, 2; pumped True)` (or `0, 0, 1` when the pump was already due); `python caseround.py W870` / `M1897` -> `PASS` (the spent case at the pump, four cases) | shells in it: given empty, the script pulls RT once and the game's own reload fills it (the game's reload is NOT skipped for shotguns) |
| the shell port (not a zone) | the shell's middle within 5 cm of the `Bullet` joint (M1897) or `LoadingGate_FK_0` (W870): `shells.port_d` | none: the shell slides in by itself; the hand rides it | R-SHELL | `python shelltest.py run [picture prefix]` -> no PASS line; good = `sliding in: True` and `after: state 0, loaded L+1 carried C-1, taken 1 in 1` | the shotgun already in hand, shells carried, room in the tube, `python evp.py set puppet=0` |

No `part`, `mag` or `well` row on these two.

### GM 79, weapon 3023, item 2576167331 (break-open)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (the barrel's top) | the barrel's joint ("Carrier") as drawn + (0, 69, 58) mm (breech.txt), built-in r 10 cm; nothing in zones.json | LG; no kept hold | R-BARREL steps 2 and 6 | `python breechround.py gm79 [folder]` -> `PASS gm79: 14 of 14 pass` | latch open first (right B) |
| `grip` (front grip) | on its kept hold (gripdata.txt), swinging with the barrel; r 10 cm | LG | R-BARREL steps 2 and 6 | the same script | |
| `well` (the chamber end) | the joint `vfx_muzzle2` on the barrel as drawn, r 7 cm; the round at the fingertips (`breech.fingers_w`, about 14 cm past the palm) is what is measured; `breech.well_d` | none: the animation takes it | R-BARREL steps 4 and 5 | the same script | barrel hanging open; `rounds:12` (the script sends it) |
| the latch (not a zone) | - | - | right B tap | the same script ("right B: the latch") | barrel shut |

### M1851 Wolfsbane, weapon 3008, item 331140406 (loading cover)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (the drum) | the Cylinder joint, built-in r 8 cm | LG with the cover shut: a plain hold (learned). With the cover OPEN, LG anywhere: the left hand carries the gun and is put on the drum by itself | carrying the gun for R-GATE; the drum turns by itself | `python breechround.py wolfsbane [folder]` -> `PASS wolfsbane: 10 of 10 pass` (9 when only one or two rounds were taken). The shut-cover dock: **none** | |
| `well` (the cover) | the Lid joint + 3 cm back, r 10 cm; measured from the RIGHT controller (`breech.well_d`); its sphere only while the cover is open | the RIGHT hand, RG held with rounds in it | R-GATE steps 4 and 5 | the same script | cover open, left hand has the gun, `rounds:12` |
| the cover (not a zone) | - | - | right B tap opens / shuts | the same script | |

### Handcannon PZ, weapon 3116, item 634755339 (swing-out drum)

| Zone | Wakes | Dock | Function | Script and its PASS line | Preconditions |
|---|---|---|---|---|---|
| `part` (the drum; the ONLY row) | the Cylinder joint, built-in r 8 cm | LG; with rounds in the hand and LG held it docks by itself | R-DRUM: open, cases out, rounds in one per LT, shut | `python breechround.py handcannon [folder]` -> `PASS handcannon: 10 of 10 pass` | `rounds:12` (the script sends it); step 2 of R-DRUM (muzzle up) before the pouch |

### The rest

| Gun | Rows | Test |
|---|---|---|
| Rocket Pistol 3115 | none (not handled: the game's own reload stays) | none |
| Knife 3022, throwables 3044, 3051, 3095, 3096, 3149, 3058, 3132, 3118, 3131 | none | holsters and throws: `python playround.py holsters`, `bomb <item>`, `bombhip <item>` |
| Mercenaries / Shadows of Rose copies (3081, 3082, 3083, 3130, 3135, 3087, 3129, 3086, 3085, 3084, 3147) | as their main-game twin, but zones.json has rows only for 3087, 3129, 3086 | none; not in any script's list |

---

## 4. THE SCRIPTS, WHAT EACH NEEDS AND SAYS

All in `~/github-backups/visceral-re8-vr/dev-archive/rebuild2/tools/sim/`. All read and write the REAL game folder by a fixed path (`evp.py:27`). All [read in source].

| Script | Command | Good ending | Notes |
|---|---|---|---|
| reloadsuite.sh | `bash reloadsuite.sh [out file] [short]` | one line a test in the out file, last line `DONE`; `STOPPED: Village is gone before: ...` when the game died | full: spareround M1911, caseround M1897 + W870, rackround LEMI empty + 8 guns, pumpround M1897 + W870, boltrightround (no rounds), breechround x 3, maground (all), potround. About 14 minutes |
| rackround.py | `python rackround.py [name] [empty]` | `PASS (kept N, the part shut after the rack: True)` | names: LEMI M1911 V61 USM-AI STAKE Samurai F2 WCX Dragoon SYG-12. Does B-drop, pouch, well, rack, one shot |
| pumpround.py | `python pumpround.py [M1897\|W870\|f2]` | `PASS (shots a, b, c; pumped True)` | a shot = the log line `: a shot: its ` |
| caseround.py | `python caseround.py [M1897\|W870]` | `PASS` (else `FAIL: <which of the four>`) | swaps to the LEMI and back in the middle |
| boltrightround.py | `python boltrightround.py [folder\|-] [rounds]` | `PASS` | F2 only |
| boltproof.py | `python boltproof.py [folder]` | its own PASS line | F2, the app's hand on the bolt |
| maground.py | `python maground.py [names]` | `<gun> PASS dock 4, out [...], back [...], end 0`; `n of m pass` | the app's hand by `pose`; all ten magazine guns |
| spareround.py | `python spareround.py [name]` | `PASS` (states 10, 2, 0) | |
| shelltest.py | `python shelltest.py run [prefix]` | `after: state 0, loaded +1 carried -1, taken 1 in 1` | no verdict line |
| breechround.py | `python breechround.py handcannon\|gm79\|wolfsbane [folder]` | `PASS <name>: n of n pass`, exit code 0 | sends `gun:` and `rounds:12` itself |
| pullproof.py | `python pullproof.py [part\|slide-left\|grip] [cm] [steps]` | numbers only | the gun in hand |
| playround.py | `python playround.py holsters\|trip\|bhold\|tabletpick\|size\|spheres\|menus\|bomb\|bombhip\|menubutton` | `ok` / `FAIL` a line | `spheres` = a world sphere and a chest sphere made, the left hand pushed out (`solids.push_mm` > 5) |
| gunsurvey.py | `python gunsurvey.py [names]` | one line a gun: joint, rows with a move, zones, how far the joint went | all 15 guns; needs the probe in; no verdict |
| zonelook.py | `python zonelook.py <folder> [tag] [names]` | pictures, each zone as a 2.5 cm marker, and each zone's middle in the gun's frame (mm) | needs `spheres.txt`; puts zones.json back |
| zoneset.py | `python zoneset.py <number> where` / `<number> <zone> x=.. r=..` | prints | writes zones.json: never with the app open |
| rb.py | `python rb.py zone <key>` / `seek <key> [cm]` | `hand_cm` / `best N cm at left [...]` | keys are zones_state's: `slide`, `slide-left`, `mag`, `mag-hc`, `grip`, `well` |
| handtuneproof.py, keyproof.py, guideproof.py, partproof.py, floorround.py, potround.py, saveround.py, soundround.py | see each file's first lines | | LEMI-centred proofs of the app's own features |

---

## 5. PART B: THE INSTALLED MOD AGAINST THE BUILD, BY HASH

Build: `D:\claude video game stuff\builds\visceral-re8-vr\RE8-270\v0.1.0-b311 - b317 the guns that open, eight drawn cards with ammo, second weapons,` (134 files; its CHANGES.md says copied from the app folder 2026-12-25 23:16).
Game: `C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE`. SHA-256 of every file on both sides, done 2026-12-26 with the game closed (the last evp.json there is of 2026-12-25 23:08).

| Folder | In the build | Installed | Same | Differs | Missing (in the build, not installed) | Extra (installed, not in the build) |
|---|---|---|---|---|---|---|
| `reframework\plugins` | 1 | 1 | 1 (`visceral_re8.dll`, 930,304 bytes, 2026-12-25 22:14) | 0 | 0 | 0 |
| `reframework\autorun` (with `utility\` and `vr\`) | 16 | 16 | 16 | 0 | 0 | 0 |
| `reframework\data\visceral_re8` | 33 | 387 | 33 | 0 | 0 | 354 (below) |
| `reframework\data\hand_poser` | 21 | 22 | 21 | 0 | 0 | 1 (`pose_diary.jsonl`) |
| `natives\stm\visceral` | 54 | 54 | 54 | 0 | 0 | 0 |
| top level: `dinput8.dll`, `openxr_loader.dll`, `re2_fw_config.txt`, `reframework_revision.txt` | 4 | 4 | 4 | 0 | 0 | not compared further |

**Tuning files that could have changed and have NOT** (same as the build): `zones.json`, `tracks.json`, `gripdata.txt`, `gripdata-learned.txt`, `reload.txt`, `reload-learned.txt`, `fingerwall.txt`, `gunshapes.json`, `handzones.json`, `solids.json`, `kick.json`, `body.json`, `breech.txt`, `shells.txt`, `backspots.txt`, `second_items.txt`, `tablets.txt`, `trigger.txt`, `bodyturn.txt`, `carryarms-rest.txt`, `doorsounds.txt`, `bodyplace.json`, `legs.json`, `INSTALLED.txt`, and the nine pose files.

**Extra in the game folder, expected (written while running):** `evp.json`, `evp_state.json`, `zones_state.json`, `zones_open.json` (key ""), `aim_live.json` (`{"gun":3046,"n":3,"aim":{}}`: the LEMI's live aim is all zeros, and it will keep winning over zones.json for the LEMI: link-map S1), `bridge.txt`, `puppet-learned.txt`, `fingertrace.csv` (14 MB), `walkrec\` (344 files, 4.9 GB), `hand_poser\pose_diary.jsonl`.

**Extra in the game folder, NOT run-time leftovers but settings the build's snapshot lacks:** `wall.txt` (`1 6.0 6.0 7.0 1`) and `holsters.txt` (`28 -22 -8 20 20 -62 2 20 -20 -62 2 20 -28 -22 -8 20`). Not a mismatch of the install; a hole in the snapshot.

**Not in the game folder at all** (so the built-in numbers apply): `colours.txt`, `magtune.json`, `off.txt`, `spheres.txt`, `shapes_on_top.txt`, `boltright.txt`, `floormag.txt`, `gunsounds.txt`, `rumble.txt`.

**Source against the plugin:** the three scripts I checked (`visceral_re8_aim.lua`, `re8_vr.lua`, `visceral_re8_bridge.lua`) are byte-identical to `rebuild2/lua/`. The plugin cannot be proved against the C++ by hash without building it (not allowed here); what can be said: the newest source file is of 2026-12-25 22:10, the plugin of 22:14, and the repo has no uncommitted change besides the reader's own two inbox files [inferred: built from this source].
One oddity in the installed `reload-learned.txt`: a line `maghold  0.03766 ...` with no gun name (an old robot run); the reader skips it (it cannot be parsed), harmless.

## 6. WHAT I DID NOT DO

- Nothing was run, so every "PASS line" above is the script's own print statement, not a result.
- `fireclip.cpp` was not read in full (no zone depends on it).
- Which guns really have a "Magazine" joint (the reload by hand needs one, `reload.cpp:185-189`) is only known from the log line `gun: <name> (<id>); joints: Slide found, Magazine found, ...` at the first draw of each gun.
- Whether the five pistols' copied zone numbers sit on their parts needs pictures (`zonelook.py`).
