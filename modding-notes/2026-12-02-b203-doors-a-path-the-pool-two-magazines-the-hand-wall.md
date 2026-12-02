# 2026-12-02: b203: the crack-open doors' A path, the object pool, the LEMI's two-magazine reload, the hand wall

Ordinary session, Build PC, Fable, no game run. Tefa: *"re8, we had some stuff queued up for Fable work, the actual
collision between player body itself and the weapons, and the world as well i guess. on thing this game seems to share,
is that doors that are already half open, don't want to work with hand push. with these just have these open normally by
just opening by Ethan being close enough, but if possible to open at the distace just like the swinging door right at the
beginning of the game does, that you already made to work like this, then when these doors close, they can work with hand
again. then please rebuild the manual reload for Lemi, with 2 mags system, but the way i explained it yesterday."*

Everything below is `[compile-verified 2026-12-02]` and NEVER RUN unless a line says otherwise. Installed and saved as
`LEMI mechanics/v0.1.0-b203`. Board rows RE8-093 (doors), RE8-105 (the LEMI), RE8-104 (the wall). All in
`dev-archive/rebuild2/`.

## 1. Doors that stand a crack open (RE8-093)

- **What A calls, read off the exe** (`tdb-read.py`, no game) `[inferred-static]`: an `app.InteractDoor` carries an
  `Interact` (`app.InteractBasic`); the interact system ends in `app.InteractBase.SuccessInteract(via.GameObject user)`,
  which fires the part's `OnSuccessInteract` delegates. `app.InteractDoor.SetForceInteract(via.GameObject)` is the second
  candidate. `IsNowInteractTextOrButtonDisp()` says whether the game is showing that part's button prompt.
  `app.DoorBehavior` also has `RequestStartInteractDoor(user, after, isPush, isShakable, fromOtherDoors, isPlayerUse,
  pushStickDirY)` (seven arguments, one a delegate: not tried).
