# 2026-12-05c: Enhanced VR Presence, step 1 (the proof): built, and proven on the simulator

Board row RE8-107. Design `2026-12-05-enhanced-vr-presence-design.md`, plan `2026-12-05b-...-plan.md`. Fable, `/lm` claim,
the game on the OpenXR Simulator with VR Bench's robot hands (`tools/sim/puppet.py`), nobody in the headset.
Build **b206** (builds store: `Enhanced VR Presence/v0.1.0-b206`), installed. Kept log:
`~/visceral-kept-logs/re8-2026-12-05-2313-b206-evp-step-1-fly-puppet-move.txt`.

**Nothing here has been seen by Tefa yet, at the monitor or worn.** Every number below is from the simulator.

## 1. The fly camera: way 1 (the simulator's head) passes, with a mod switch

- **Without any switch the flown head drags things along** `[measured 2026-12-05, simulator]`:
  1. a head that jumps more than 25 cm in one frame is taken for a system recenter by `visceral_re8_origin.lua`
     (the standing origin is set to the head, the view snaps back: the world picture did not move at all);
  2. a head that moves is "the headset is worn": the same script sets the origin once more after 3 s;
  3. the lean fix measures the neck against the camera and asks the body up to 40 cm after it; the arms then reach
     their limit and the hands move (24 to 35 cm on a 78 cm flight).
- **The fly switch** (the app's `"fly": true` -> the plugin's bridge slot `S_FLY` 59 -> the scripts). While it is on:
  the room step and the loader's slide are left out (`B.room_step` returns true), `body_place` and the body turn's head
  direction are fed the head as it was when the switch went on, the lean fix holds what it asked, and the origin
  script sets nothing. The hands need nothing: they live in the room.
- **Result** `[verified-live 2026-12-05, simulator, n=2 flights + the circle]`: the camera flown to four places up to
  90 cm from home: hands, gun and magazine within 0.39 cm of where they were, body, left shoulder and neck 0.0 cm.
  With nothing flying the same readings wander 0.29 cm: that is the robot hand's own 2 mm wobble (`puppet.py` adds it
  so a controller never counts as asleep), not the camera.
- **THE PASS LINE** `[verified-live 2026-12-05, simulator, n=1 circle of 12 stops]`: the left hand docked on the LEMI's
  magazine (robot LG), the camera round it at 20 cm (19.8 to 20.2 cm measured), twelve stops, turning to face it:
  worst 0.30 cm for hands, gun and magazine (the wobble, see above; the hand against the gun 0.00), body, shoulder,
  neck 0.0 cm. The same from the app's own buttons ("Look at the gun", "round" twice): 0.04 cm, the camera 20.2 cm
  from the gun.
- Way 2 (our own camera override) was not needed and is not built.
- The simulator's head `[measured 2026-12-05]`: yaw 0 looks down -Z, positive yaw turns LEFT, positive pitch looks UP;
  its place and turn are in `runtime_status.json` beside the command file. Its picture file holds BOTH eyes side by
  side, each with its own slanted view: a thing straight ahead is in the right eye's half.
- Not looked at: flying far (rooms away), what the game stops drawing when the camera leaves the room, and the near
  clipping at 20 cm (the hand is cut open in the picture when the camera is that close and to the side).

## 2. Puppet mode in the mod (`native/src/puppet.h`)

- On only while the app says so: the app rewrites `evp.json` (data folder) twice a second; older than 2 s = the app
  is gone. `[verified-live 2026-12-05, n=1]` the app's process killed with the magazine in the puppet hand at frame
  60: 2 s later "puppet: off ... (the app is gone)", the magazine seated with its own rounds (4 before, 4 after).
