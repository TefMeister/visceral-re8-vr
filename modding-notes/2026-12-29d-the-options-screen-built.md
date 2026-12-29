# 2026-12-29d: the VR options screen built (RE8-234), smoothing for melee, throwables and bare hands (RE8-359), a look Tefa can paint (RE8-360)

Build PC, Opus, /pd, 12:34 on. The design and Tefa's words: note 2026-12-29c, section 7. Tefa: "go".

## 1. What stands now

| Piece | Where | Tag |
| --- | --- | --- |
| The one table: which settings, their file and line, their scale, where everything stands on the sheet | `native/src/optionslist.h` | read by the code AND by the picture maker |
| The rules: sticks, steps, places | `native/src/optionsmath.h` | [verified-numerically], optionstest 121 checks |
| The settings files read and written: one number changed, every other byte as it was | `native/src/optionsfile.cpp` | [verified-numerically], through real files, read back the parts' own way |
| The screen | `native/src/options.cpp` | see section 4 |
| The look | `tools/art/options_skin/*.png`, `look.txt`; maker `tools/art/options_pictures.py` | made files read back; previews in `models/options/` |
| RE8-359 | `smoothmath.h`, `smoothgate.cpp`, `lua/visceral_re8_smooth.lua` | [verified-numerically], see section 4 |

## 2. Where the build differs from the design note, and why

- **Not a picture per row but ONE picture and ONE model for all plates** (`visceral/options.mesh`, 43 parts today, 96 at most): a piece shows a plate by
  switching mesh parts, as the ammo digits on the weapon cards do. The list's other pages and the lit look come at once, 30 pieces do for any number of
  settings, and only two picture files load. Room for about 45 settings; then a second model (a static_assert says so).
- **The word not chosen (Off / On) is faint, as in the picture Tefa approved:** an on / off row has four plates for it.
- **How the pause menu is known:** `lua/re8_vr.lua` sees each of the game's screens by its name as it is drawn; "GUIPause" drawn in the last 0.25 s =
  `bridge::S_PAUSE_UP`. (`exclusiveArrayLastIndex` is 1 for the case and the typewriter too.)
- **The game gets nothing while it is up:** `bridge::S_OPTIONS`; re8_vr.lua zeroes both sticks and hands over no button, until the closing button is let
  go. The pause menu's first line is Restart: a leaked A there would be the worst thing this screen could do.
- `build.sh` refuses a table the pictures were not made from (`options_pictures.py check`).

## 3. RE8-359: what the three switches do

Off (as they start) = exactly as before. On: that kind of thing in the RIGHT hand is smoothed with the right hand's own number; "bare hands" also
smooths the FREE left hand with the left hand's number. The left hand stays raw while it has anything to do: on the gun, a magazine, a shell or a round
in it, the rifle or the Wolfsbane carried by it, the game's own reload. The med bottle and anything no list names stay raw. The strength being the hand's
own slider is my pick, not Tefa's words.

## 4. The robot run (pretend headset, church save, 12:51 on)

`tools/sim/optround.py` (new: play / rows / pause / bare, pictures into a folder). What it found and what was done:

| Seen | Tag | Done |
| --- | --- | --- |
| **Y in the pause menu opens it, the pieces draw and the sticks work while the game is paused**: way (a) of the design stands | [verified-live 2026-12-29, simulator, n=4 openings over 3 starts] | the fallback (both sticks) is not needed |
| All 11 settings: one step and back, the file says it, every other byte stands, **the part's own log line follows** | [verified-live, simulator, n=2 steps each] | |
| The game's dark pause page is drawn OVER our screen | [verified-live, n=1] | while ours is up `on_pre_gui_draw_element` (re8_vr.lua) draws none of the game's flat pages; the hook still sees "GUIPause" each frame, so we still know the pause is on |
| B, which shuts it, dropped the magazine | [verified-live, n=2] | see F-777 below |
| Glow 1 (the weapon cards') = dark grey in the dim room | [measured live: sheet 52 / 76 / 125 / 190 / 232 of 255 at glow 1 / 8 / 30 / 80 / 200] | 60; one line in `options_skin/look.txt` |
| Melee, a bomb, bare hands: raw with the switch off, smoothed with it on; the free left hand too | [verified-live, n=1 each] | |

**F-777, an old fault found on the way:** B pressed in ANY of the game's screens dropped the magazine behind it. `bbutton::managing()` was false there, and
its readers (reload, breech, gateload) take the raw button when nobody manages it: DC-005's fix of 2026-12-25 opened that door itself. Now it is "managed and
silent" while a screen of the game's or ours is up, and a B that was already down as play comes back is nobody's.

**The weapon cards are probably too dim now** `[inferred]`: they have glow 1 and were approved at the game's brightness of EV 4.0; since b324 the brightness is
held at EV 6.4, about five times darker for a thing that shines by itself. Same cure (card_files.py --glow), Tefa's eye on it: row RE8-246.

## 5. Not established

- How sharp the small words are in the real headset (the simulator's window shows about 19 points a degree, a Quest 3 about 25).
- A wall nearer than 75 cm hides part of it, as it does the weapon cards. No cure built.
- Whether the plates' 1.5 mm steps flicker in the headset (not seen in the pictures).

## 6. The end of the run (13:07 to 13:20, build b325 = library b319)

- The queue: bhold, tabletpick, trip, steerround F2, accround, optround (65 checks), magseen LEMI: all PASS `[verified-live 2026-12-29, simulator, n=1 each]`.
- With "bare hands" on, the drawn hands wander 0.41 / 0.44 mm instead of 1.31 / 1.43 mm under the robot's 2 mm, 6 Hz tremble (strength 4) `[measured, n=1]`.
- Game closed by its own quit, probe out, robot and VR Bench off, the save slots unchanged (only the game's system file, as at every start), the settings files put back.
- Not worn by Tefa: look 9 of RE8-285's row. The full suite was not run (one change of a central part, bbutton: its own checks and the reload's drawn magazine were).
