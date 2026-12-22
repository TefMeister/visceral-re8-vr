# 2026-12-22 reader: RE8-233, buttons: menu tap = map, hold = pause; crouch on a held right stick, as the old build (b133-b135) had them

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = our changes inside praydog's `dev-archive/native/lua/re8_vr.lua` (lines 257-273, 392-403, 548-552,
584-606, 623-657) and the bindings file `dev-archive/native/bindings/_interaction_profiles_oculus_touch_controller.json`
(+ its `README.md`). There is no C++ for this feature (`menukey.cpp` is something else: it presses Insert to open
REFramework's own menu). Rebuild 2 = `dev-archive/rebuild2/lua/re8_vr.lua` (praydog's file as shipped with nightly
01451 + our dated VISCERAL lines).
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. Tefa's words

- The shared Visceral layout, 2026-11-14: "menu tap = journal / objectives (the game's map or file screen); menu held
  0.3 s = pause" (quoted at old `re8_vr.lua:623-624`); 2026-11-15: "the shared layout everywhere, where the functions
  apply" (`:271-272`).
- Crouch, 2026-11-16: "RS down for 0.2 sec" (`:264`).
- The turn's dead zone, 2026-11-15: "turning left and right must start from more of a middle line, right now if i
  wanted to crouch down with RS down for 0.2 seconds, even the slightest bit of RS pulled back and slightly to the
  side, ethan already starts turning" (`:392-394`).

## 1. Where praydog's script hands buttons to the game

`update_pad_device(device)` in `re8_vr.lua`, run from the game's `HIDPadManager.doUpdate` ("BEFORE UpdateHID syncs
the controllers, so the button is read one frame late (harmless)", `:629-630`). It reads the VR actions
(`vrmod:is_action_active(action, joystick)`), builds a `via.hid.GamePadButton` bit mask `cur_button` and writes it
with `device:call("set_Button", ...)` and `set_ButtonDown`; the sticks with `set_AxisL`, `set_RawAxisR`, `set_AxisR`.
The buttons used here: `CLeft` = the game's map button (praydog's "minimap"), `CRight` = pause, `RStickPush` = the
game's crouch (its R3, a TOGGLE).

## 2. What the old changes did, step by step

**(a) The menu button, b134** (`:623-657`; state in the table `vz_pad`, `:259-268`, "Fields, not new locals: this chunk
is near Lua's 200-locals limit"):
1. **The binding first.** The Quest MENU button (left controller) was bound to REFramework's `systembutton`:
   REFramework's own OpenXR code turns its PRESS into "handle pause", and the scope mod's
   `re8_vrz_scope_sounds_menu.lua` then pressed `CRight` at once; "nothing in Lua could see the button itself". So
   the bindings file sends `/user/hand/left/input/menu/click` to the otherwise unused LEFT `heal` action
   (bindings json `:68-69`), and the script reads `vrmod:is_action_active(action_heal, left_joystick)`. The healing
   line was changed to read the RIGHT `heal` only (`:548-552`). "Without the new binding menu_now stays false and the
   old pause runs as before."
2. **Pressed:** the time is kept, "fired" cleared.
3. **Still held after `MENU_HOLD_S` 0.3 s:** fired; `CRight` is pressed for `PAUSE_FRAMES` 2 pad updates ("the scope
   mod's menu fix uses 2, worn 2026-09-27"); log "menu button: held 0.3 s -> pause (CRight)".
4. **Let go before that:** `CLeft` is pressed for `MAP_FRAMES` 6 pad updates ("RE2 / RE3 use 6 for their map pulse");
   log "menu button: tap (N s) -> map / files (CLeft)".
5. `rawset(_G, "__visceral_menu_owner", true)` (`:269`): the scope mod's left-menu fix then "only swallows the pause
   signal". The first try paused twice on a hold (the scope fix and ours): "cured by the owner switch".

**(b) Crouch, b133 then b135** (`:584-606`):
1. b133 (the shared layout): the right stick CLICK no longer reaches the game: `RS_CLICK_TO_GAME = false`
   (`:270-273`: "crouch is right stick DOWN (held), the right stick CLICK is the dodge, and Village has no dodge").
2. b135: the right stick's y at or below `-CROUCH_AT` 0.7, held for `CROUCH_HOLD_S` 0.2 s: `RStickPush` is pressed for
   `CROUCH_FRAMES` 3 pad updates, ONCE per hold (the game toggles; the stick must come back up before the next one);
   log "right stick held down 0.2 s -> crouch (the game's R3)".

**(c) The turn's dead zone, b134/b135** (`:392-403`): the right stick's sideways value turns the view only past
`RS_TURN_DEAD` 0.35 (rescaled from there to 1), and not at all while the stick is pushed more up / down than sideways;
its up / down is untouched. Without it the crouch hold turned the view.

**(d) Related, same place, not this row:** the left thumb rest as the D-pad's modifier (the bindings file's second
change: `minimap` = `/user/hand/left/input/thumbrest/touch`, json `:80-81`; README: Tefa 2026-10-24 "change d-pad to
left thumb rest + right stick up, down, left, right"). With it the old script reads `is_minimap_active` from the RIGHT
controller only (`:489`).

## 3. What was seen

- b134, simulator + VR Bench: "tap opened the map, tap closed it, a 0.6 s hold opened the pause menu and it stayed
  open" `[reported, verified-live 2026-11-15, n=1 each]`
  (`modding-notes/2026-11-15c-second-shell-and-b133-on-the-simulator.md:20-22`).
- "Not known: whether Virtual Desktop passes a single tap of the left menu button (a 2026-09-27 note says it claims
  double presses and holds)" (the same lines) `[reported]`. Tefa wore b134 the next day (his list of 2026-11-16 is
  about other items); **I found no line that says the menu tap or the stick crouch worked or failed in the headset**
  `[inferred-static: absence]`.
