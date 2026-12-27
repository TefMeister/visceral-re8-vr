# 2026-12-27b: the left hand steers every long gun (RE8-346), and the left hand's smoothing number gets its filter (RE8-344)

/pd, Build PC, Fable (the reading on Opus). The game was started by the session for the robot checks on the pretend headset
(Tefa's rule of 2026-12-27: build, then check myself). **Nobody wore anything.**

## 1. What Tefa said

- 2026-12-27 afternoon: "by default the long guns are steered with the left hand when hand is docked on the front of the weapon,
  so something has maybe broken it? but anyway, left hand must steer all long weapons."
- 2026-12-27 evening, to the session's opening line: "seriously i think you might be mixing up something, the guns have always
  had two handing in this game, even the very basic reframework."
- The same evening, a rule for every game: "left hand on the long weapon mag must still steer the weapon, that goes for every
  game, silent hill, fallout, the darkness as well, as well as whatever we mod in the future. only taking the mag out makes the
  right hand steer the gun".

## 2. What was read (who steered before, and why it stopped)

| what | where | how well known |
| --- | --- | --- |
| Basic REFramework steers a gun with the left hand: `RE8VR::update_hand_ik` works out where the game animation's left hand sits against the right hand (`original_left_pos_relative`); the left hand within 10 cm of that spot, or (was docked and the left grip held), sets `m_was_gripping_weapon`; then the right hand's turn is multiplied by the turn from the spot's line to the real hands' line, when the spot is 10 cm or more from the right hand | praydog/REFramework `src/mods/vr/games/RE8VR.cpp`, lines 346 to 381 of the master read 2026-12-27 | `[inferred-static 2026-12-27]` (read, one source) |
| Rebuild 2 keeps that dock from ever happening while a gun is in hand: `nodock.cpp` answers REFramework's own ask for the left wrist's joint index with joint 0 (the root, at the feet), so the left hand is never within 10 cm | `native/src/nodock.cpp`, in since b199 (2026-12-01) | `[inferred-static]`; its log line "praydog's left-hand dock is OFF" is in every run |
| b178 had its own steering in a script (`re8_vrz_begone_grip.lua`: the socket frozen at the take, the shortest turn with no roll, a 0.15 s ease in and out, pistols never steered below a 15 cm socket). The rebuild's design listed it to be moved over (item 30: "the stacked two-handed grip and the drawn left hand; the W870 steered with both hands"). It never was: no file of rebuild 2 named steering | `dev-archive/native/lua/re8_vrz_begone_grip.lua`; `modding-notes/2026-11-25d-clean-rebuild-2-design.md` | `[inferred-static]` |

So Tefa is right that the game always had it, and nothing "broke": the dock was switched off on purpose on 2026-12-01 and the
replacement was a design item that was never built. The measurement on b322 (0.07 deg for 10 cm) fits that.

## 3. What was built

**The turn (script, `lua/visceral_re8_steer.lua`).** The shortest turn that takes the line right hand -> socket onto the line
right hand -> the left controller's hand point; no roll invented. It is worked out in the tracking space (no camera is needed:
a turn T there is C * T * C^-1 in the world), and laid on as the right hand's turn offset for one solve:
`Qoff' = Rc^-1 * T * Rc * Qoff`, swapped in right before praydog's `update_hand_ik` and put back right after, inside the
smoothing's own swap (`re8_vr.lua`'s wrapper: smooth before, steer before, the solve, steer after, smooth after). The place
offset is not touched, so the gun turns about the right hand. The turn grows in and fades out over 0.15 s.
Why a script and not the plugin: the offsets live in the VR mode's own table, and the script has the controllers of the very
solve it changes (three solves a frame).

**When and around what (plugin, `native/src/steer.cpp`).** Through the bridge (new slots 69 to 72; the array is 74 long now):
on / off and the SOCKET, the docked left hand's target in the right hand target's frame (`leftgrip::dock_socket`, as glided on
and as a pump carries it). On for a LONG gun with the left hand docked on its FRONT (leftgrip's GRIP part, the pump on a pump
gun) or on its SEATED MAGAZINE. Off for: a pistol; the app's puppet hand; the right hand working the bolt (boltright); the
game's own reload; a magazine released or on its way out (reload's state is not 0); a hold nearer than 5 cm to the right hand.
The slide and the bolt's handle never steer. Switch `steer` in off.txt.

