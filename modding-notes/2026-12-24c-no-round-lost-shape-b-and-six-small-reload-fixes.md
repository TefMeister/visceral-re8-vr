# 2026-12-24 (night): no round is lost any more, and six small reload fixes

Build PC, /lm, Opus, 23:28 on; pretend headset, VR Bench's hands, the church save (`church-lemi`). Not worn by Tefa yet.

## 1. Shape B played for the first time (RE8-223, RE8-251 / F-539, RE8-252 / F-542)

Dll `bd94ef860434` (commit e0b27dd). `potround.py`: M1911, LEMI and SYG-12 filled, racked, shot, their magazines dropped
`[verified-live 2026-12-24, simulator, n=1]`:

- The rounds of a dropped magazine go back onto the carried ammo of their own kind (pistol 32 to 40 at a LEMI drop with 8);
  the shotgun's sum never took a pistol round. Under b309 the SYG-12 had got the M1911's and the LEMI's.
- The rounds of a fresh magazine in an empty gun stay in the carried ammo until the rack, and go in at the rack (LEMI 10 of 10,
  M1911 7 of 7, SYG-12 10 of 10).
- The swap (a spare docked under the seated magazine, B, pulled down) and then the gun put away with the OLD magazine still in the
  palm: its 8 rounds come back (sum 40 before, 40 after). That was RE8-252.
- The test's first run read FAIL twice; both were the test's own "gun:" command handing out an ammo box (+14 pistol, +20 shotgun,
  the log says so). `potround.py` counts those boxes now.

## 2. The build after it (dll `8480ac4700b1`)

| What | Where | Was |
| --- | --- | --- |
| RE8-253 / F-543 (DC-003) | `reload.cpp`, state NOMAG | a spare in the hand could not go in after B away from the gun |
| RE8-254 / F-544 (DC-004) | `eject.cpp`, `rack.cpp` | no spent case at a quick pump, after the last round, or after the gun was put away in between |
| DC-008 | `reload.cpp` drop_mag | a dropped magazine lay on the floor as an empty one, whatever was in it |
| DC-009 | `reload.cpp` set_state | the empty left hand buzzed when the dropped magazine reached the floor |
| DC-010 a | `shells.cpp` | a shell request dropped at a load left the shotgun counting one shell too full |
| DC-010 b | `reload.cpp` | a reload's request is made a frame later: now only on the gun it was asked for |

RE8-254's cure: the case is known from the SHOT (the round count, `rack.cpp`), per gun; the game's own late request (0.4 to 0.9 s
after the shot) is only skipped now. With the switches `rack` or `partmove` off, the game throws the case itself again.

## 3. Results

Build `8480ac4700b1`, church save, pretend headset, robot hands, 23:40 to 00:04, one run each `[verified-live 2026-12-24, simulator, n=1]`
(`reloadsuite.sh`, 17 lines, all PASS):

| Check | Guns | Result |
| --- | --- | --- |
| `spareround` (RE8-253) | M1911 | the spare goes in after B away from the gun |
| `caseround` (RE8-254) | M1897, W870 | the case comes from the shot: quick pump, put away in between, the last round |
| `rackround` | LEMI empty, M1911, V61, USM-AI, STAKE, Samurai, WCX, Dragoon, SYG-12 | the rounds kept, the part shut after the rack |
| `pumpround` | M1897, W870 | shots 0, 0, 1; pumped |
| `boltrightround` | F2 | bolt and shot |
| `maground` | the ten magazine guns | 10 of 10 |
| `potround` (RE8-251, RE8-252) | LEMI, M1911, SYG-12 in one case | every sum stayed: pistol rounds and shells never mixed; the swap and the put-away in the middle of it too |

The new checks of `playround.py`, 2026-12-25, same build and run:

- `holsters` (RE8-160): all four spots put away and draw. **Village fills a free quick slot with the next gun it is given**: the left hip
  held the M1911 the suite had handed out, and it came out. The script's "empty spot" line was wrong, not the mod; the script asks now.
- `bhold` (RE8-246): B 0.12 s drops the magazine and opens nothing; B held opens the tablets (4 pieces) and drops nothing.
- `trip` (DC-007): the LEMI holstered with its magazine in the hand, drawn, a fresh one in: the seat is 0.01 mm and 0.00 degrees from the old
  one. The suspected crooked magazine is `[disproved 2026-12-25, n=1, LEMI]`.
- `size` (RE8-111): +50 % and -50 % are applied and taken back (the log line, pictures). The app writes the held weapon's numbers into
  `aim_live.json` too and that file wins: a test that writes only `zones.json` changes nothing (first try, my mistake).
  The magazine's grab spot does NOT scale with the gun (8.1 cm from the joint at every size); the LEMI's magazine round still passes at
  +50 % and -50 % `[verified-live, simulator, n=2 each]`.
