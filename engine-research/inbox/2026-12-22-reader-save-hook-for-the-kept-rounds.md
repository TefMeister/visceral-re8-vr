# 2026-12-22 reader: RE8-223's leftover, how the mod could learn "the game is about to save" / "has just loaded"

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, built or deployed; no source
file was changed. The code below is a suggestion, NOT applied.
Old build = `dev-archive/native/` (b178). Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a note or a log file in the repo says it (cited);
`[hypothesis]` = my guess, written nowhere. "Found written in a file" and "my inference" are kept in separate sections.

**I did not read `re8.exe`.** The toolkit's `tdb-read.py` would print every save type and method off the exe on disk
(the 2026-12-17 reader used it), but my rules for this job say not to touch the game's folder, so every method name
below that is not in one of our own files is marked as a guess, and section 5 gives the exact commands that turn the
guesses into facts in about a minute.

## 1. The state that is lost (what the hook is for)

- `rack.cpp:19` `g_kept` (a map: gun id -> rounds) holds the rounds taken back out of a gun whose magazine went into an
  empty chamber (`hold_back()`, `:34-45`: `ammo::set_loaded(0)`); they go back in at the rack (`:115-129`,
  `ammo::set_loaded(n)` inside a `gate::ask(Kind::Reload, ...)`) `[inferred-static]`.
- While they are kept, the game's own record says the gun holds 0 and the carried stack no longer has them (the
  magazine took them from the carried rounds first). A save written in that moment has neither `[inferred-static]`;
  the known gap is written in `rack.h:16` and in notes 2026-12-22c:60, 22d:28-29, 22e:89, 22f:91 `[reported]`.
- The pump / bolt "due" state (`g_pump`) loses nothing: those rounds stay in the game's record (`rack.h:17-21`)
  `[reported]`.
- **A second fault of the same family, not on the board, found reading `rack.cpp`:** `g_kept` is never cleared. It is
  a plain map in the plugin, keyed by gun id, and the plugin outlives a load. Rack due with 7 kept, then "Load Game" of
  any older save: the next rack of that gun id gives it 7 rounds that the loaded save never had (and overwrites what
  the save had in it) `[inferred-static]`. Nothing in `rack.cpp` reads `ready::now().generation`. So "has just loaded"
  matters as much as "is about to save", and it is the cheap half (section 4.1).

## 2. What is FOUND WRITTEN in our files (names that exist)

### 2.1 Save types and methods of the game

