# 2026-12-31b: one eye brighter under Single Frame Multipass, measured; items into the case the game's own way

Build PC, Opus, the robot on the pretend headset. Asked by Tefa: package the eye fix and an instruction for an AI to put weapons and ammo
into the inventory, for another modder. The package: `dev-archive/for-other-modders/eye-fix-and-give-items-1.0.0/`. Village ran on a CLEAN copy of
praydog's `pd-upscaler` build 76298bd (Single Frame Multipass, no DLSS files, nothing of ours but the two scripts); b326 was parked outside the game
folder and put back, 585 files identical by hash.

## 1. The eye fault, seen and cured by number `[verified-live 2026-12-31, simulator, n=1 spot]`

Church save, mean brightness 0 to 255, both eyes in one picture (`tools/sim/eyepair.py`):

| | left | right | right / left |
| --- | --- | --- | --- |
| the game's own | 28.2 | 47.7 | **1.69** |
| held at EV 6.4 | 21.2 | 21.3 | 1.004 (three starts, the same) |
| held at EV 5.0 | 28.2 | 28.3 | 1.004 |

- So the fault needs no DLSS, and the hold alone cures it: the colour grading was left on. (In October both were changed at once.)
- **The main menu was equal in both eyes without the fix** (0.999), although the veil was first reported there. Not explained; DLSS was on that night.
- EV 5.0 looks like the game's own left eye in that room, 6.4 is darker.
- The game sets AutoExposure back to 0 in UpdateBehavior, every frame; the write after `app.ToneMapController.lateUpdate` stands from LateUpdateBehavior to
  EndRendering. Read at UpdateMotion it says 0 while the fix works `[measured]`.
- Two wrong measurements on the way: the simulator on `view_mode` "left" hands out the left eye twice; and a chapter card is equal in both eyes.

## 2. Items: `addItem`'s booleans are (isSafety, isCheckSlot, canIntegrate) `[verified-live 2026-12-31, n=2 runs]`

Our route since October passed false, false, false: the item is owned and works, but has no place and lies in the first cell on top of all the others. With
**false, true, true** the game finds a free place, merges stacks and refuses what does not fit (the count then stays the same). Our own robot tools
(`q_give.lua`, `q_gun.lua`, `visceral_re8_test_shells.lua`) still use the old way on purpose: they give more guns than the church save's 45 cells hold.

- `getMaxSlotCount()` = the case in cells; `addExtendLevel()` = one size bigger: 45, 77, 104, 126 (the most). 12 of the 16 guns fit in 126.
- An entry with slot -1 is what is loaded in a gun; `getTotalStackSize` leaves it out.
- The main menu has a player object too (`pl9000`; in play `pl1000`) and an inventory: what is given there is gone after the load.
- `createItemCore` + `addItem` also gives the GM 79's explosive rounds, which `createAndAddItem` refused.

**Which gun takes which ammo**, from each gun's own `IncludableItems` (`ItemID`, `MaxIncludeStackSize`) `[measured 2026-12-31]`: handgun ammo 1179972000: LEMI 10,
M1911 7, V61 12, USM-AI 17, Samurai Edge 9. Magnum 2182652875: S.T.A.K.E. 10, Wolfsbane 5. Sniper 3919597625: F2 4, Handcannon 5. Shotgun 1731811000: M1897 5,
W870 4, SYG-12 10. Rifle 3188868396: WCX 20, Dragoon 30. Rocket Pistol 2275184395: 7. GM 79: 1927571624 explosive, 1583016682 flash, 1.

F2, GM 79, WCX and Rocket Pistol were put in hand and loaded from given ammo, the carried count down by the same number.

## 3. Both REFramework versions (RE8-367, Tefa 2026-12-31)

"we have to make the mod for both the reframework we have now, if that does not allow dlss, and the one with dlss as well". Known already: the loader now
installed (master 22c713c) draws one eye a frame, `pd-upscaler` has Single Frame Multipass and DLSS, the plugin interface is the same (note 2026-12-29b).
On `pd-upscaler` the steady light must be on, or the eyes differ as above. Rebuild 2 has never run there.