- `spheres` (RE8-219, RE8-238): a world sphere stands where it was made (0.0 mm off) and pushes the left hand out (24 mm); a chest sphere
  hangs on the body 1.29 m up and stops the hand (47 mm).
- `floorround.py M1911` (RE8-222, DC-008): the dropped magazine lies on the carpet, brass at its lips, and stays when another gun is drawn.

## 4. Found by those checks, fixed in the build after (`0c57964e251e`)

| What | Seen on `8480ac4700b1` | Fix |
| --- | --- | --- |
| DC-005: a holster works behind the game's screens | case open (left Y), RG at the right hip: LEMI became M1897 | `ready::Snapshot::screen_open`; holsters, shell pouch, magazine pouch and B's tap stand still; holsters in a film too |
| DC-006: the knife's spot puts a bomb away | `ri3044` and `ri3058` in hand: the hand is empty after, the knife only at the second press | "melee" is asked by number: `ri3022`, `ri3034`, `ri3112`, `ri3123` |
| RE8-256: the menu button opens no pause menu | 4 presses of 4 lost, with an Xbox pad present | `menubutton.cpp`: Start seen on the merged pad is held 3 frames on the last-input pad |
| the push readout stays after the last sphere is gone | 46.7 mm with 0 shapes | set to 0 |

- **"One of the game's screens is open"** = `app.GUIManager.exclusiveArrayLastIndex`: 0 in play, 1 with the case, the pause menu and the
  typewriter's list `[measured 2026-12-25]`. `app.MenuManager.isOpenInventoryMenu` knows only the case.
- **`ri3044` is no second knife** but an `app.WeaponThrowableCore`, like `ri3058`, `ri3096`, `ri3118`; asked of the game with `createItemCore`
  (nothing added to the case). The table in `gun.cpp` and `weapon-ids.md` are corrected.
- **The menu button.** praydog's VR mode gives the menu press as ONE frame of Start, on the pad device it reaches first (the merged one).
  The game reads its pause from the last-input device. With an Xbox pad connected (Virtual Desktop's own appears while the headset is
  connected) those are two devices. With the bit copied across the pause menu opened 2 of 2. Not known: whether Tefa ever lost it in play.
- The bench: `evp.py` lost its keeper because `set` and the keeper wrote through the same temporary file; each has its own now.

## 5. The same build after the fixes (`0c57964e251e`), 2026-12-25 00:20 on

- **Saved with a rack due, then loaded (RE8-223).** M1911 with a fresh magazine in and 7 rounds waiting for the rack; all pistol rounds
  together 34. Saved at the church typewriter into the empty second row (`saveround.py save`), loaded from the pause menu
  (`restart_save.py`): 34 again. The M1911 comes back empty with no rack due, its 7 rounds are in the carried ammo (log: "a new player (a
  load): the due racks and pumps of the old one are let go"). Nothing lost, nothing doubled `[verified-live 2026-12-25, simulator, n=1]`.
- `playround.py menus` and `bomb` PASS: section 4's first three rows, each failing on the build before.
- `reloadsuite.sh <out> short` (new: one gun of each kind, the holsters, B, the menus): the reload lines all PASS (spareround M1911, caseround
  M1897, rackround LEMI empty and SYG-12, pumpround W870, boltrightround, maground LEMI and F2, potround swap, bhold, trip). Two lines
  FAILED and were real: `holsters` (the left hip held a bomb this time) and `menus` (one menu press did nothing). Section 6.

## 6. A bomb from the holster went off in the hand, and a menu press in every other was still lost

`[verified-live 2026-12-25, simulator]`, build `0c57964e251e` before, the build of this section after.

**The bomb (RE8-260, F-590).** A pipe bomb drawn or put away by RG at its holster left the hand 0.25 s later and went off at Ethan's feet
(pictures: the red screen, "Restore Health"); 4 of 4, also with RG tapped in front of the chest. Two readers of the right grip:

