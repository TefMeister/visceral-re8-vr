# 2026-12-22 reader: RE8-232, the ammo counter on the right hand, as the old build (b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/ammo_hud.cpp` (516 lines), `ammo_hud.h`; the "keep-right refresh" in
`dev-archive/native/lua/visceral_re8_bridge.lua:337-380`; the source it was ported from,
`dev-archive/original-lua/autorun/re8_vr_ammo_hud.lua` (Andyalpa's Hands Off pack, 1,410 lines, credit: Andyalpa).
Rebuild 2 = `dev-archive/rebuild2/`. Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a
note says it was measured, worn or run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. What it is, and the warning that comes with it

The game's OWN remaining-ammo counter (the flat HUD's number) is kept open, switched to a world-space view and its
transform written every frame at the right hand. `ammo_hud.cpp` says of itself: "A line-for-line port of
re8_vr_ammo_hud.lua" (`:1-2`), moved into the plugin on 2026-10-19.

**This feature is tied to two crash findings. Read these before any code:**
- 2026-10-22: the game crashed in `app.GUIDriver.updateRequestOrder` on a broken `List<app.GUIRequest>` after the
  counter's `order.show(true)` calls: the raw call passed `true` where an `app.GUIRequest.Parameter` object was
  expected, every 2 s (`ammo_hud.cpp:281-286`) `[reported]`.
- 2026-11-25, the crash at `re8.exe+0x4151C23` (two dumps): "most likely ours, through the ammo counter's keep-right
  refresh in `visceral_re8_bridge.lua` (three 'order' calls every 2.0 s in play since 2026-11-11, each of which makes
  the game queue a request)", tagged `[hypothesis]`, "Not proven"
  (`modding-notes/2026-11-25c-the-crash-at-4151c23-read-from-the-dumps.md:14-18, 68-81`) `[reported]`.
- The rebuild's design note therefore says: "REWRITE `ammo_hud`: the counter at the right hand. No 'order' calls and no
  2-s refresh (the 25c suspect); brought up to date on a shot, a magazine or round going in, a gun change"
  (`modding-notes/2026-11-25d-clean-rebuild-2-design.md:94`, item 23) `[reported]`. The request gate (`gate.h`) exists
  because of that crash reading.

## 1. The game objects it touched

| what | name |
| --- | --- |
| the GUI manager | managed singleton `app.GUIManager`; `get_guiHandles` (a list: `get_Count`, `get_Item`), each handle's `get_driver`; fallback `findGUI(1927694450)` (`ETHAN_REMAIN_AMMO_HASH`) -> `get_driver` |
| the counter's driver | type `app.GUIRemainAmmo` or `app.GUIPl4000RemainAmmo` (the second: another playable character's `[hypothesis from the name]`) |
| on the driver | `get_GameObject` (named `GUIRemainAmmo` / `GUIPl4000RemainAmmo`), `get_selfGUIController` -> `get_Component` (the `via.gui.GUI`), `get_drawSuspend`, `get_displayTimer`, `get_isDrawSelf`, `setViewDrawState(bool)`, `set_drawSuspend`, `set_updateSuspend`, `set_displayTimer(float)`, `applyToUI()`, `reset()`; the fields `<drawSuspend>k__BackingField`, `<updateSuspend>k__BackingField`, `<displayTimer>k__BackingField` written directly |
| on the GameObject | `set_DrawSelf`, `set_UpdateSelf`, `set_Draw`, `set_Update`, `get_Draw`, `get_Transform` |
| on the `via.gui.GUI` | `set_Enabled`, `get_View`; on the view: `set_ViewType(1)` (world), `set_Overlay(true)`, `set_Detonemap(true)`, `set_DepthTest(true)`, `get_ScreenSize`, `get_Child` / `get_Next` (each child `set_Position` to half the screen size, so the panel is centred on its transform) |
| the transform | **its world matrix written in place at offset +0x80** (four rows of four floats: the three axes times the scale, then the position; `apply_xform()`, `:352-360`: "the Lua wrote the same four rows at 0x80..0xB0") |
| the order (bridge script, not the plugin) | `app.GUIRemainAmmoOrder`: `cancelHide`, `showRemainAmmo(mode, item)`, `updateRemainAmmo(System.Boolean isEnable)` (`visceral_re8_bridge.lua:355-362`): the 2-s refresh, the crash suspect |

## 2. What the old code did, step by step

