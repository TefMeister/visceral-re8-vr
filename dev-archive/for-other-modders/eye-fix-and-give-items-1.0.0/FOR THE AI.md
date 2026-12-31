# Resident Evil Village: putting weapons and ammo into the player's inventory

This is written for an AI assistant that works on a Resident Evil Village mod with the person who gave you this file.
It tells you how to give the player any weapon, ammo or item in the running game, and how to check that it worked.

What was checked: every command and every item number in the tables was run in the real game on 2026-12-31 (Steam
version, REFramework `pd-upscaler` build 76298bd, Ethan's story, a save in the village, on a pretend headset), unless a
line says otherwise.

## Before you start

1. Ask the person which save to use. Given items are written into the save the next time the game saves. Use a
   throwaway save, or copy the save folder first: `<Steam>/userdata/<id>/1196590/remote/win64_save`.
2. The game must be running **with a save loaded**. In the main menu nobody is in play and every command answers
   `FAILED: nobody is in play; load a save first`.
3. `reframework/autorun/re8_give_items.lua` from this package must be in the game folder before the game starts (or use
   "Reset scripts" in REFramework's ScriptRunner menu after copying it in).

## Way 1: the command file (nothing else needed)

Write commands into `<game folder>/reframework/data/re8_give.txt`. The script looks twice a second, runs the file once
each time its **text changes**, and writes the answer to `reframework/data/re8_give_result.txt`.

```
# 1
give handgun-ammo 60
give f2-rifle
give sniper-ammo 20
hold f2-rifle
```

| Command | What it does |
| --- | --- |
| `give <what> [count]` | adds that many. `<what>` is a name from the tables, a short name (`ri3046`) or an item number |
| `hold <weapon>` | gives the weapon if it is missing, then puts it in the player's hand |
| `guns` | every gun in the table that is not owned yet |
| `ammo` | a stack of all eight kinds of ammo |
| `bigger` | makes the case one size bigger (the game's own upgrade), for when something does not fit |
| `list` | everything in the inventory now, with numbers and counts |

Rules that save you time:

- **Start every file with a new first line** (`# 1`, `# 2`, ...). The answer begins with that same line, so you know which
  request was answered. The same text twice is not run twice.
- Wait for the answer file to show your first line (normally under a second). If it does not: the game is paused in a
  loading screen, no scripts are loaded, or the path is wrong.
- Text that was already in the file when the game started is not run.
- Each line is answered with `OK` or `FAILED` and the count before and after. Read the counts, not only the word.
- `hold` only asks for the weapon change; it takes a few seconds. Wait before you check.

From PowerShell:

```powershell
$d = "<game folder>\reframework\data"
Set-Content "$d\re8_give.txt" "# 7`ngive rifle-ammo 60`nhold wcx" -Encoding ascii
Start-Sleep 1; Get-Content "$d\re8_give_result.txt"
```

## Way 2: your own Lua, or a live connector into REFramework

If you can run Lua in the game, or call methods on its objects, this is all there is to it:

```lua
local id, count = 1179972000, 60        -- handgun ammo
local im   = sdk.get_managed_singleton("app.InventoryManager")
local inv  = im:call("get_activeInventory")          -- nil until a save is loaded
local core = im:call("createItemCore(System.UInt32, System.Int32, System.UInt32, System.Int32)", id, count, 0, 0)
local work = core:call("get_work")                   -- core is nil when the number is not an item
inv:call("addItem(app.ItemCore.InstanceWork, System.Boolean, System.Boolean, System.Boolean)", work, false, true, true)
-- check it (the count stays the same when there was no room):
return inv:call("getTotalStackSize(System.UInt32, System.Boolean, System.Boolean)", id, false, false)
```

- The three booleans of `addItem` are `isSafety, isCheckSlot, canIntegrate`. **Keep the last two `true`:** the game then finds
  a free place in the case and adds to a stack that is there already, as with a real pick-up. With `isCheckSlot` false the
  item goes in without a place, and everything given that way lies on top of each other in the first cell.
- `inv:call("getMaxSlotCount")` is the size of the case in cells; `inv:call("addExtendLevel")` makes it one size bigger.
- Write the **full signatures** as above; the short method names can pick a different overload.
- Call it from the game's own update (for example `re.on_application_entry("UpdateBehavior", ...)`), not from a draw callback.
- Do not use `createAndAddItem`: it returned nothing for guns and for the GM 79's explosive rounds. The route above does both.

Putting a weapon in the hand:

```lua
local list   = inv:call("findItems", id, false, false)
local item   = list:call("get_Item", 0)              -- the app.WeaponGunCore itself
local player = sdk.get_managed_singleton("app.PropsManager"):call("get_Player")
local up     = player:call("getComponent(System.Type)", sdk.typeof("app.PlayerUpdaterFPS"))
local change = up:call("get_playerWeaponChange")
change:call("set_RequestedItem", item)
change:call("equipWeapon", item, true)               -- needed: set_RequestedItem alone does nothing
```

Only do this with weapons (`app.Weapon...` types). With ammo or medicine the game's own code throws an error.
For Chris the component is `app.PlayerUpdaterPl2001FPS`; the script tries both (Chris was not tested).

Reading what is in the hand: `up:call("get_playerGun"):call("get_equipWeaponObject"):call("get_work")`, then
`get_itemID`, `get_includeStackSize` (rounds loaded) and `get_includeItemID` (which ammo).

## Weapons

"Takes" is the ammo the game itself lists for that gun. "Holds" is the magazine size without upgrades.

| Name | Weapon | Item number | Short name | Takes | Holds |
| --- | --- | --- | --- | --- | --- |
| `lemi` | LEMI | 97158149 | ri3046 | handgun-ammo | 10 |
| `m1911` | M1911 | 2735256250 | ri3040 | handgun-ammo | 7 |
| `v61` | V61 Custom | 1157345091 | ri3047 | handgun-ammo | 12 |
| `usm-ai` | USM-AI | 3132227914 | ri3124 | handgun-ammo | 17 |
| `samurai-edge` | Samurai Edge AW | 949611560 | ri3122 | handgun-ammo | 9 |
| `stake` | S.T.A.K.E. | 3875003266 | ri3050 | magnum-ammo | 10 |
| `wolfsbane` | M1851 Wolfsbane | 331140406 | ri3008 | magnum-ammo | 5 |
| `handcannon` | Handcannon PZ | 634755339 | ri3116 | sniper-ammo | 5 |
| `m1897` | M1897 | 2838037082 | ri3036 | shotgun-ammo | 5 |
| `w870` | W870 TAC | 738899953 | ri3021 | shotgun-ammo | 4 |
| `syg-12` | SYG-12 | 241847407 | ri3048 | shotgun-ammo | 10 |
| `f2-rifle` | F2 Rifle | 4186049118 | ri3042 | sniper-ammo | 4 |
| `wcx` | WCX | 3003110346 | ri3049 | rifle-ammo | 20 |
| `dragoon` | Dragoon | 2146816802 | ri3125 | rifle-ammo | 30 |
| `gm79` | GM 79 | 2576167331 | ri3023 | explosive-rounds, flash-rounds | 1 |
| `rocket-pistol` | Rocket Pistol | 2545563073 | ri3115 | rocket-pistol-ammo | 7 |

## Ammo

| Name | Item number | Short name |
| --- | --- | --- |
| `handgun-ammo` | 1179972000 | ri2010 |
| `shotgun-ammo` | 1731811000 | ri2020 |
| `sniper-ammo` | 3919597625 | ri2040 |
| `rifle-ammo` | 3188868396 | ri2041 |
| `magnum-ammo` | 2182652875 | ri2043 |
| `rocket-pistol-ammo` | 2275184395 | ri2050 |
| `explosive-rounds` | 1927571624 | ri2042 |
| `flash-rounds` | 1583016682 | ri2030 |

## Other items

| Name | Item number | Short name |
| --- | --- | --- |
| `first-aid-med` | 1429493426 | ri1020 |
| `pipe-bomb` | 1042576120 | ri3044 |
| `mine` | 3213662355 | ri3051 |
| `flashbang` | 1131327709 | ri3058 |
| (no name, use the number or short name) hand grenade | 1617108900 | ri3118 |

## Finding an item that is not in the tables

An item's number is the RE Engine name hash of its short name: **murmur3, 32 bit, over the name in UTF-16LE, seed
0xFFFFFFFF**. `give ri3118` works that out for you. To find a number, have the person pick the item up in the game and
run `list`, or go through short names (`ri0000` to `ri9999`) and ask `createItemCore(number, 1, 0, 0)`: a number that is
no item gives nothing back, and a real one tells you its type (`app.WeaponGunCore`, `app.WeaponThrowableCore`,
`app.WeaponMeleeCore`, `app.MedicineCore`, `app.ItemMaterialCore`, ...). That only makes the item, it does not add it.

## What to expect

- **A given gun is empty.** Give its ammo too, then let the player reload. Checked with the F2 Rifle, GM 79, WCX and Rocket
  Pistol: each loaded from the given ammo and the carried count went down by the same number.
- **The case has to have room.** A long gun needs a big free block. `FAILED: no room in the case` means nothing was given:
  send `bigger` (can be repeated, 126 cells is the most) and give it again. The bigger case is saved with the game too.
- **All 16 guns do not fit, not even in the biggest case** (12 did). Give the guns the person needs, not `guns`.
- Ask for sensible amounts of ammo. 5000 in one go was accepted as one stack; nobody checked what a save makes of that.
- In `list`, a small stack marked "(loaded in a gun)" is what is in a magazine now; the total does not count it.
- A given gun can land in a free quick slot by itself.
- After loading a save, five bonus guns were gone again (USM-AI, Rocket Pistol, Handcannon PZ, Dragoon, WCX), in
  three loads out of three. That was on 2026-11-23, when they were given without a place in the case; saving and loading
  has not been tried again since. After a load, run `list` and give what is missing.
- In the Duke's shop the game keeps guns out of the hand; `hold` shows its result once the player steps out.
- Not tested: Chris, The Mercenaries, Shadows of Rose.

## The other script in this package

`re8_eyes_the_same.lua` is separate: it makes both eyes equally bright under Single Frame Multipass. What it writes, when,
and what did not work is explained in the comment at the top of that file. If you build it into another mod, keep the
write **after** `app.ToneMapController.lateUpdate`, every frame, because the game writes its own values back every frame.
Measured in the same spot on the OpenXR Simulator: without it the right eye was 69% brighter than the left; with it the
two were within half a percent.
