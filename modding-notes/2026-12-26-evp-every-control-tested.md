# 2026-12-26: the Enhanced VR Presence app tested control by control against b317

/lm, Build PC, Fable (the job named Opus), 03:54 to about 07:00. Pretend headset (OpenXR Simulator + VR Bench), robot hands
(`puppet.py`), the church save (`robot_boot_slot.sh church-lemi`), three game starts, every close `closed: clean`. Tefa's
words (the job): *"test every function in the EVP app separately, test it works, sliders move the correct way, the weapon
grip zones are actually all working and see if collision zones actually work in the enviroment as well, not just Ethan and
guns ... this app will be used in many games and needs to be properly polished and work as intended."*

Where everything is: the app's repo `enhanced-vr-presence`: `docs/TEST-LIST.md` (every control, one ID, its result),
`docs/GUN-ZONE-TABLE.md`, `docs/COLLISION-MEASURED.md`, `docs/GAMES-LOG.md` (what carries to other games). The reader's
two notes: `engine-research/readers/2026-12-26-reader-evp-link-map.md`, `...-evp-zone-procedures.md`, and the two scripts it
wrote (now `tools/sim/zoneround.py`, `tools/sim/worldround.py`).

## 1. How it was tested

- The app got a test hook (`--testhook <folder>`): a script reads every control's state and presses or sets one exactly,
  with no real mouse or keyboard. The app alone: a stand-in game folder, three sweeps, checksums of the real places.
- Against the game, for each control: the game's own number before (the mod's `evp_state.json`, its text files, its log),
  the change in the app, the number after; directions judged in the PLAYER's right / up / ahead (the head's level view),
  not in the gun's or a bone's.
- Everything the test changed was put back: 66 tuning files byte for byte (sha256 before and after), the test's own pose
  saves and `magtune.json` removed again. Tefa's Documents files (hotkeys, theme, setups) were never touched
  (`--setups` pointed at a test folder). The save slots are unchanged; only the game's own system file changed.

## 2. What passed `[verified-live 2026-12-26, simulator, n=1 each unless said]`