Settings: `reframework/data/re8_vr/re8_vr_ammo_hud.json` (Andyalpa's file, written by his menu script; its change
time checked twice a second). Defaults (`Cfg`, `:26-36`): display "weapon" (or "default" = leave the game's counter
alone, "off" = hidden), `keep_open` true, `force_open_interval_s` 2.0, `set_world_view` true, **offset from the right
hand: right 0.04 m, up -0.02 m, forward 0.08 m**, turn yaw / pitch / roll 0, **scale 0.55**, `poll_s` 0.35.

**Every frame** (`frame()`, UpdateBehavior pre, `:386-487`):
1. The status number goes to the bridge for the menu. Nothing more while the mod's master switch is off.
2. **Which weapon** (`classify()`, `:124-141`): not in "weapon" mode, or bare hands (the holster script's flag) =
   hide; no weapon object = UNKNOWN; a weapon whose type is (a child of) `app.WeaponMeleeCore` or
   `app.WeaponThrowableCore`, or whose id is `Hand`, holds `BareHand`, or is `ri3022_Inventory` / `ri3044_Inventory`
   (the knives) = hide; anything else = a gun = show.
3. **Menus** (`blocking_menu()`, `:104`): the holster script's "interaction blocked" flag, or one of the pause GUIs
   drawn in the last 0.5 s (their GameObject names: `GUIPause`, `GUIInventoryMenu`, `GUISaveLoad`, `GUIInventory`,
   `GUIInventoryTreasure`, `GUIInventoryCraft`, `GUIInventoryKeyItem`, `GUIMainMenu`, `GUIDialog`; `:489-494`). While
   blocking the counter is neither moved nor hidden ("menu freeze"), and what was shown before the menu is remembered.
4. **Show or not, with graces:** a gun = show; UNKNOWN = show for 0.40 s after the last gun (a weapon swap); melee
   after a gun = 0.12 s more.
5. **"Recover"** (`recover()`, `:296-323`; `schedule_recover()`): drop every kept object, find the driver again, call
   its `reset()`, find again, then force it open. Scheduled 0.25 s after the headset comes back, 0.10 s after the
   counter starts to show, 0.35 s after a menu closes, 0.05 s when the driver cannot be found while it should show and
   nothing drew for 1.25 s, and by a draw watchdog (shown but not drawn for 1.25 s; fewer than 5 draws or 0.85 s
   without one since it was scheduled). Not more often than every 1.25 s unless forced.
6. **Find the driver** every `poll_s` 0.35 s (`resolve()`, `:182-213`).
7. **Shown:** `keep_drawn()` (`:250-268`) EVERY frame: `setViewDrawState(true)`, both suspends false, the display
   timer set to 30 s (by setter and by writing the backing fields), the GUI component enabled, the GameObject's four
   draw / update flags on, `applyToUI()`. "Village's get_isDrawSelf stays false even when shown: always clear suspend
   / timer first" (`:276`). `force_open()` at most every 2 s (sooner when nothing drew for 1 s) switches the view to
   world again and repeats `keep_drawn()`; its body says the Lua's `cancelHide / show / showRemainAmmo` order calls
   "failed quietly every time" in Lua and are left out of the port (`:280-287`).
8. **Place it** (`tick_attach()`, `:361-367`): the right hand = the right arm IK's `Target` pose (fallback: praydog's
   last right-hand position with the controller's turn); position = hand + hand's turn * (0.04, -0.02, 0.08); turn =
   hand's turn * the file's euler; the matrix written.

**Every GUI element before it is drawn** (`pre_gui_draw()`, REFramework's `on_pre_gui_draw_element`, `:489-514`): notes
the pause GUIs' time; for the counter's own element: "off" = not drawn; in weapon mode not drawn while it should be
hidden, a menu blocks or a recover is pending; otherwise the world view is ensured and **the matrix is written AGAIN
right before the draw** (this is the write that actually lands; it also counts draws for the watchdog).

**The bridge script's refresh** (not in the plugin): after every gun change and every `HUD_KEEP_S` 2.0 s with a gun
out, the three order calls of the table above. Added 2026-11-11 as the "counter shows zero until a shot" fix.

## 3. What is written about how it went

- It worked well enough to be Tefa's normal counter from October on; the weapon-by-weapon check of 2026-11-23 has
  "ammo counter" as one of its six checks per gun (`modding-notes/2026-11-23-every-gun-check-and-dev-guns.md:3`).
- Faults on record: the two crashes above; "counter shows zero until a shot" (2026-11-11, the reason for the refresh).
- On REBUILD 2 (where none of this is installed), Tefa, wearing b203/b205, 2026-12-02: "something is going on with
  the ammo counter". "Not looked at" (`modding-notes/2026-12-02-b203-...md:166`) `[reported]`. So what the counter does
  today in rebuild 2 is not known from the files.

## 4. What rebuild 2 already has

- **No counter part.** Andyalpa's `re8_vr_ammo_hud.lua` is not installed (`rebuild2/lua/` holds eight files, none of
  his); nothing in `native/src` names `GUIRemainAmmo` `[inferred-static]`. The counter is whatever praydog's VR layer
  does with the game's HUD.
- **The count is brought up to date at the right moments already:** `ammo::tell_display()` (`ammo.cpp:102-105`): the
  gun core's `ReloadHandler` delegate is invoked, always inside a `gate::Kind::Reload` request, after every change to
  the rounds (`reload.cpp`, `rack.cpp:42, :123`, `shells.cpp:168`). That is the design note's "brought up to date on
  ... a magazine or round going in", with no order call `[inferred-static]`. Whether `ReloadHandler` alone refreshes
  the on-screen number in every case is not proven in the files (the old "shows zero until a shot" fault was on b178's
  different path).
- **A GUI element placed from the plugin, the rule-8 way:** `quickcross.cpp` (RE8-220, today): a hook on
  `app.GUIQuickEquip.onLateUpdate` "only remembers the cross and the time"; the moving is done at PrepareRendering
  post through `jointwriter::place_gui_now(gui_element, x, y)` (`jointwriter.h:88-90`). That one is a SCREEN place
  (x, y of the 1920 x 1080 GUI), not a world transform. Note for planning: the session's own plan says
  `quickcross.cpp` and `place_gui_now` "come out" with the weapon tablets (RE8-246).
- **The right hand's place:** the right hand IK and its target (`leftgrip::ik_*`, `kick.cpp`), the gun's transform
  (`gun::now().transform`), and after the flush the drawn joints.
- **Gun or not:** `gun::now().core != nullptr` (the same fact as the old melee test, the other way round).
- **Menus:** praydog's `re8_vr.lua:2525-2540` `re8_inventory_names` (the same GUI names plus more) already decides
  "a menu is open" in the script; the bridge can hand that over as one slot.
- **The pool** (`pool.cpp`, rule 4) makes our own objects once; it has no text or flat panel yet (the tablets'
  groundwork note says the same).

## 5. What the port has to decide before it is built (the old design cannot be copied)

Three things in the old code break rebuild 2's rules as written `[my reading]`:
1. **Writing a transform's matrix bytes at +0x80** from two places a frame, one of them a draw callback: every position
   setter must live in `jointwriter` (rules 2-3) and nothing of ours writes at draw time.
2. **`keep_drawn()` every frame**: eleven setter calls and three field writes on a game GUI driver per frame, and
   `reset()` on it in every recover. These change the game's GUI state from outside its own update: the family of
   thing the gate was made for, even though none of them is an "order".
3. **The recover machine** (six reasons, a watchdog): it exists because the first two fight the game.

Two shapes for Tefa to choose between (one picture each would settle it):
- **A. The game's counter, moved (the old look).** Kept as small as possible: hook the counter driver's own late
  update (as `quickcross.cpp` hooks `app.GUIQuickEquip.onLateUpdate`: the hook only remembers the object and the
  time), set the view to world ONCE per driver object, and place its transform once a frame at PrepareRendering post
  through a `jointwriter` call (a transform place, like `ask_transform` for our own objects, but on a game object: a
  new, named exception). Keep-open by the display timer only, asked through the gate when the gun changes or the
  count changes, never per frame. Risk: the same object the two crashes went through.
- **B. Our own counter (new).** The number drawn by us on or beside the gun: pool objects (digits as small quads or
  cube digits), fed by `ammo::loaded()` / `ammo::carried()`, placed like any pool object; the game's own counter
  hidden or left on the flat HUD. No game GUI object is touched in play, so no crash family; but the pool has no
  text yet, and it will not look like the game's font. (The same building block the weapon tablets need.)

Either way, from the old file these carry over unchanged: the place (right 0.04, up -0.02, forward 0.08 m from the
hand, scale 0.55, as first numbers in a tuning file the app can write), hidden with a knife or bare hands, frozen
while a menu is open, a 0.40 s grace over a weapon swap.

## 6. Proof on the robot

- The number itself: fire one, read the log's count and take the 360 view picture of the right hand: the digits must
  match `ammo::loaded()` after a shot, a magazine in, a rack (b292: the count is 0 while the rack is due, by design),
  a shell in, a gun change.
- Draw a knife: gone; open the inventory and close it: back within half a second.
- A soak: ten minutes of play with gun changes every few seconds and the log grepped for "Exception occurred" and
  the gate's per-minute line; the old crash took minutes to show, so a short run proves nothing about it.
