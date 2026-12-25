# RE8-270: the journal at the left back spot: no map is needed, a story switch shuts the screen, and the game has its own scripted way in (reader, 2026-12-25)

Files and exe only; the game was not touched. Addresses are the installed exe's (image base 0x140000000).
Everything is `[inferred-static]` (read off the exe or the data files, never seen running) unless tagged otherwise.

**In short.** The map button never asks whether a map is owned. It asks a list of other things; the one that best fits a save where nothing happens is the story's own
switch `IsPermitSubMenu`. **Whether that switch is off in the church save is not known: files cannot say, one read in the running game can.** The game opens
the same screen from its scripts without asking the switch, and its Files page can be turned to the way a click does it. Both are in the part `journal`.

## Corrects

- ENGINE-DOSSIER "Map / journal ... opens nothing in a save that owns no map" and the control profile's KNOWN.md "The map button does nothing in a save
  that owns no map": that save owns no map and the button does nothing `[measured, by the main session]`; that the first causes the second is not so.
- ENGINE-DOSSIER "DEAD END: code addresses from the type database on disk": `[disproved]`, see the last section.

## 1. What the button asks (`app.GUISupport.update`, 0x142c5b3c0)

On the input `SubMenu` (0x2fcffe1c) it opens the screen only when all of these hold:
no `InteractManager.DetailSearchObject`; not `isNowGimmickOccupation`; not `ShopController.IsShopping`; `PauseProxy.PauseRequestBits` = 0;
**`ContentVariablesManager.getBoolValue(IsPermitSubMenu)`**; `isEnableSystemFlow` off, `isEnableInGameFlow` on, `isEnableFadeFlow` off,
`isEnableConsecutiveEventFlow` off; neither the group `SubMenu` nor `ShopMenu` (0xb849d199) showing or waiting to; no `submenuHandle` left over (and not the Mercenaries'
manual). Then `createGUI(SubMenu, false)`, which gives nothing when `isRestrain`.

`IsPermitSubMenu` = **2089514165** (0x7c8b74b5), in the game's own list of starting values, where it is ON `[measured in the data file]`. Kept per save.