- "the files to be confirmed as a tab of that screen" (`:628`): never confirmed in the files.

## 4. What rebuild 2 has today

- `rebuild2/lua/re8_vr.lua` is praydog's file with a handful of our lines (the hand offsets fix, the walk following
  the head, Rose, the camera glide, room steps, today's `__visceral_block_fire` / `__visceral_block_aim`, the rumble).
  **None of (a)-(d) is in it** `[inferred-static]`:
  - `:428` healing reads BOTH `heal` actions;
  - `:456-458` the right stick click goes straight to `RStickPush` (so the click crouches, the stock behaviour);
  - `:368` `is_minimap_active` reads both controllers; `:464-466` it presses `CLeft`;
  - `:468-471` `should_handle_pause` is honoured for RE7 only: in Village the pause is whatever REFramework's native
    side does with `systembutton`.
- **No bindings file is installed by rebuild 2**: `tools/files.txt` lists no `_interaction_profiles_...json`
  `[inferred-static]`. So the menu button is REFramework's built-in `systembutton` and the thumb rest is unbound.
- The plugin already takes buttons out of the game's hands through the bridge: slot 64 `S_BLOCK_FIRE` and 65
  `S_BLOCK_AIM` -> `__visceral_block_fire` / `__visceral_block_aim` (`visceral_re8_bridge.lua:123-125`,
  `re8_vr.lua:370, 381`). And it reads the buttons: bridge slots 40-49 (grips, triggers, X, Y, A, B) and 58
  `S_R_STICK_CLICK`.

## 5. What the port is, and what to settle first

**It stays in praydog's script** for the part that presses the game's pad buttons: only `update_pad_device` can add
`CLeft` / `CRight` / `RStickPush` to the mask the game reads (the design note's item 18 lists these as "today inside
our re8_vr.lua changes and the bridge"; item 49: put back ONLY the changes a ticked feature needs, each marked with
its date). The rebuild-2 split, by the pattern of `__visceral_block_fire` `[my suggestion]`:
- the TIMING (tap against hold, the stick's hold, once per hold) in the plugin, on the bridge's button readings, as a
  small part with a tuning file (0.3 s, 0.2 s, 0.7, 0.35, 6 / 2 / 3 pad updates);
- the plugin writes "press map / pause / crouch for N updates" into bridge slots; the script only ORs the bits and,
  for the dead zone, takes a "turn scale" from the plugin.
  Needed first: the bridge does not carry the MENU button or the right stick's AXES today (slots 14-15 are the LEFT
  stick as handed to the game; 58 is the right stick's click) `[inferred-static, bridge.h:16-58]`: two or three new
  slots, written by `visceral_re8_bridge.lua`.
- or simply the old ~60 lines put back into `re8_vr.lua` with dated VISCERAL marks (the smallest change; it is
  praydog's layer, where the design note says such lines live).

To settle before building:
1. **The bindings file must be installed**, or the menu button never reaches a script (section 2a.1). It goes NEXT TO
   THE GAME'S EXE, not under `reframework/`: a new kind of line for `tools/files.txt` / `install.sh`, with an undo
   (delete it and REFramework is back on its built-in bindings). Check the file against the REFramework nightly rebuild
   2 runs on: it "lists every built-in binding" of the build it was written for (`OpenXR.hpp` `s_bindings_map`); a
   newer nightly may have added actions, and a list that misses one would unbind it `[hypothesis]`.
2. **The scope mod's menu fix** (`re8_vrz_scope_sounds_menu.lua`) is not part of rebuild 2's install; if it is not
   there, nothing presses pause on `systembutton` except REFramework itself, and `__visceral_menu_owner` has no
   reader. Find out what pauses Village in rebuild 2 today before moving the button (one robot press of the menu
   button and the log).
3. **The right stick's click and B have newer jobs in Tefa's universal layout** (2026-12-17, after b135): the right
   stick press = dash, B held 0.25 s = the weapon wheel; and the tablets (RE8-246) move B's short press to
   release-before-0.25 s. b133 already took the click away from the game for that reason. The crouch on the held
   stick is the same in both layouts; only confirm that the click stays dead in Village (no dodge) or becomes
   something.
4. **The thumb rest D-pad** (d) is tied to the quick-slot cross, which the tablets replace: probably NOT to bring back;
   if the bindings file is installed for the menu button, its `minimap` = thumb rest line still changes what
   `is_minimap_active` means (rebuild 2 reads it on both controllers, `:368`): either drop that line from the file or
   port the old `:489` change with it.
5. **While a menu is open** the game uses the right stick itself (map scrolling): the old code ran the crouch timer
   always. A hold while the map is open would toggle crouch behind the menu `[inferred-static]`: gate it on "in play".

## 6. Proof on the robot

The old proof, repeated: a 0.1 s press of the menu button -> the log's "tap -> map" line and the map on screen
(State-o-matiC's verdict), a second tap closes it; a 0.6 s hold -> "held 0.3 s -> pause" and the pause menu, once (not
twice); the right stick held down 0.3 s -> one "crouch" line and the camera lower, held on: no second line;
the stick pulled down and 0.2 sideways: no turn. VR Bench's menu button is its own input: check first that it reaches
the `heal` action at all with the bindings file in (the note's open point about Virtual Desktop is the real headset's
version of the same question, and only Tefa's press answers that one).