| name | where it is written | how well known |
| --- | --- | --- |
| `app.SaveLoadManager` (a singleton, `app.SingletonBehavior`1<app.SaveLoadManager>`) | `dev-archive/recon/2026-11-29-spine-off-run/re2_framework_log.txt:544-545, 769-770` (REFramework's own "Found singleton type" lines) | `[reported]`, the game's own type list |
| `app.SaveLoadManager.StartSave(Object, UInt32 type, Int32 slot, Boolean, Boolean)` | `modding-notes/2026-11-23b-every-gun-by-robot-hands-on-the-desk-headset.md:28-30`; the control profile's `KNOWN.md:349-350` | `[verified-live 2026-11-23, n=1]`: called by script, it wrote `data006Slot.bin` |
| `app.SaveLoadManager.SaveAppSlotPrepare()` and `.SaveAppSlotRequest()` | the same note `:68-69`, `KNOWN.md:350` | `[reported]`: called after `StartSave`; the file they wrote shows as NO DATA in the game's list |
| `SaveViaStart`, taking a `SaveFileDetail` | the same note `:69` ("it lacks the slot's header (`SaveViaStart` takes a `SaveFileDetail`)") | `[reported]`; the note does not say which type owns `SaveViaStart` (most likely `app.SaveLoadManager`: `[hypothesis]`) |
| `app.SaveLoadType.GameSlotHash` = 3385129124 | the same note `:29` | `[reported]` |
| `app.SaveLoadFlowManager` (singleton) | `re2_framework_log.txt:710, 907-908` | `[reported]`, name only; no method of it is written anywhere |
| `app.SaveMarkerHolder` (singleton), `app.SaveMarker` | `re2_framework_log.txt:684`; `dev-archive/recon/2026-11-25-crash-4151c23/threadpool-lists-lookup.txt:188` | `[reported]`, names only |
| `app.SaveDataSection_Base` (the game keeps a `ThreadPoolList` of them) | `threadpool-lists-lookup.txt:75` | `[reported]`, name only |
| the save / load screen's GUI object is named `GUISaveLoad` | old `ammo_hud.cpp:489` (its `PAUSE_GUI` list); Andyalpa's `re8_vr_holster.lua:5407, 5423`; praydog's `re8_vr.lua` (rebuild 2's copy `lua/re8_vr.lua:2538`, the `re8_inventory_names` list) | `[inferred-static]`: three files agree |
| neighbours that may matter for "loading": `app.AsyncLoadManager`, `app.AsyncLoadWaitManager`, `app.SceneTransitionManager`, `app.LevelFlowManager`, `app.LoadingResourceManager` (all singletons) | `re2_framework_log.txt` ("Found singleton type" lines, e.g. `:717, :726-727`) | `[reported]`, names only |

Save files on disk `[reported]`, `rebuild2/tools/sim/savelib.py:5-7` and `KNOWN.md:547`: `data000.bin` = Auto Save,
`data00NSlot.bin` = Load Game slot N, `data00-1.bin` = the system file ("it changes on EVERY ..." launch or save).
"Continue" loads the autosave, not the newest slot (`KNOWN.md:345`).

### 2.2 Hooks the old build already placed around saving or loading

**None on a save method.** A search of `dev-archive/native/` (C++ and Lua), `dev-archive/original-lua/`,
`dev-archive/recon/`, `dev-archive/reference/`, `engine-research/` and `external-research/` for savedata / SaveManager /
requestSave / autosave / typewriter / SaveLoad / checkpoint finds no hook on any save or load method `[inferred-static]`.
What the old code did instead:

1. **A load is noticed by the player object changing** (Andyalpa's holster script, old `re8_vr_holster.lua:10535-10557`):
   every frame it compares the address of `re8vr.player` and of the inventory with last frame's; a changed or
   re-appeared address calls `reset_holster_combat_script_state("session_ptr")` (`:2926`). Its comment (`:2924`):
   "Checkpoint/load recreates player + inventory; Lua tables survive" `[reported]`. The live player is found through
   `app.PropsManager` (`get_Player`, `<Player>k__BackingField`; `:2892-2899`).
2. **The save / load SCREEN is noticed by its GUI element being drawn**: `re.on_pre_gui_draw_element`, the element's
   `get_GameObject():get_Name()` against a list with `GUISaveLoad` in it (old `ammo_hud.cpp:488-494`;
   `re8_vr_holster.lua:5412-5429`, which also reads the object's byte `+0x10 == 1` as "active" and then blocks its own
   work for 10 s) `[inferred-static]`.
3. **Lifecycle hooks on a component**, the only "onLoad" in our files: `re8_vr_holster.lua:9089-9100` hooks
   `app.PlayerHandLight`'s `awake`, `start`, `onLoad`, `reset` (post) to re-apply the torch. That `onLoad` is the
   component's own, not the save system's `[inferred-static]`.
4. **The old build's own rounds-waiting-for-a-rack (`g_stash`, old `reload.cpp:90`) had the same gap and no hook.** Its
   only safety net: on a weapon swap the waiting rounds were written straight into the old gun's record
   (`put_back_on_swap()`, `:429-435`: "rounds that waited for a rack put in") `[inferred-static]`. So in b178 a gun put
   away never carried the gap; only a gun in hand did. Rebuild 2 keeps them per gun across putting away (`rack.h:14-15`,
   Tefa 2026-10-24), so its gap is wider than b178's.

### 2.3 What rebuild 2 already has

- `ready.cpp:14-22`: the player found the same way (`app.PropsManager`, `<Player>k__BackingField`); `generation` goes up
  whenever the player object changes or goes away, with a log line "ready: the player is here / gone (generation n)".
  Every part that keeps things per player already drops them on a new number (pool, gamearms, shells) `[inferred-static]`.
- The request gate drops what is asked while there is no player (`gate.h:7`) `[reported]`.
- Hooks in rebuild 2's style (all `find_method` + `add_hook(pre, post, false)`, placed once from the part's own frame
  step or an `install()`, the pre only reading a flag or its argument and counting, state in `std::atomic`): the
  shortest model is `eject.cpp:27-45` (`app.WeaponCore.ejectCartridge`); with a signature for an overload,
  `doorsounds.cpp:86-91` (`"CallSE(System.UInt32)"`); over several types, `reload.cpp:236-252` `[inferred-static]`.
- The rules a save hook must keep: `gate.h:3-10`, "never from a hook (a hook may only count; the part's frame step
  asks)"; `ammo.h:10`, everything that changes the rounds "must be called from inside a" gate request `[reported]`.

## 3. What is ONLY A GUESS (not in any of our files)

- Any method of `app.SaveLoadManager` other than the three in 2.1, e.g. `requestSave`, `requestAutoSave`, `StartLoad`,
  `get_isSaving`, `get_IsBusy`, `onSaveEnd`. `[hypothesis]`: none of these names appears anywhere in the repo.
- `app.SaveDataManager`, `app.SaveData`: do not appear in our files at all. The names our files have are
  `SaveLoadManager`, `SaveLoadFlowManager`, `SaveMarkerHolder`, `SaveDataSection_Base`.
- That `StartSave` is what the TYPEWRITER and the AUTOSAVE both go through. The note of 2026-11-23 only shows that a
  script calling it writes a file; the game's own route may enter lower down (`SaveViaStart`?) `[hypothesis]`.
- That the data is gathered INSIDE `StartSave` (same frame) and not later, at `SaveAppSlotPrepare` / `Request` or on
  another thread. The three-step shape (start, prepare, request) reads like a flow spread over frames `[hypothesis]`.
  This is the one fact the whole design hangs on: see 4.2.
- That each `app.SaveDataSection_Base` child has its own "collect" method called at save time (which would be the
  perfect hook: the inventory's section, just before it copies the rounds) `[hypothesis]`.
- Which thread calls any of them.

## 4. What a rebuild-2-style answer would look like

### 4.1 "Has just loaded": no hook needed (small, safe, do first)

`rack.cpp` reads `ready::now().generation` in `frame()`; on a new number it clears `g_kept`, `g_pump`, `g_worked`,
`g_pump_back`, `g_last_loaded = -1`, with one log line when anything was dropped ("rack: a new player (a load): the 7
round(s) kept for the M1911 are let go"). This closes the "free rounds after a load" fault of section 1 `[inferred-static]`.

To check before building: does the player object also change at moments that are NOT a load (a cutscene, a chapter
change, Chris's section)? Andyalpa's comment says "checkpoint/load" only `[reported]`; the log's "ready: the player is"
lines of any long run answer it. If it does, a rack due across such a moment loses its rounds, which is today's gap
again, only rarer: say so to Tefa rather than guess.

### 4.2 "Is about to save": three shapes, cheapest first

**A. No hook: give the rounds to the game's record whenever a save could be written, without the slide closing.**
Not possible as b292 stands: the moment the gun counts as loaded the game lets the slide go (`rack.h:5-6`, b096). Listed
only to say why not.

**B. No hook: the kept rounds wait in the CARRIED stack, not in the plugin.** `hold_back()` would put the rounds back
into the carried ammo instead of into `g_kept` (the reverse of the magazine's top-up), and the rack would take them
again with `ammo::load_from_carried(n)` (`ammo.h:21`, the game's own `reload(int)`). The game's record is then whole at
every instant: nothing to hook, a save and a load are both right by themselves `[inferred-static]`. Costs: the carried
counter shows the rounds while the rack is due; a full case may refuse them (the gift test of 2026-11-23 met "the case
is full"); "the same magazine back in holds just its own rounds" (old `reload.cpp:215-216`, Tefa 2026-10-31) needs the
number still remembered per gun (the number, not the rounds). **This changes what b292 does: Tefa's yes first.**

**C. A hook that only counts, and a frame step that acts (rules as they stand).** A new small part, e.g.
`savewatch.cpp` / `.h` (rack.cpp has room at 138 lines, but a hook with its own switch is a part of its own; switch
`savewatch` in off.txt):

```cpp
// savewatch.cpp -- sketch, NOT built. The game's save calls counted; nothing is changed from the hook (rule 8).
std::atomic<unsigned> g_start{0}, g_prepare{0}, g_request{0};
int pre_start(int, void**, REFrameworkTypeDefinitionHandle*, unsigned long long) { g_start.fetch_add(1, std::memory_order_relaxed); return REFRAMEWORK_HOOK_CALL_ORIGINAL; }
// ... the same for SaveAppSlotPrepare and SaveAppSlotRequest; post_nothing as in eject.cpp
void install() {                       // once, from frame(), the eject.cpp pattern (g_hook_tried)
    auto* tdb = API::get()->tdb();
    if (auto* m = tdb->find_method("app.SaveLoadManager", "StartSave")) m->add_hook(pre_start, post_nothing, false);
    // by plain name find_method takes the FIRST overload (note 2026-12-19): if StartSave has more than one, the
    // signature form is needed: "StartSave(System.Object, System.UInt32, System.Int32, System.Boolean, System.Boolean)"
    ...
    LOGI("%s savewatch: the game's save calls are %s", TAG, n == 3 ? "watched" : "NOT ALL FOUND");
}
bool saving();                         // true from the first count until N frames after the last one
```

- Where it is wired: `plugin.cpp` `on_update()`, `savewatch::frame()` BEFORE `rack::frame()` (line 122), so the rack
  step of the same frame sees it.
- What `rack.cpp` does with it: while `savewatch::saving()` and `g_kept` is not empty, ask the gate
  (`gate::Kind::Reload`) to write every kept gun's rounds into its record, and take them back the same way when the
  save is over. For the gun IN HAND that is `ammo::set_loaded(n)` then `set_loaded(0)`; the slide would run home in
  between (the game's own doing), so `partmove::keep_shut`'s opposite is needed or the hand sees the slide close and
  open: a visible cost. For a gun NOT in hand there is no call in rebuild 2 yet that writes another gun's record (the
  old build had `set_loaded_on(gun, n)`, old `reload.cpp:434`).
- **Why this may be too late, and the measuring build that settles it:** the hook can only count, so the rounds are
  written one frame AFTER the game's call. If the game copies the inventory inside that call, the save already has 0.
  So step 1 of C is a build that changes nothing: the three counters, each logged with the frame number
  (`bridge::S_FRAME`) and the thread id, plus the same line when a `GUISaveLoad` element is first drawn. Then ONE
  typewriter save and ONE autosave (walk through a checkpoint) on the robot, and read: which of the three calls fire
  for each kind of save, in which order, how many frames apart, on which thread. If `StartSave` comes frames before
  `SaveAppSlotRequest`, "next frame" is early enough. If everything is in one frame, C needs the write INSIDE the
  pre-hook, which breaks rule 5 as written. (A plain `set_includeStackSize` on the item record is a field write, not a
  request the game queues, so it may be an allowed exception `[hypothesis]`; that is a design decision, not mine.)
- The typewriter alone is easier than the autosave: the save screen (`GUISaveLoad`) is up for seconds before the
  player confirms a slot, so the rounds can go back through the gate in good time with no hook at all (the
  `on_pre_gui_draw_element` way of 2.2 point 2 lives in Lua in rebuild 2: one more bridge slot, written by
  `re8_vr.lua` where it already walks `re8_inventory_names`). The autosave is the case that needs the hook.

**My order `[hypothesis]`:** 4.1 now (it is a fault today). Then put B and C in front of Tefa in two lines: B is
hook-free and right by construction but shows the rounds in the carried count while a rack is due; C keeps b292's
behaviour but needs the measuring run first and may need a rule exception.

## 5. Turning the guesses into facts (no game needed for the first; about a minute)

```
python ~/github-backups/flat-to-vr-RE-toolkit/tools/tdb-read.py "<the game's re8.exe>" type app.SaveLoadManager --up
python ~/github-backups/flat-to-vr-RE-toolkit/tools/tdb-read.py "<re8.exe>" type app.SaveLoadFlowManager --up
python ~/github-backups/flat-to-vr-RE-toolkit/tools/tdb-read.py "<re8.exe>" type app.SaveDataSection_Base --up
python ~/github-backups/flat-to-vr-RE-toolkit/tools/tdb-read.py "<re8.exe>" find "SaveData|SaveLoad|AutoSave"
python ~/github-backups/flat-to-vr-RE-toolkit/tools/tdb-read.py "<re8.exe>" who "(?i)autosave|savevia|startsave|startload"
```

(The exe's path as the recon scripts wrote it: `dev-archive/recon/2026-11-27-runend-static/lit.py:3`.) What to look
for: every overload of `StartSave` (for the hook's signature); a `StartLoad` / `LoadViaStart` twin (a load hook, if
4.1's player change turns out too coarse); an "is saving" getter on either manager (then NO hook is needed: the frame
step polls it, which is rebuild 2's preferred shape); the children of `SaveDataSection_Base` and their methods (the
section that carries the inventory). With the game up, the REFramework connector gives the same
(`reframework_get_type app.SaveLoadManager`, `reframework_search_types Save`), and
`reframework_get_singleton app.SaveLoadManager` shows its fields live while a typewriter's screen is open.

## 6. Short answers

- **Type / method names that exist in our files:** `app.SaveLoadManager` with `StartSave(Object, UInt32, Int32, Boolean,
  Boolean)`, `SaveAppSlotPrepare()`, `SaveAppSlotRequest()`; `SaveViaStart(SaveFileDetail)` (owner not written);
  `app.SaveLoadType.GameSlotHash`; singletons `app.SaveLoadFlowManager`, `app.SaveMarkerHolder`; types
  `app.SaveDataSection_Base`, `app.SaveMarker`; the GUI object `GUISaveLoad`.
- **Hooks the old build placed on saving:** none. It noticed a load by the player's address changing and the save
  screen by its GUI name.
- **Guesses:** everything about WHEN the data is gathered, which call the autosave uses, and any other method name.
- **Free today:** "has just loaded" = `ready::now().generation` changed; `rack.cpp` does not use it and should.