| who changes it | when |
| --- | --- |
| `LevelFlowManager.requestStartFlow`, `executeInitialAction` | OFF at a chapter's start, when its flow has `SealMenu` |
| `SealMenuAction` / `ReleaseMenuAction` in scenes | OFF in c01_Main, c03_1_Main, c03_122_Main, the c10_4 boss; ON by their release |
| `ContentVriablesSetAction` (the game's spelling) in c02_1_Main | ON at the end of step 200, OFF at step 1300, ON again after step 1600 |

The main session's log of that save already has system, fade and in-game flow as wanted `[measured, run 31]`; the consecutive-event flow and the rest were not read.

**One look settles it:** `staging/visceral-re8-vr/reader-2026-12-25/journal/journalcheck.lua` (reads only, one block in the log, compile-checked with luac, not run).

## 2. A way in that needs no map and no switch

`app.OpenSubMenuAction.update` (0x141d18bc0), the game's own scripted opening:

    handle = GUIManager.createGUI(SubMenu, false)
    GlobalService.requestPause(PauseType.InGamePartialNoMenu, true)
    handle.driver.order.show(false)

- **First page: always the map** (`GUISubMenu.onShow`, 0x142a0d210). Files ("Binder") is index 0, the map 1. No page parameter was found on this way in.
- **To turn it** (a click on the Files tab, in `GUISubMenu.onLateUpdate`, 0x142a05bd0): `scrollList.set_CursorIndex(0)`, `set_SelectedIndex(0)`,
  `scrollListSelectionChanged()`, once `canChange()` (0x1429b0710) is true: page up, no change running, at least one file owned. That save owns 19.
- **Shutting:** the screen does it itself on Cancel or the map button; `onFinishedHide` (0x142a01c30) lets that same pause go.
- The first map ever has the game's own help over it (`GUIMap.onShow`, while `IsOpenedMap` is off). Whether `canChange` waits for that is not known.
- `MenuManager.pushMenu` / `setNextMainMenu`: not read; not needed.

**A second thing for the holsters:** neither `GUISubMenu` nor `GUIMap` is among the callers of `GUIManager.enterExclusive` I could name, while `GUIBinder` is. So
`exclusiveArrayLastIndex` probably stays 0 with the map page up: our "a screen is open" would miss it, and "stays 0" is weak evidence that nothing opened.
"No GUIMap" was the better sign. Ask `GUIManager.isShowingGUIGroup(0x2fcffe1c)`; the part does, for `ready.cpp` too.

## 3. `app.MapManager.addMap(UInt32)` (0x1438ef980)

It wants a **`Unit.MapID`**, adds it unchecked, then opens the rooms whose `MapID` is equal. The 133 `mapResourceNameHash` values were 133 numbers no map has.
The real ones `[measured in the data files]`:

| item | MapID | its rooms are in |
| --- | --- | --- |
| ri6002 | 3506038854 | Map2_1: the village |
| ri6001 | 1366904657 | Map2_2: the castle (45 rooms) |
| ri6003 | 890293461 | Map2_2: the castle (12 rooms) |
| ri6004 | 2807262678 | Map2_5: the factory |
| ri6005 | 1603767588 | Map2_5: the factory |

0 = needs no map item (70 of the 133 units, the first among them): nothing to add. For a test none is needed. If one is wanted: one of the five, once, from the
game's own update, in a throwaway save `[hypothesis: safe; never tried]`.

**The crash of 21:35:31:** its dump says an access violation at re8.exe+0x49a3812, on one of the engine's background threads, calling through an object already
freed, 19 ms after the script's last line `[measured, n=1]`. Not in map code, not in ours. That the script set it off is `[hypothesis]`.

## 4. The part

    python apply.py journal <rebuild2 folder> --write      (in staging/visceral-re8-vr/reader-2026-12-25; after `second`)

New `journal.cpp/.h`, `journalstep.h`, `journaltest.cpp`; edits in backspots, ready, gate, CMakeLists, build.sh. Tried on a copy of today's tree: builds, journaltest 43 of 43,
holstertest, tablettest, cardnumstest and mathtest pass `[compile-verified]`. **Not run in the game.** walltest, fingertest, breechtest, gunsoundstest and
magroundstest were not built this time.

- It asks the game's refusals first, except shopping (our own "screen open" already covers the shop's event), and logs every answer in one line. **It obeys the story's switch**: off = a short buzz and nothing opens.
- Something cannot be asked, or `journal` in off.txt: the map button is pressed, as now.
- The pause is asked for only once every piece is in hand, and let go if the show fails or nothing comes within 2 s.
- The page is turned once. The map will be seen for a moment first.
- `ready` counts the map / journal as an open screen, so holsters, pouches and B stand still behind it. This is a change for every part that asks `ready`.

What the first run should say, in order: `journal: ... story lets it 1 ... : open`, `the screen is up`, `turned to the Files page`, `the Files page is up`; then shut it and see that the
game runs on (`PauseRequestBits` 0). `story lets it 0` = section 1 is the answer for that save, and a later save is needed for the test.

## Method addresses can be read off the exe

The type database's function field is empty in the file, as the dossier says; but the exe also carries a row per type (slot, size and type number, method count, table of
virtuals, **table of methods**, statics), and that table has one pointer per own method in the database's order. `staging/.../reader-2026-12-25/tools/method-address.py`
(`name <regex>` or `at <address>`, 3 s) finds 709,552 of 880,234 `[measured]`. A first, stricter version gave 406,646; the two agree on every one of them, and it was
checked against addresses found other ways `[verified-numerically]`. Types with no row in the file are left out, so "not found" proves nothing. Fit for the toolkit beside `tdb-read.py`.