**The left hand's number (RE8-344).** smooth.txt's `left` now does something: the plugin hands it over (slot 73) and the script
runs the smoothing file's One Euro filter on the LEFT controller before the turn is worked out. So on a long gun held in two
hands the right number steadies the pivot and the left number steadies where the barrel points.

`[compile-verified 2026-12-27]`; build.sh with every self-test; the new `tools/steertest.lua` (29 checks: the socket's line
meets the left hand's line in the world through praydog's own formula with a camera turn put in; the right hand's place
untouched; the turn's axis square to both lines; the refusals; the ease).

## 4. What the robot saw (pretend headset, `tools/sim/steerround.py`, now a pass / fail)

| check | result |
| --- | --- |
| F2, left hand on the front, the left controller 10 cm to the side / up | the gun turned 13.4 / 12.4 deg (12.3 expected for 10 cm at 46 cm), 0.06 deg off with the hand back, 16 deg back to the right hand when LG is let go: PASS `[verified-live 2026-12-27, simulator, n=2 runs]` |
| M1897, left hand on the pump | 13.1 / 12.3 deg (12.4 expected), comes back: PASS `[verified-live 2026-12-27, simulator, n=1]` |
| LEMI, left hand on the slide | 0.00 deg: a pistol is not steered: PASS `[n=1]` |
| the log | "steer: the left hand steers the F2 Rifle (its hold 43.4 cm from the right hand ...)", "steer: the gun is turned ... (left smoothing 4.0)" |

After the magazine rule went in (the build installed as b323), only the checks the change could reach (the 14-minute suite was
started and stopped on Tefa's question "are you testing for stuff you have already tested before?"):

| check | result |
| --- | --- |
| F2, left hand on the seated MAGAZINE (`steerround.py F2:mag`) | 28.6 / 24.4 deg for 10 cm at 20 cm (26.0 expected), 0.00 with the hand back, 28 deg back when LG is let go: PASS `[verified-live 2026-12-27, simulator, n=1]` |
| F2 by its front again | 13.3 / 12.3 deg: PASS |
| pumpround W870, boltrightround, rackround SYG-12 empty, maground F2 | PASS each `[n=1]`; the log in the SYG-12's round: "the left hand steers the SYG-12 by its magazine (its hold 23.8 cm ...)" |

**The robot's test queue (new the same evening, `tools/sim/testq.py` + `testmap.txt`).** Tefa: "the tests game runs have to be for
what needs testing, and i guess your tests are gonna need ID rows as well that get added and deleted as these tests are being
done". `testq.py need` turns the changed source files into rows RT-NNN by the map (file pattern -> checks); `run` plays them, a
pass takes its row out (a dated line stays in testq-done.tsv), a fail keeps it and stops the run. Tefa's yes the same evening to
move it into Lanes for every game once it has proven itself here.

## 5. Not established

- **Nobody has worn it.** How the swing onto the hand FEELS (the 0.15 s ease, the few degrees the gun turns at the take
  because the real hand is never exactly on the kept hold), and whether a rifle's magazine, close to the right hand, steers
  too nervously (10 cm of hand at 12 cm is 40 degrees), are for the headset.
- A shot fired while steered was not looked at against the accuracy cone (the bullet leaves by the gun as drawn; no reason
  seen why not, not measured).
- The pump pulled (LT) while steering: the hand rides the pump along the barrel, the line hardly changes; pumpround W870 passed with the
  steering on (section 4).
- The left filter's effect was not measured apart from the right one's (the log line says the strength in use, no more).
- praydog's source was read from GitHub's master, not from the nightly 01451's own commit: the dock's rule could differ by a
  detail there. It does not matter while nodock keeps it off.
