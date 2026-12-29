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
