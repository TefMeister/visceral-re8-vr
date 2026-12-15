# 2026-12-16: HANDS UP, the robot's hands that never reached the game, PLAY SLOW's kick, the camera row (to do)

Build PC, `/ms`, Opus, 2026-12-15 23:45 to 2026-12-16 00:4x. Tefa at the monitor on the simulator. Stopped early (usage);
the fixes below are logged to continue the next day.

## What happened

- **The simulator's size** was 3840x3552 per eye again (the Dream Air size of F-435). Tefa changed it himself in the
  simulator's settings.json.
- **The robot's hands hung down** after the restart. Cause `[measured]`: VR Bench was off (no `enabled` file; its log's last
  "on" was 19:14 for another game). The EVP test icon's `vrbench.py start` was refused by the clash guard because this
  /ms session's `live` lock was taken for ALL games (project "all"), and `robot_boot_slot.sh` started the game anyway.
  Fixes: `robot_boot_slot.sh` stops with a plain line when VR Bench is not on, `evp_start.bat` stops when the game was not
  started (F-463, written); the lock itself is Lanes fault F-462 (waits for the fix round). VR Bench switched on by hand
  from this session; after Tefa's restart the hands were up: "9 yes".
- **RE8-168 HANDS UP** (EVP, status line right end, built in `dist`): writes THE gun hold through `puppet.py hold <game>`,
  lets go of every button, starts `puppet.py run` if none runs (WMI), says when VR Bench is off. First placed on the top
  row by narrowing the other buttons: they no longer read ("Look...", Tefa's picture), so it moved and the widths came
  back. Tefa: "i didn't see it, it moved" (asked to find it at the status line's right end). Tefa: the hands "lose it
  sometimes"; the cause is not known yet.
- **RE8-129 CLOSED**: "21 yes" (the muzzle flash is seen together with the slide and the hands during PLAY SLOW).
- **F-443 / RE8-162 on b239** (Tefa): "18 first one was quick, all the others were slow", "20 looks like it" (full speed
  after), "19 not sure, i think they don't align", "play slow still has that jitter in the beginning for the whole arm and
  gun". The log `[measured]`:
  - the two slow shots at 16 % logged "the time scale was 1.00, now reads 2.00" (00:28:25, 00:28:29): the game ran at
    double speed (the "quick" one); every 5 % shot read 0.05.
  - in EVERY slow shot the kick logged "the shot is over" 0.1-0.3 s after the slow start, while the shot's clip ran
    about 13 s at 5 %: the kick played at the start, unslowed = the jitter at the beginning, and not with the flash.
  - FIRE (held) shots log the kick at 0.0 cm: held on frame 0, the kick shows only when the slider steps frames 1-10.
- **Built, NOT installed** (`native/build/Release/visceral_re8.dll`, sha256 6039ece9...): `fireclip::shot()` answers
  true for the whole PLAY SLOW shot with the slowed clip's own frame, so the kick follows the slowed shot; one log line a
  second into each slow shot says what the time scale reads then. Scans clean, math/wall/ease tests pass.
- Tefa asked (17): does FIRE play just the fire animation, without the recoil? Answer to give: FIRE holds the shot on
  its first frame and the main slider steps it; the kick is there, by frame (the built-in one peaks at frame 2, gone by
  10), so at frame 0 nothing moves.
- Tefa ran out of bullets testing (RE8-167).

## To do, in order

1. Install the built mod (game closed: `rebuild2/tools/build.sh --install`, then `builds.py snap`), Tefa: PLAY SLOW at
   16 % and at 5 %, several times: no jitter at the start, the kick with the flash; read the new "a second into the slow
   shot" line (does 16 % read 2.00 again? then set it again a frame later, or find who sets 2.00).
2. RE8-166, the camera row (Tefa: "10 yes please!" to the design): a row of its own under the top row (CAM_Y 62, the tabs
   to 94, TIMELINE_Y 126, CH +32): Look at Gun / Left hand / Right hand / Magazine / Open zone (`state.GunW`, `LHandW`,
   `RHandW`, `MagW`, the open zone from `state.Zones` by `zonePicked`), from Your left / Your right / Above / Facing you /
   Behind you (the home yaw of the fly camera, not the gun's own sides), 20 / 40 / 80 cm, GO (turns FLY on if off), orbit
   ◀ ▶ ▲ ▼, To Ethan's eyes; each pick says in the status line where the camera WILL go ("40 cm to your left of the gun,
   looking at it"). Widths from the text (`TextRenderer.MeasureText` + margin), never fixed small. Old Look: gun / Look:
   hand / ◀ ▶ / To head leave the top row; `Face.cs` flyStrip and the refresh's Enabled lines follow. Plan written,
   nothing coded.
3. RE8-167: ask Tefa whether the magazine should stay topped up while EVP is open (it would hide empty-gun reloads).
4. RE8-168: find why the hands "lose it" (ask what was done just before).
5. The builds check: add `re2_fw_config.txt`, `reframework/data/optimizer/live.json`,
   `reframework/data/visceral_re8/puppet-learned.txt` (written by the game / the Optimizer / the robot) to the skip list.
6. Drain the two inbox files (2026-11-28 Gold Digger, 2026-12-12 /gr REFramework nightly) into the dossier.
7. The 2026-12-13 test list from test 5 (RE8-132), test 9 with the Collision tab explained first (RE8-164 note only), then
   RE8-140 / RE8-136 owed, RE8-160 weapon holsters.