- `re8_vr.lua` hands RG to the game as AIM (LT). In Village aim held winds a throwable up, aim let go throws it.
- `re8_vr.lua` `on_pre_throwable_late_update` (praydog's own VR throwing): RG squeezed and let go = the bomb thrown with the hand's speed.
  This is the one that fired: with only the aim held back the bomb still went.

Fix: `holsters::aim_back()`: the grip is not the aim while the open hand is in a holster spot (before the press: the script hands the grip over
a frame before the plugin sees it) and through a press made there with a throwable drawn or in hand, until RG is let go; the throwing script
forgets a squeeze that began so. A gun drawn with the grip kept shut aims as before. A throwable is known by number now (`THROWABLE` in
`holsters.cpp`), so its own spot puts it back (before: it was "drawn" a second time). `playround.py bombhip` PASS for ri3044 and ri3058: away
and out twice, 0.15 s and 0.8 s presses, stays in the hand; squeezed in front and let go it is thrown as before.

Tefa's choice, not made here: should a bomb drawn and swung in ONE squeeze be thrown? Now it is not: draw, let go, squeeze, swing, let go.

**The 5 blind seconds after a throw (RE8-261, F-591).** For about 10 frames after the throw the game still names the destroyed bomb as the
weapon in hand. `gun.cpp` asked it for its place and name, both threw, and two throws rest a look-up for everyone for 5 s: a gun drawn in that
time had no parts, so no hand spots and no hand reload. Fix: `get_Valid` is asked first. After: no rest line, the LEMI drawn 0.6 s after a throw
is whole.

**The menu button (RE8-256, F-589), the first fix caught 7 presses of 12.** Frame by frame: praydog's `should_handle_pause` turns true, the
next `UpdateHID` puts Start on the merged pad for that one update; now and then the game runs `UpdateHID` twice before its next
`UpdateBehavior`, and the second wipes it before our look. My "2 of 2" the evening before was luck: n was too small. Fix: `menubutton::hid()` looks
right after every `UpdateHID`, `frame()` holds Start on the last-input pad for 3 frames. After: 15 of 16, then 27 of 27.

**Lesson for the bench:** a check of a button is 12 presses, not 2; and a holster check needs every KIND of thing in the slot (gun, knife,
bomb, empty), not only guns.

## 7. The final short round (`b21c27265470`), and whether the hand wall bends the checks

`[verified-live 2026-12-25, simulator, n=1 each]`, 01:00 to 01:18.

**The round, all 14 lines:** 13 PASS (spareround M1911, caseround M1897, rackround LEMI empty and SYG-12, pumpround W870, boltrightround, maground
LEMI and F2, potround swap, playround holsters, bhold, trip, menus, menubutton 12). `bombhip` FAILED by the check's own mistake: an earlier check
had given the M1911, which took the left hip's quick slot, so RG rightly drew that gun. On its own, on this same build, it had passed. It runs first now
and says NOT RUN when another gun holds the spot.

**Tefa's question:** *"are you sure the collision spheres are not messing with your tests? i can see the arms and hands go around stuff"*. No collision sphere
was placed (body 0, world 0) `[measured]`. What goes around things is the HAND WALL (`wall.txt`, on) and the bending fingers (`fingerwall.txt`). They CAN reach a
check: holsters and the ammo pouch measure from the controller, but the GRIP ZONES measure from the palm as drawn (`leftgrip.cpp` `zone_hand`, since
F-504), and a push of the wall moves that palm. An earlier answer in the session ("the checks measure from the controllers") was too short. The robot itself
puts a hand on a named zone by its point (`puppet::on()`), so it is the wearer's hand this touches most.

| Check | Wall on | Pushed frames, left / right max | Wall and finger bend off |
| --- | --- | --- | --- |
| rackround LEMI empty | PASS | 1516, 8.9 / 5.0 cm | PASS |
| spareround M1911 | PASS | 223, 3.9 / 2.7 cm | PASS |
| caseround M1897 | PASS | 104, 2.7 / 2.7 cm | PASS |
| rackround SYG-12 | PASS | 205, 0.9 / 0.7 cm | PASS from an empty gun (see below) |
| playround holsters | PASS | not taken | PASS |
| pumpround W870, boltrightround | PASS | 0 | not repeated: nothing was pushed |

So the results of this round do not hang on the wall. The first SYG-12 line with the wall off read FAIL (kept 0): the gun still had one round in the chamber
from the check before (log: `loaded 1 -> 10 ... 1 was in the chamber`), so no rack was due and none was asked for, which is right. Started from an empty gun it
passed. `reloadsuite.sh` asks for `empty` there now. **Lesson:** a rack check must empty the gun itself.

**Seen beside it, not chased:** 196 of 1944 pushes of the LEFT hand did not reach the hand as drawn (right: 0 of 1919): something moves the left hand after the
wall. A row on the board.

Afterwards: the game closed by its own window (the known crash line on the way out, F-500), the probe out of the game folder, the save folder as before the
round (the extra slot 2 was this session's; a copy is kept), the wearer's zones, learned holds and wall numbers byte for byte as they were.