- The hand's ONE entrance: `leftgrip.cpp` (the hand's place for the zones, the hand "as it came", the left grip) and
  `reload.cpp` (the grip, the hand that carries a magazine; the pull's controller through leftgrip) ask
  `puppet::` first; with puppet off they get the controller as before. The hand is drawn by one more ask to the joint
  writer, `Owner::Puppet`, after the reload's and the dock's.
- A puppet hand's "controller" (what the zones measure) is its target moved by the controller's own offset from a
  hand target, measured while puppet is off and kept (`puppet-learned.txt`): 5.6, -5.4, 2.2 cm in the target's axes
  `[measured 2026-12-05]`.
- **THE PROOF, puppet = real** `[verified-live 2026-12-05, simulator, n=1 pose]`: the robot's left hand in the
  magazine's zone, LG; then the robot hand parked 85 cm away and the puppet hand put on the pose the robot hand had
  (`"pose"`, the target in the gun's space), the app's LG:

  | | robot run | puppet run |
  |---|---|---|
  | log | `leftgrip: LG took the mag of the LEMI (the kept hold)` | the same line |
  | zone taken | mag (dock 4) | mag (dock 4) |
  | zone distances free, cm (slide, slide-left, mag, well) | 24.6, 22.1, 2.3, 8.1 | 24.6, 22.1, 2.3, 8.1 |
  | docked | 24.6, 22.1, 2.3, 8.2 | 24.6, 22.1, 2.3, 8.0 |
  | the hand's target on the gun | | 0.00 cm from the robot's |
  | the drawn hand against the gun | | 0.00 cm from the robot's |

- **What the first try of that proof found** (kept because it is a real limit): with the hand wall pushing, the
  distances were 6 cm apart. The robot's left hand was touching the right forearm, so the wall held the two hands
  3.3 cm apart; the wall stands down for a puppet hand ("puppet", like "docked"), so nothing pushed there. The table
  above is with `wall.txt` at "0 ..." (measures only) for both runs. **The hand wall does not act on a puppet hand
  yet**: it reads the arms as praydog's layer placed them, before the puppet's ask lands. Owed before Player
  Collision (step 3), where the wall's shapes are meant to be tuned on a puppet hand.
- Not built in step 1: a puppet RIGHT hand, a puppet hand at the pouch, finger poses on a puppet hand (the hand is
  open in the pictures).

## 3. The move: "Magazine insert" for the LEMI

- `tracks.json` (data folder, beside `zones.json`; per gun number), written by the app when missing, never written over:
  `"3046": {"mag-insert": {"steps": 60, "start": [-0.001, -0.115, -0.023], "end": [0, 0, 0]}}`: the magazine's place
  from its seat, metres, the gun's own axes. The start is one magazine length down the direction of the LEMI's tuned
  "well" zone `[inferred-static from zones.json; looked right in the pictures, n=1 look, not tuned by Tefa]`.
- The hand is where it holds that magazine: `reload::mag_hand_target` works it out from the hold the hand already has
  (`reload-learned.txt`) and the joint-against-target offset.
- The move's button: `"cmd": "take"` -> `reload::puppet_take`: the same state as after a pull-out (the rounds leave
  with the magazine, one stays in the chamber). LET GO -> `puppet_seat`: seated with its own rounds. While a move
  holds the magazine the well's own automatic last bit is off (the slider is the way in).
- `[verified-live 2026-12-05, simulator, n=1]` steps 0, 20, 40, 60 pictured from the gun's left side: the magazine
  in line under the grip at 0, home at 60, the left hand riding along; state "in the left hand" all the way.
- One stray line: when the move starts, the puppet hand at the mouth is inside the magazine's zone with LG just
  "pressed", so the dock takes it for one moment before the take releases it ("LG took the mag ..." then "let go").
  Harmless; to be tidied when moves get their own start pose.

## 4. The bare window (its own private repo `TefMeister/enhanced-vr-presence` since 2026-12-05 late, Tefa's yes to the name; until then `dev-archive/enhanced-vr-presence/` here; C#, the family's compiler and look)

- `build.bat` -> `dist\EnhancedVRPresence.exe`; `--selftest <folder>` (12 checks, a stand-in folder); `--quiet` opens
  without taking the keyboard. `kit\Json.cs` and `kit\Skin.cs` are copies from hand-poser-vr's kit. The five poser
  apps and their repos were not touched.
- MOVES: PUPPET, "Magazine insert", LET GO, FIRST, step back, step on, LAST, the slider 0 to 60, "Game left, app right".
  FLY CAMERA: FLY, a pad (hold and drag to look), W A S D Q E + Shift while the window is in front, "Look at the gun",
  "Look at the left hand" (20 cm), "round" left / right (a twelfth of the way), "Back into the head".
- FLY off flies the camera home FIRST and only then drops the switch (a head left away with the switch off would
  walk the body after it).
- Driven against the live game by posted clicks, never the real mouse `[verified-live 2026-12-05, n=1 each]`: every
  button above except the pad's drag and the keys, which nobody has tried.

## 5. Tools and lessons

- `tools/sim/evp.py` says what the app would say and reads the mod's state; `tools/sim/robot_boot_slot.sh N` loads
  slot N of the Load Game list (slot 1, "Village - Church", 2026-12-01, has the LEMI in hand; the autosave is the snow
  walk with empty hands).
- **A second copy of the game was started once** (mine): `close-game.ps1` did not run (script running is disabled
  on this PC; it needs `-ExecutionPolicy Bypass`), the install then refused, and the launch line started another copy
  on top. Both start scripts now refuse when `re8.exe` is running; the close script's header says how to call it.
- `reframework/autorun/visceral_re8_legs_probe.lua` is in the game folder and on no install list (the install
  script names it at every run). Left as found.

## Not established

- Nothing was seen by Tefa: the picture on the monitor, the pad and the keys in real use, whether 60 steps and this
  start pose are what he means by "the mouth of the well".
- Whether a value tuned on a puppet hand is the same when worn: the design's "worn check" for this step.
- Puppet = real was shown for ONE pose and the dock; the pull-out with B and the pouch were not compared.
