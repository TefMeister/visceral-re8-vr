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

(the whole run is still going; its lines come here)