- **Built** (`doors.cpp`): a door found a crack open (LittleOpened, never seen shut) with a hand within 25 cm or the body
  within 60 cm (the swinging door's nearness, doors.txt) keeps its walk-in let through as before; after 0.4 s still
  standing there, **way 0** is asked once through the gate: `SuccessInteract(player)` on the `Interact` of the door's own
  part (the one whose prompt shows, else the nearest to Ethan). Still a crack open 1 s later: **way 1**,
  `SetForceInteract(player)`. The log says which way the door ANSWERED; that way is tried first for the rest of the run.
  At most one ask of each way per approach. The hand's `StartInteractDoor` ask on such a leaf is gone (b188: nothing).
- **Shut again = a hand opens it** (Tefa's rule): a door that was different only because it stood a crack open or swung
  by itself is an ordinary door once shut; if the game then refuses the hand's ask it is different again (by nearness).
  This changes the swinging door after it has shut (it was by nearness since b186, Tefa then: "it worked like that too").
- **A leaf met while hidden is measured when it shows**: the bolted door's spot holds three door objects; the two hidden
  ones were met "bottom centre not usable" (side 0). Once the game shows one, a leaf with no side never reads a push as a
  push: the likely cause of "makes a sound like the door has been activated for opening, but hand doesn't do anything"
  `[hypothesis]`.
- **The check (headset, the bolted village door):** walk up to it; it should open by itself when the hand or the body is
  near. The log line to read: `a crack-open door ANSWERED A's path, way N` or `did NOT answer`.

## 2. The object pool (design rule 4) and the spheres

- `pool.cpp`: the only code that makes an object. At one point of the frame (UpdateBehavior pre, after the gate), only
  in steady play (player the same object and hands the player's for 3 s), one making step per 0.1 s, only for a thing a
  part has asked for. Made once, then only shown, hidden, moved (through the joint writer, at PrepareRendering post).
  Never destroyed by us; once a second the pool asks the game whether its objects are still valid, lets go of the ones
  that went with their scene and makes them again when asked.
- Carried over as KNOWLEDGE from b178's Lua (read today): resources go to the setters inside holders; the sphere model
  loads in the background (setMesh asked again until getMesh answers); the material is set ONCE per object; a sphere is
  never measured (get_ModelLocalAABB crashed); a copy of the gun gets the gun's own plain drawing settings once.
- **Spheres**: 24 slots (6 zones, the pouch, the well, 16 for the wall). A zone's sphere shows while its row is open in
  the Grip Zones window (`zones_open.json`, as b178), or all of them with a file `spheres.txt` in the data folder or
  `"_visual": {"show": true}` in zones.json. The well has its row again (`zones_state.json` lists it).
- **The second magazine**: a copy of the gun's mesh with only the magazine's parts shown, its Body joint 100 m under,
  its Magazine joint written where the magazine is; one per gun object, up to three.
- Risk, said plainly: b178's spheres crashed the game three times in October (each cause but one found). This pool obeys
  what was learned, but the first run is the test. `pool` in off.txt switches it off (no second magazine then).

## 3. The LEMI's magazine by hand, two magazines (RE8-105 steps 3 and 4)

Tefa's five lines of 2026-12-01 are quoted in `reload.h`, each with what was built for it. In short:
1. LG at the pouch (left hip: 20 cm left, 62 cm down, 2 cm ahead of the headset, 15 cm big; `reload.txt`) with the
   magazine in the gun: a spare in the hand.
2. LG held, the hand comes into the magazine zone: it docks under the magazine without a fresh press.
3. B with the hand docked: the magazine rides the hand. **The pull is measured from where the controller was at B**
   (Tefa's LT-zero reason for the rack, used here): the hand stays where it was drawn and moves only by the controller's
   travel since B. Pulled 8 cm: out. With a spare: the spare goes in by itself (0.25 s, the hand carries it and stays
   0.2 s), the old one stays in the palm until LG is let go.
4. No spare: it is in the hand; back at the well (the Grip Zones "well" zone, Tefa's tuned b178 one: 9 cm big, 12.5 cm
   under the seat) it goes in with its own rounds, after having left the well once; let go, it falls.
5. Nobody docked, B: it falls. LG at the pouch: a fresh one; at the well it goes in.
- Rounds: a round stays in the chamber; a magazine keeps its own; a fresh one is filled by the game's own `reload()`;
  a dropped one's rounds are counted into the next fresh one (never lost). All writes go through the gate.
- The game's own reload (`tryReload` / `requestReload`) is skipped while a magazine gun is in hand.
- The hand is placed by its JOINT: the difference between the left hand joint and its IK target is read each frame
  from last frame's solve and taken out of every ask.
- The hand's hold of the magazine is measured the first time the hand sits docked under it and kept per gun
  (`reload-learned.txt`); before that b178's RE7 numbers stand in (rough).
- **Not in this step:** the rack after an empty gun (a gun reloaded from empty fires at once), rumble, sounds, poses,
  the thrown magazine lying on the floor, Ghost Hand's reload events.
- Walk file version 6: a `mag` column (0 seated .. 5 going in; +10 a spare, +20 the old one in the palm).

## 4. The hand wall, step 1: hands only (RE8-104)

- **The design** (`wallmath.h`, its header): a hand is a ball (4.5 cm) whose middle is 7 cm past the wrist on the line
  elbow to wrist; a forearm is a tube (4 cm) from elbow to wrist. Three pairs: hand - hand, left hand - right forearm,
  right hand - left forearm; the deepest overlap only; both hands moved apart by exactly the overlap, shared by the
  controllers' speed (the mover gives way, a still hand is the wall). Nothing is remembered between pictures, so
  nothing can drift. No friction yet.
- **Tested with no game**: `tests/walltest.cpp` (7 cases worked out by hand, run at every build)
  `[verified-numerically]`.
- **The same sums over yesterday's recordings** (a Python copy, another way than the header) `[measured, n=3 files]`:
  the 30 s "hands went through each other" run: 128 of 2,353 pictures would have been stopped, deepest 3.1 cm; the
  shotgun run: 906 of 59,696, deepest 8.3 cm; the LEMI run of 23:37 with the left hand docking on the gun all the time:
  0 touches of the forearm pairs (smallest gaps 2.9 and 1.0 cm), so docking on the LEMI does not trip the wall.
- **In the game** (`wall.cpp`): at PrepareRendering post it reads the arms as praydog's layer placed them, moves each
  hand's IK target by its push and solves again (through the joint writer). It stands down (measures only) while the
  left hand is docked or a magazine is out. With a gun in the right hand, hand - hand is not counted.
- **The proof it rides what is seen**: after the joint writer, the drawn wrists are read back and compared with where
  the sums put them ("the ride", should be 0); one log line every 30 s with pushes, and
  `walkrec/wall-<time>.csv` per picture while the shapes are within 15 cm.
- `wall.txt` (live): `on hand_cm arm_cm palm_cm show`. `show 1` draws the shapes as SOLID test balls where the hands end
  up (they hide the hands; the pool has no see-through material yet: Tefa asked for see-through outlines, owed).
- Not built: the body, the gun's own shape, the magazine, the wrist rest's steadier aim and buzz, friction, the world.

## What is NOT established

- Everything of today in the running game. The order that says most per run: (1) does the game start and load with
  the pool making the second magazine (log: `pool: the second magazine of the LEMI is ready`); (2) the wall with empty
  or gun hands; (3) the reload's five lines; (4) the bolted door.
- Whether `SuccessInteract` is A's path, and whether calling it by hand skips a check the game makes first.
- Whether the left hand joint equals its IK target closely enough (the log line `the left hand joint sits ... from its
  IK target` says).
- Whether a joint scale of 0.001 hides the magazine on the nightly, and whether the gun's own motion puts the
  magazine back by itself after our writes stop (the rest pose is written for 3 frames on seating either way).
- Whether pushing the gun hand's IK target carries the gun with it in the same frame.

## The same evening: Tefa's answers, b204, and two robot runs on the simulator (17:35-17:55)

Tefa: *"2 doors that open into a cutscene must also open with proximity like the very first door in the game, after
walk to the village 8 swinging door already works like this, opens with proximity when swinging, when it closes afer i
go through it, then needs a hand. 10 - 16, can you test these? i have to check the 16 and 17 out myself"*.

- **Doors that open into a scene** (b204, `doors.cpp` `scene_door()`): a shut door whose own part's `Interact` has
  `EventStartInteract` set is a different door from the start (its walk-in open let through near a hand or the body).
  The flag is the only sign of "starts a scene" in the type list `[inferred-static]`; whether the first village door
  has it is NOT known. Each shut door logs once `a shut door's parts: N, of them M say their interact starts a scene`,
  so one walk past that door says. A scene door the flag misses still turns different after one refused hand.
  `doors.cpp` is now 772 lines: the split of RE8-095 is due before anything more goes in.
- **Rebuild 2 runs on the OpenXR Simulator with VR Bench** `[verified-live 2026-12-02, n=2 launches]`, with the
  settings as they are (no rendering-technique change), about 50 pictures a second. New tools in
  `dev-archive/rebuild2/tools/sim/`: `robot_boot.sh` (launch and drive into the newest save, never taking the window
  to the front), `puppet.py` (one keeper process for both pretend controllers, a command file, smooth glides, taps),
  `rb.py` (the simulator's picture; the game's own zone distances; `seek` walks the left controller to a zone).
- **What the two runs showed** (logs kept: `re8-2026-12-02-1735-b203-robot-run-1.txt`,
  `re8-2026-12-02-1750-b204-robot-run-2-reload-all-steps.txt`), all `[verified-live 2026-12-02, simulator, robot hands]`:
  - the pool: `the second magazine of the LEMI is ready` 3 s into play, no crash (n=2); the settings that differed
    from the gun's and were copied: DrawDepthOcclusion, IgnoreDepth, LodMode;
  - the left hand joint sits exactly on its IK target (0.000 m, no turn);
  - the wall: the left hand held out of the right forearm, pushes up to 4.1 cm, the mover giving way (0.63 cm against
    0.11 cm at 0.48 against 0.05 m/s); the ride 0.00 cm in the record's rows, at most 0.95 cm in one 30 s stretch
    (not explained; an arm at full stretch is the first guess `[hypothesis]`). Hand against hand was NOT run (the save
    always has the LEMI out);
  - the reload, Tefa's lines: the spare at the pouch (n=3), docking under the magazine with it without a fresh press
    (n=3), B and the pull, the spare going in by itself with the old one in the palm (n=3), the old one let go;
    no spare: B, pulled out, away, back at the well: in with its own rounds (n=1); nobody docked: B, it falls, a
    fresh one from the pouch, in at the well (n=1). The rounds added up every time (4 = 1 + 3; fresh 1 + 9 of 10
    carried; the dropped ones' rounds counted into the next fresh one).
  - pictures (four, brightened): the magazines are drawn and ride the hand, but sit about a hand's width off the
    palm: the hold is the docked hand's (learned "as it came" on 2026-12-01, 14.6 cm joint to joint). It closes
    when the dock pose is tuned in Hand Poser (step 7); nothing in the mechanics depends on it.
- **Found by run 1 and fixed in b204:** the first gun of a run changed no `generation` (gun.cpp counted only when a
  gun had been there), so reload.cpp kept an empty gun name; the well's distance in `zones_state.json` is the
  MAGAZINE's while one is in the hand (the well goes by the magazine, a hand's width from the controller).
- **By design, said to Tefa:** with no rounds carried, a "fresh" magazine can still be taken while dropped magazines'
  rounds are waiting (they are its rounds).
- **Still only Tefa's to see:** how it looks and feels in the headset, the bullet counter on his wrist, the bolted
  door and the first village door, hand against hand.

## Night, 23:37 to 00:10: Tefa wore b204 (a new game from the prologue); b205 built, NOT installed

What Tefa said, by his numbers, and what the log of that run says. The game stayed up, so b205 is built only.

- **The reload (8), `[reported]`:** "yes good start, the mag2 though - it follows my hand when i hold on to it, but
  when my left hand docks on mag1, then the hand stays docked but the mag follows motion controller and it's
  rotation". Cause `[inferred-static]`: reload::pose() read the hand joint before the flush, where it is still at the
  controller; the dock's ask lands at the flush. b205: leftgrip hands out the dock's target of this frame
  (`dock_target`), and while docked (not yet B) the palm goes by it. `[compile-verified]`
- **The bullet counter (9), `[reported]`:** "something is going on with the ammo counter". Not looked at. Tefa asked
  for the connector next time I drive; **rebuild 2 has no connector installed** (plugins/ holds only our DLL; the MCP
  answered "pipe not connected"), so nothing was read live while he tested, only the log. Next drive: the
  REFramework.NET connector into the game folder for a simulator run, then read what the counter reads against
  `ammo::loaded()` after each reload line (old row RE8-013 is the same fault in b178).
- **The first village door (11), `[verified-live 2026-12-02, n=1]` for the miss:** the log met
  `Before_Dynamic/sm81_051_WoodDoor_00_Door_EventOpen4` (and, hidden on the same hinge,
  `After_Dynamic/sm81_051_WoodDoor_00_DoorNoOpen_NoOpen`): "a shut door's parts: 2, of them 0 say their interact
  starts a scene". So `EventStartInteract` is NOT the sign `[disproved]`. No hand touched it and no walk-in call was
  skipped in the whole run. On 2026-11-26 (kept log b189) the same door went into its scene 16 ms after its walk-in
  open was let through, following a refused hand. b205: a door whose name holds `EventOpen` is a scene door from the
  start (also `Dynamic_Root/..._Door_EventOpen3`, met 2026-11-27). `[compile-verified]` Open question: why the
  walk-in hook was not called at all tonight (on 11-26 it was, within a second of meeting the door); if b205 does
  not open it, log the body's distance to the leaf and the hook's call count.
- **The hand wall (12), `[reported]` + `[measured]`:** "it definitely reacts, Ethan's sleeve cloth visibly changes
  angle - jumps not smoothly, but everything still goes through everything". The record (wall-20261202-233752.csv,
  42,800 pictures): it pushed in 3,713, up to 5.1 cm, and while pushing the drawn wrist sat on the sums (ride
  median 0.00, max 0.41 cm). So the shapes ride the hands; they are too THIN for what is seen (the coat sleeve) and
  the push has no memory, which is the jump. Changed live at 00:03 (wall.txt is read every 2 s; log line confirms):
  hand ball 4.5 -> 6.0 cm, forearm tube 4.0 -> 6.5 cm; the same in data/wall.txt. Not built: a push that eases in
  and holds (design, Fable), the fingers, the body, the gun.
- **New, not looked at (13, 14), `[reported]`:** "after patting rose, the camera also snaps when i get control back
  to move Ethan, just like after the slide to village"; "when crouching under the barbed wire in the very first
  walk, Ethan's coat can be seen".
- **Idea (15)** filed in mod-ideas: the dark opening brighter, no flashlight, the flashlight found.
