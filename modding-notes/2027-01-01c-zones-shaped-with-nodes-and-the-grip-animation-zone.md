# 2027-01-01c, /pd (Fable), then the robot on the pretend headset: Village's plugin takes zones shaped with nodes and the grip animation zone (RE8-370, RE8-369)

[ID RE8-370] [ID RE8-369]. Step D of Enhanced VR Presence's January plan (`claude-memory/next/enhanced-vr-presence.md`). Build **b330** (library
`Enhanced VR Presence/v0.1.0-b325`) = b329's source plus this; it was in the game folder only for the robot's run. **b326 is back in the game folder**
(`builds.py which`), for Tefa's wear. One start of the game, church save (`church-lemi`), the LEMI, nobody in the headset. Nobody has worn b330.

## 1. What Tefa asked for, and what is built

Tefa, 2027-01-01: *"shape it how i want to, make a 3d star if i wanted to shape it with nodes that can be added or removed. same shaping tech would be
great for all zones we use in all games"*; and *"a zone i can shape on the moving part as well and that zone to be different from the grip zone - it's
centre would always be in the middle of the moving part ... once it reaches the outer edge of - lets call it grip animation zone for now - it gracefully
and naturally gets placed on the slide"*.

| | before | now |
| --- | --- | --- |
| a grip zone's shape | a sphere, or a sphere stretched along one of the gun's three axes (`len`, `axis`) | also NODES joined by LINKS (`nodes`, `links` in zones.json): any shape, turned any way, at most 32 nodes |
| where HAND APPROACH starts (RE8-153) | at the grip zone's edge | at the edge of the row's **grip animation zone** when it has one (`anim`, `anim_links`): a second shape about the part's own joint, so it rides the slide |
| the fingers before the hand is in the grip zone | "free" | "ready at <spot>" as soon as the hand is in the animation zone of a row that has a `near-<row>` move |
| the state file per row | id, place, size, fitted | also `nodes`, `anim`, `at`, `onpart`, `spot`, `side` (the shared half's own keys) |
| Enhanced VR Presence for Village | the node row said "this game's part does not take it yet", no picture | the picture of the shape beside the row, and "the game has it" |

**A row with no nodes and no animation zone runs the code it always ran.** Not one of Tefa's tuned zones was touched or retuned.

## 2. How it is built (the decisions, each with its reason)

- **The maths is not ours twice.** `native/src/evp_half_shapes.h` is Enhanced VR Presence's `gamehalf/evp_half_shapes.h`, copied whole, with one line on
  top saying where it came from (`Shape`: `Holds`, `Distance`, `Edge`, `Depth`). Village is NOT on the shared half; only this header was lifted.
- **`zoneshape.h`** (no game in it): reads a row's two shapes with Village's own json reader, by the shared half's rules (32 nodes, a node 2 mm at the
  thinnest and 3 cm when none is said, a bad link dropped; the gun's own list over "default"'s whole; the high-capacity magazine starts from the
  magazine's). Kept per gun and row until zones.json is read again, so a frame builds no lists.
- **`zonenear.h / .cpp`**: the game's side of it: a world point in a row's own axes and back (the gun's turn; mirrored for a gun in the left hand, as
  every tuned number is), which shape a hand comes INTO, and the row's extra state keys.
- **`leftgrip.cpp`**: one `if` where a zone is measured. A row with nodes: inside = `Shape::Holds`; the nearest-zone number = the distance to the
  shape's SPINE (its nodes' middles and links' middle lines), which for a sphere and a stretched zone is the number it always was. The sphere the game
  draws for a shaped row is its first link as a tube (or its first node): the whole shape is the window's picture. The file stands at 788 lines (limit 800).
- **`approach.cpp`**: the depth is read in a shape where the row has one (the animation zone first, else a grip zone with nodes); a row with neither
  keeps its own sum (1 - distance / size). A hand in an animation zone is "coming" before it is in any grip zone. The state's `near` block says which it
  was: `"in": "anim" | "grip" | "ball" | "app"`.
- **`puppet.cpp`** (the app's HAND APPROACH): the hand walks from the SHAPE's edge to the shape's middle. For an animation zone the middle is the
  part's joint, not the grip zone's middle.
- **`handpose.cpp`**: a real hand in an animation zone takes the row's "ready at <spot>" fingers instead of "free".

**Three choices to know about (mine; say if any is wrong):**
1. *The animation zone's middle* is the part's own JOINT for the slide, the slide from the left and both magazines (the row's `x y z` are an offset from
   that joint). The two-handed grip has no part of its own: its animation zone sits about the grip zone's middle.
2. *Which point of the hand is measured.* Grip zones: the palm as drawn (F-504), unchanged. The animation zone: the controller's point, for "in it" and
   for "how deep", as the approach always measured depth. The approach moves the DRAWN hand, so measuring the drawn hand would feed the move back into itself.
3. *A hand in a grip zone belongs to that row*, even when another row's animation zone also holds it. Of several animation zones, the nearest middle wins.

## 3. What was measured

**No game** `[verified-numerically 2027-01-01]`: `tests/zoneshapetest.cpp`, 34 checks, run by `tools/build.sh` with the other 22 tests. The old sums for a
sphere and a stretched zone are written out again in the test, and the lifted maths gives the same inside / outside and the same distance at all of about
4,900 points per zone, five zones (the 14 cm slide, a small magazine sphere, the pistol grip's tall zone of F-726, one along the barrel, one left to
right); a zones.json with no shape keys reads as "no shape"; the reader's rules; the numbers of section 4.

**In the game** `[verified-live 2027-01-01, b330, simulator, n=1 start; the first seven lines run three times with the same numbers]`: `tools/sim/shapeproof.py`, 23 of 23.
Zones.json and tracks.json were copied away and put back, same hashes.

| what | result |
| --- | --- |
| the slide as a plain 3 cm sphere, the app's hand 7 cm along the slide | 7.0 cm from the middle, spot "free", LG takes nothing |
| the same sphere, 2 cm along | 2.0 cm, "ready at slide": a row with no nodes works as ever |
| two nodes (3 cm thick, 6 cm either side), linked; the SAME hand 7 cm along | the game says 2 nodes; 1.0 cm from the zone's line, "ready at slide"; **LG takes the slide** |
| two nodes, the hand 7 cm BESIDE the slide | 7.1 cm, "free", LG takes nothing |
| the nodes out again | out of the sphere again (off, on, off) |
| an animation zone of 12 cm about the slide's joint, the robot's REAL left hand 10 / 50 / 100 % of the way in, 8 to 18 cm from the grip zone's line | depth **0.089 / 0.492 / 0.989**, read in "anim"; the drawn hand shifted by the test key times the depth (1.8 / 9.8 / 19.8 mm asked; within 2.6 mm); spot "ready at slide" at all three |
| the animation zone out again, the same places | nothing played, spot "free" |
| a plain sphere (Tefa's own 12 cm slide row), 50 / 75 / 100 % in | depth 0.504 / 0.75 / 0.99, read in "ball": the old sum |
| the app's HAND APPROACH, frames 0 / 30 / 60 | the hand's point 119.2 / 60.2 / 0.9 mm from the slide's JOINT (119.4 / 59.7 / 0 asked) |

**The real window on the real game** `[verified-live 2027-01-01, n=1]`: `enhanced-vr-presence/tools/live_village_shape.py`, 8 of 8: ADD NODE twice and
SHAPE: ANIMATION ZONE + ADD NODE in the window; the plugin says 2 nodes, then its animation zone; the window says "the game has it" and draws both;
all removed again. Tefa's zones.json was copied away first and is back with the same hash; no other file of the data folder differed.

**Not seen by anyone:** the tube the game draws for a shaped zone (nobody looked; the room is dark and the pretend head cannot look down), a left-handed
gun with a shaped zone (the mirror is by the same rule as every tuned number, and untested), and how a fast real hand looks coming through an animation zone.

## 4. How Tefa uses it

In Enhanced VR Presence, Grip zones tab, a row open: **SHAPE**, **◀ NODE / NODE ▶**, **ADD NODE**, **REMOVE NODE**, **LINK** under the sliders. The
first ADD NODE turns the zone as it is into nodes; each one after adds a node 3 cm in front of the picked one. While a node is picked the four sliders
move and size THAT node. SHAPE switches to the ANIMATION ZONE; ADD NODE there makes one half as big again as the grip zone. The hand's way in is made as
before: HAND APPROACH, the slider, the hand and fingers set at a few frames.

## 5. What turned up beside the job

- **My own test sweep left a second set of robot hands running** (Enhanced VR Presence's `alone_test.py` presses the window's button that starts
  `puppet.py run`; I stopped the sweep early and its keeper stayed). It fought the robot for the first half of the run: the left hand jumped to the hip
  every second, picked the spare pistol up, and the menu steps went wrong. Found by the two process lines; stopped; everything above was measured after.
  On the fault list (F-822).
- **The menu driver walked the typewriter's SAVE list** when I ran it a second time in play (it is the same screen class as Load Game). No save slot
  changed (the list still showed slots 2 to 5 empty; the named save is kept apart anyway). `mainmenu.py` now refuses once the player is there, and no
  longer says "not in play" about a save that loaded without its question being seen.
- `evp.room_map()` gave noise again (the camera did not follow the pretend head); it now warns, and `shapeproof.py` and `handtuneproof.py` measure the
  room with the left hand (`rackround.hand_map()`).
- A hand move's key that TURNS the hand swings the controller's point round the hand's target (2 cm for 20 degrees). Not a fault; a test that measures
  a place uses a key that only shifts.

- Gold Digger, this run's log against the 602 before it: three lines nothing before had. One is the new proof's own (`approach: ... depth 0.99`). The
  other two are from the minutes the second set of robot hands pressed LG at the hip: `reload: LG pressed: the pouch cannot be reached now: the headset
  could not be read`. Never logged before; not followed up (it went with the stray hands). Ghost Hand's report of the run says the same thing its own
  way: "a controller jumped 1533 times".

## 6. Left

- Tefa's eye on a fast hand through an animation zone (does the shift snap: there is no ease in time yet), once he shapes one.
- A row's hand turn (`tx` `ty` `tz`, the shared half's three sliders) is not in Village's plugin; its kept holds carry the hand's angle.
- The other guns need nothing: shapes are per row in zones.json, any gun.