- **Weapon tab:** aim up / right and roll exact to 0.01 degree; the three moves exact to 0.3 mm; **right is the player's
  right** (the reader's doubt about the x sign is settled). The gun and the hand move together against the controller.
  Size logged by the mod (scale 1.30). All 15 guns come from the picker in under a second.
- **Grip zones tab:** left / right, down / up, back / front move the zone exactly the millimetres set and nothing else;
  size, length, along, undo, redo, reset, sphere on / off, HAND ON (dock), HAND FREE, HAND APPROACH, CLOSE, number keys.
- **The move band and the hand band:** the slide follows the step (0 / 25 / 50 / 100 %), the hand rides 45 mm back; the six
  band sliders move the hand on a key exactly (turn and roll about the gun's up and barrel lines); a slider on a frame that
  is no key makes one and nothing jumps; the magazine's move; the magazine in the hand and the spare (along the magazine's
  own lines); undo, redo, reset; FINISH FROM HERE / REMOVE FLAG; HOLD.
- **Hand poses:** left hand 45 of 45 sliders turn their own joint by the degrees set and nothing else. Right hand: the
  same, shown mirrored; with FINGERS MEET THE GUN on the mod also closes neighbouring finger bones on the gun (its wrap):
  expected. The spot list (SHOW, GO), FOLLOW, undo, redo, SAVE MILESTONE, SAVE COMPLETE.
- **Holsters:** seven spots x four sliders write the right number; with the robot's hand at the right hip, a spot moved
  10 cm right / down / forward leaves the hand 10.0 cm away and the hand moved the same way is on it again; reach 20 / 30.
  **A hand already inside stays inside until 1.4 sizes** (the mod's own rule: first read as a fault, it is not).
- **Timings:** FIRE holds the shot on frame 0; the frame slider exact; kick keys exact (back 5.00 cm, up 3.03 cm, muzzle
  10.00 degrees); PLAY SLOW 20 %: 3.3 s for the 42 frames; LET GO.
- **Freeze:** a frozen hand moves 1 to 2 mm while its controller moves 12 cm; BUTTONS TOO keeps a dock through a let-go.
- **Body:** ten rows written for both sides and logged; hand and forearm changes seen in pictures the right way round.
  A probe asked for bone lengths sees no change (the mod applies them late in the frame, after the game's own pose): use
  pictures, not `getJointByName` places, to check the Body tab.
- **Collision tab:** 19 sliders write their own number; the hand wall on / off: 180 mm against 137 mm between the hands;
  zone spheres on the hands and the gun's shapes move exactly along their bone's / joint's own lines.
- **Camera row:** every side and distance exact to the centimetre, looking straight at the target within 1.5 s; Ethan's body
  moved 0 mm; flying home 0 mm off.
- **Survival:** marked values on five tabs came back after an app restart and after a game restart, live in the game.

## 3. Faults found and fixed in the app (all seen working again in the same session)

| Fault | What was wrong | Fix |
|---|---|---|
| F-678 | PLAY SLOW at 100 % held the shot | 100 is sent as 99 |
| F-679 | the picker had 12 of the 15 guns | GM 79, Wolfsbane, Handcannon added |
| F-680 | zone tuners showed numbers the game does not use (the three guns that open to load; the big magazine) | the app looks them up as `leftgrip.cpp` does |
| F-681 | holster height slider went above the head; the mod clamps to 0 | the slider ends at 0 in Village |
| F-682 | LOAD SETUP did not reach the weapon in hand (`aim_live.json` wins over `zones.json`) | a load rewrites the fast file |
| F-683 | guns shown as "gun 3040", status amber for all but the LEMI | names, green with any gun |
| F-684 | "gun air" could not show the game's 0.5 mm | tenths of a millimetre |
| F-687 | the shot slider's last two frames end the hold | the slider stops two frames early |
| F-688 | kick buttons worked unseen on frame 0 with no shot held and removed the first key | they ask for a held shot |
| F-689 | HANDS UP left LG HELD ... lit | cleared |
| F-690 | B PRESS (0.25 s) is a HOLD since b308 | a tenth of a second |
| F-693 (app half) | FLY left on across a game restart | the app lets go when the game goes away |
| (no number) | "slide, right" on bolts, barrels, drums; row heads in a narrow window; empty-hand texts | named per gun; follow the window |

## 4. Open

- **F-691, the mod: the hand wall pushes the palm off three grip zones** `[measured, n=2 runs with the wall on, 1 off]`.
  LEMI magazine (palm stalls at 4.7 cm, edge 4.6), M1911 magazine (12.2 / 10.9), M1911 slide-left (11.1 / 10.9), coming
  from below or from the gun's left. Wall off: all wake at the edge, dock, work. The other four pistols with the same
  numbers passed with the wall on, so the path matters. `[hypothesis]` the wall's 6 cm hand sphere and 7 cm palm offset
  overlap zones that sit by the right hand; a fix could let the wall yield while the palm is inside (or a few cm from) a
  fitted zone, or measure the wake from the controller's own hand.
- **F-693, the mod's half:** `holsters.cpp spot_room` takes the held head the first time `puppet::fly()` is true, also
  while the game is still loading; the spots and the pouch then hang from that head `[measured: holster 'in' empty with
  the hand on the spot until FLY was switched off and on]`. Take it only once the player is in play.
- **F-685, Tefa's choice:** Spheres tab place sliders: a chest sphere's left / right is mirrored (+50 mm = 50 mm to the
  player's LEFT), a world sphere moves along the map's axes (left / right +100 mm = 98 mm ahead). Up / down is right.
- **Nothing of the world stops a hand or a gun** `[measured, four places]`: RE8-229 is unbuilt; see the app repo's
  `COLLISION-MEASURED.md`. The floor could not be reached by the robot's arm.
- Reader's notes not acted on (in its link map): S13 (Magazine insert and its band are LEMI-only), S15 (zones.json rows
  nothing reads: `pump`, `handle`), S16 (the shell port has no row in the app), S17 (SAVE SETUP leaves out kick keys, gun
  shapes, pose files, number keys), S8 / S9 (a hand over 20 cm inside a sphere is not pushed; spheres stop only the two
  hand balls), S23 (a "nan" in the state file reads as "not in play").

## 5. The grip zones on every gun

`tools/sim/zoneround.py all`: 195 lines, 170 PASS at once. After the reruns: every zone of every gun wakes within 1.5 cm of
its edge, docks, does its job and lets go, **except** the three F-691 zones with the hand wall on. Jobs proven by the
robot's own hand: a rack with a round owed on both slide zones of all six pistols, the bolt of the F2, the handle of the
WCX / Dragoon / SYG-12, the pump of both shotguns, the magazine out and in on all ten magazine guns (the well woke with the
magazine exactly at its edge), a shell in at the port (4.8 and 5.0 cm, reach 5.0), the three guns that open
(`breechround`). Not covered: the big magazine (not fitted in this save), the Mercenaries / Rose copies.

## 6. Tools left behind

- `tools/sim/zoneround.py`, `tools/sim/worldround.py` (the reader wrote them; first run this session).
- `worldround.py move <ahead> [right]` warps Ethan (set_Position + `CharacterController:warp()` works on rebuild 2
  `[verified-live, n=4 hops]`); the door of the typewriter house is 2.1 m to Ethan's right at the save's start, the porch
  beyond it. No enemy came in 20 minutes on the porch `[n=1]`.
- In the app's repo: `tools/evptest.py`, `alone_test.py`, `live.py`, `live_*.py`, `res.py`, `fill_list.py`.
