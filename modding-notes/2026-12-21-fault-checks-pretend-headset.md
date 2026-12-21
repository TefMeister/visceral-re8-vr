# 2026-12-21: the "fix written" fault rows checked on the pretend headset (b283 -> b284)

Hand-on window, Build PC, Opus, nobody at the PC. Tefa, 2026-12-21 morning: *"can we deal with these next? i don't have
access to headset just yet"*, then *"6 yes after Workshop has finished working on the optimizer"*. Village on the OpenXR
Simulator with VR Bench and the robot's hands (`puppet.py run`, `puppet.py hold village`); the Enhanced VR Presence app
(the copy built 2026-12-20 17:46, after 76a6b32) started minimised and pressed only by posted messages (evpdrive.py);
answers read from the REFramework log, `evp_state.json`, the data files and their hashes.

## The nine rows [verified-live 2026-12-21, simulator, n=1 each unless said]

| Row | Fault / ID | Result | What was seen |
| --- | --- | --- | --- |
| 1 | F-463 / RE8-165 | closed | nothing running, VR Bench made unable to switch on (its tool not found): `robot_boot_slot.sh` printed "NOT STARTED: VR Bench did not switch on", exit 4, no game; `evp_start.bat` the same, then "The game was not started", exit 1, no game. Its wrong first line ("No gun in hand after 10 minutes", plus an extra key press) fixed: only exit 3 means "in play, no gun yet". |
| 2 | F-356 / RE8-123 | closed | the double-click EVP start drives no menus (Tefa's keys, since 2026-12-13). The robot start loaded the NAMED save `church-lemi` (new `savelib.py`) twice [n=2]: in play with the LEMI both times; save slots unchanged by hash (only `data00-1.bin`, the game's system file, changes on every start); the folder copied away first. |
| 3 | F-433 / RE8-135 | half | GAME MENUS: the robot's hands stop (`puppet.py run` ends, stop=1) and come back on the next button. The keys half cannot be done by the robot: keys sent as window messages never reach the game (Esc as WM_KEYDOWN opened nothing; the simulator picture unchanged). On NEEDS-YOU.md. |
| 4 | F-440 / RE8-148 | closed | flying on, GAME MENUS: still flying, `cam_w` unchanged for 4.5 s; F3 then F3 again: home (fly off). The flying camera itself could not be moved first (its keys are real keys with the app in front), so this is the 2026-12-17 proof's shape again. |
| 5 | F-434 / RE8-138 | closed | Grip zones, the Magazine row clicked: it opened (its sliders) and the page stayed on Grip zones. |
| 6 | F-476 / RE8-176 | closed | Game tab: `collide.show` [switch] 0 -> 1 on +, stays 1 on +, -> 0 on -, stays 0; `collide.reach` (0.3..1.5) seven + presses stop at 1.5. |
| 7 | F-477 / RE8-177 | closed | on a COPY folder (`--game <copy>`; a mirror script copied the live `evp_state.json` in and the app's `evp.json` out, 20 x a second): LEMI magazine insert at key 14 (no pose file), Index knuckle curl moved: `LEMI @ magazine in hand @ 14.json` written; UNDO: gone, kept in `removed/`. The real `hand_poser` folder unchanged by hash (21 files); Tefa's pose diary untouched. |
| 8 | F-373 / RE8-134 | closed after b284 | b283: `wall.txt` kept `1 6.0 6.5 7.0 0` LF byte for byte, BUT `fingerwall.txt` (16 numbers installed, the bridge's table 18) grew by `1 0.5` after a set and a set back, and the builds check called it changed. b284 (`gamevalues.cpp write()`: an existing file is written with its own count, or up to the number set; a missing file gets all): reach 1 -> 1.1 -> 1.5 -> 1.0 -> 0.9 -> 1.0 kept 16 numbers, both files back byte for byte, the builds check silent. |
| 9 | F-443 / RE8-162 | closed | PLAY SLOW at 20 %, pressed again 4 s in: "slow shot over (FIRE pressed again): the time scale back to 1.00 (reads 1.00)"; PLAY SLOW and FIRE passed over the LEMI's 10-frame clips 5 and 4 ("not the shot, still waiting") and caught the 42-frame shot clips 1 and 2. |

8 of 9 closed, one half (F-433's keys, Tefa).

## Made this run

- `tools/sim/savelib.py`: Village's named saves (keep / list / put / hashes / same). The library sits beside the save
  folder, outside Steam's synced folder (`<userdata>/1196590/vr-named-saves/`). First name: `church-lemi` (Load Game slot 1
  of 2026-12-01: the typewriter house, the LEMI in hand, no enemies).
- `robot_boot_slot.sh <name>`: puts the named save into slot 1 and loads slot 1; keeps the save folder's hashes in
  `__pycache__/saves_before.json` (`savelib.py same` afterwards).
- `evp_start.bat`: the refusal says one thing once.
- `evpdrive.py`: the app is titled "Enhanced Virtual Presence" now; the driver looks for "Enhanced V".
- b284 (RE8-134): the value writer keeps an older file's count.

## Mistake of mine, put right

A first Game tab helper took a neighbouring row's + button in the narrow (minimised) layout: one finger air value went
2 -> 15 mm and reach to 0.7 for about a minute. The file was put back byte for byte from its known text and checked by
hash; the helper now never looks past the next row's name.

## Still odd

- Every close crashed on the way out at `re8.exe+0x4BCD803` again (b284, after `close-game.sh`): F-500, with Gold
  Digger's note of 2026-12-20 (69 dumps).
- No player health read was found for the death watch (`app.PropsManager:get_Player()` has `app.HitController` with no
  readable hit points); the watch was the log (game over / dead / exception) and the game's process. KNOWN.md, tool ideas.
