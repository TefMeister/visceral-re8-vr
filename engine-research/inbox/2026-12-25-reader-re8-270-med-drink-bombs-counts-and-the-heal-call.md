# 2026-12-25 reader: RE8-270 / RE8-246, the med drink, the bombs, how a stack is counted, and the call behind the heal button

By the background reader of the 2026-12-25 live session. Files only: the type database and the code of `re8.exe` on disk, the archives' prefabs
and text files. No game was run or touched. Asked for by the coordinator for Tefa's eight cards and the second weapon per holster.

## 1. The item numbers

An item's number is murmur3-32 of its "riNNNN" name (UTF-16LE, seed 0xFFFFFFFF) `[verified-numerically, 5 of 5 known pairs]`; which thing
it is comes from the model in its prefab `[measured]`; the name the player reads from the text files `[measured]`, tied to the item by its model `[inferred-static]`.

| item | number | model | name | its twin (same parts) |
| --- | --- | --- | --- | --- |
| **pipe bomb** | **1042576120** (ri3044) | Bomb_Dynamite | Pipe Bomb | 3652020516 (ri3096), 2385340303 (ri3149) |
| **mine** | **3213662355** (ri3051) | Bomb_Mine | Mine | 4246276207 (ri3095) |
| flashbang | 1131327709 (ri3058) | Bomb_Flash | Flash Grenade | 1839283402 (ri3132) |
| hand grenade | 1617108900 (ri3118) | Bomb_Chris01 | Hand Grenade | 1535584369 (ri3131) |
| **med drink** | **1429493426** (ri1020) | AntisepticSolution_Medium | First Aid Med | 1213926402 (ri1038) |
| Chris's med | 941205456 (ri1022) | AntisepticSolution_Chris | Med Injector | 1656426112 (ri1039) |

- Of the four numbers asked about earlier, none is the mine. That the twins are the Mercenaries' and Rose's copies is `[hypothesis]`.
- A third medicine prefab, ri1040, shows the same bottle; the heal button does not take it (section 3).
- **`holsters.cpp` `THROWABLE[]` lacks the mine** (and ri3095, ri3131, ri3132, ri3149) `[measured, source]`: with a mine in hand the holsters do not
  know a throwable is held. In the case it has the same parts as the pipe bomb (`app.WeaponConfigure`) `[measured]`; that it is an
  `app.WeaponThrowableCore` in the hand is `[hypothesis]`: ask the running game once, with a mine in hand, for the type's name.

## 2. How a stack is counted

`app.Inventory.getTotalStackSize(UInt32 itemID, Boolean withHide, Boolean isSafety)` gives an Int32: all stacks of that number in the case.
It is what `ammo::carried_of(id)` already calls for rounds, with both flags off; nothing in it is about ammo `[inferred-static]`, so it should
do for bombs, mines and meds `[hypothesis until one run]`. One stack alone: `ItemCore.get_work()`, then `get_stackSize()` (`InstanceWork.StackSize`).
Each twin counts under its own number. The case itself: `app.InventoryManager.get_activeInventory`, as in `gunpick.cpp`.

## 3. What the heal button calls

Read out of the exe `[inferred-static]`. The places in the functions' tables match the type database's order of methods for both classes.

1. `app.PlayerItemUse.updateQuickUseItem()` (0x141f46f70), every frame: is the quick-use input there, and is
   `app.IPlayerStatus.get_isQuickUseItemCommandAcceptable()` true?
2. `findQuickUseItem()` (0x141e7a6b0): the first item the case holds of `QuickUseItemIds`. The exe holds one list with exactly ri1020, ri1022, ri1038,
   ri1039 in that order (that it is this list: `[hypothesis]`).
3. **`app.IPlayerOrder.requestUseItem(app.ItemCore item, Boolean for_event = false, Boolean restore_request = false)`** on the player's order object.
   This is the use action, not the case's menu.
4. `app.PlayerWeaponChange.requestUseItem(item, for_event, is_restore_request)` (0x14191b630), same name and meaning. It asks
   `PlayerItemUse.isUsable(item)`, then only stores the request: item, kind "medicine", a flag. (That `PlayerOrder` hands on to it was not read.)
5. The player's own step (`PlayerHands` / `PlayerGun` / `PlayerMelee.tryUseItem`, then `PlayerWeaponChange.tryUseItem`, 0x14195d690) picks it up when the
   player may act and calls `PlayerItemUse.useItem(item)` (0x141f4cdf0), which starts the drinking motion; the healing comes from that motion's
   own steps (`processUseItem`).

`isUsable` says no for a medicine when: the health is full (`get_isMaxHealth`), the hands are cuffed, the right arm is cut off, and in two or three
item states not named here.

**For a hand at the back:** the object is the one `gunpick.cpp` already uses for `equipWeapon` (`weapon_change()`: `PlayerUpdaterFPS` or
`PlayerUpdaterPl2001FPS` -> `get_playerWeaponChange`). Beside `equip_item`, and only from a request the gate makes:

    MO* med = gunpick::item_in_case(1429493426u);   // comes with the cardnums part
    bool taken = false;                              // the call's own answer
    call(wc, "requestUseItem", {med, arg_bool(false), arg_bool(false)}, nullptr, &taken, sizeof taken);

- Ask `get_isQuickUseItemCommandAcceptable` first (on `wc`'s `get_playerStatus`): the button does, `requestUseItem` itself does not.
- **A refused request is not harmless:** it answers false and wipes whatever change was waiting (flag, item and kind). So check
  `get_isMaxHealth` first and do not ask while a weapon change is under way.
- **The way with no new call:** `re8vr.wants_heal = true` in our `re8_vr.lua` (line 436) presses the game's heal button for one pad update.
  All the game's own checks then run. It takes the first medicine of the list, which for Ethan is the med drink.
- The 2026-11-25 crash note names `requestUseItem` among the calls that make the game queue something: hence the gate, one ask per grab.

## 4. What a run must show

1. Health below full, two meds in the case: `getTotalStackSize(1429493426)` = 2; the request answers true; the bottle is drunk; count 1; health up.
2. Full health: `get_isMaxHealth` true, nothing asked, count unchanged.
3. With a gun in hand: does the gun come back by itself after the drink, and which hand does the motion use? Not known from the files.
4. A mine in hand: the type's name; and its count before and after one is laid.
