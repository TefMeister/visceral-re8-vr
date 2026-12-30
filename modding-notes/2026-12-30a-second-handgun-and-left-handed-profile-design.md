# A spare handgun in the left hand, and a left-handed profile: what the game gives us, and the plan (RE8-273, RE8-274)

2026-12-30, /pd, Fable, Build PC. **The game was not launched; nothing here has been run.** Everything about the game is read
from the type list inside the game's program file (`tdb-read.py`, dossier "the type database off disk") and from the VR
layer's script in the game folder. Installed build untouched: b325 waits for Tefa's wear.

Tefa, 2026-12-25: *"what i really want is to be able to put a spare emergency handgun in there, no two handed weapons, but
that requires a change where a dual weilding is possible - and leads us to do a left handed profile for our mod as well -
most likely Fable work."*

## 1. The first question: can the game hold two weapons, or is the second gun ours?

**Answer: the game can HOLD and FIRE a second gun; everything about HANDLING it is ours.**

What the type list shows `[inferred-static 2026-12-30]`, none of it tried live:

1. `app.EquipController` keeps a right AND a left weapon (`equipWeaponRight`, `equipWeaponLeft`, `EquipWeaponIdLeft`), five
   slots (`app.EquipSlot` Slot00..Slot04), and beside the two hands a list of "other" weapons:
   `equipWeaponOther(weaponId, param_name, slotNo)`, `offEquipWeaponOther(slotNo)`. Also `switchEquipHandLtoR()` /
   `switchEquipHandRtoL()`, and `findEquipParamByID(item_id, lefty)`.
2. Where a weapon sits on the body is a named mounting (`app.ConstUserData.ConstParam`: joint name, place, angle, `Lefty`).
   The player's list (`app.pl1000ConstUserDataEquipList`) has left-hand mountings for: KnifeLefty, RevolverHandGunLefty,
   TorchLefty, ShotgunLefty, ShotgunCutomLefty, ShotgunUpperLefty, EventKnifeL, RemedyL. **None for the plain handguns**
   (HandGunBase, HandGun, HandGunCustom are right-hand only). `attach(parent, child, ConstParam)` takes any mounting, so a
   handgun's left place can be ours.
3. A gun fires by itself along any line handed to it: `app.WeaponGunCore.shoot(via.Ray ray, isAim, noBullet,
   ignoreExpendBullet)`; under it `createBullet(ray, bool)`, `expendBullet`, `shootEvent(effect, sound)`.
4. The VR layer's shot hook (`re8_vr.lua`, `on_pre_shoot`) rewrites the line only for the gun in the right hand
   (`if weapon ~= re8vr.weapon then return end`): **a line we hand to a second gun stays ours** `[read in the installed
   script, 2026-12-30]`.
5. The part that plays the arms, the aim, the reload and the trigger (`app.PlayerGun`) knows ONE gun (`get_weaponGun()`,
   one `ActionID`, one `LArmActionID`). So the game has no reload, no recoil move and no trigger of its own for a second gun.
6. `app.PlayerStatus.isUseLeftHandWeapon` and `isUseLeftHandSequence` exist. What they switch is not known `[hypothesis:
   scenes where Ethan holds something in the left hand]`.

Weaker claims that came along: that `ManagedWeapons` holds every carried weapon as a ready object (the name says so; not
checked), and that the left slot survives a weapon change, a load or a scene (not known).

**Dead end avoided:** calling `equipWeapon` from a script threw inside the game in October (note 2026-10-25b); rebuild 2's
proven route is the weapon change's own request (gunpick.cpp). The second gun must be asked for from the plugin, at the
gate's own moment, never from a script.

## 2. RE8-273, the spare handgun: the plan

One short run with the robot comes first, because three answers decide the shape:

- **P1** `equipWeaponOther(<handgun>, <mounting>, <slot>)` from the plugin: is the gun drawn on the left hand? Does it stay
  through a weapon change on the right, a door, a load, a scene?
- **P2** `shoot(ray, ...)` on that gun with a line from its own muzzle joint: a bullet, a hit on an enemy, the flash, the
  sound, a round less in ITS magazine? Does the right gun keep working beside it?
- **P3** `isUseLeftHandWeapon` set true with a gun in hand: what changes?

If P1 or P2 fails: **shape B**, the look is ours (the gun's own model drawn from our pool, proven for any model of the game
on 2026-12-22) and only the shot is the game's (a carried gun's `shoot` with our line, or `app.ShellManager.createBullet`).

Then, in small builds, each checked by the robot:

1. **The spot.** The left back spot gives the spare handgun to the LEFT hand on LG. Handguns only (no long gun, no revolver
   unless Tefa says so). Today that spot is the journal's (backspots.h).
2. **The hold.** The gun follows the left controller, with the guns' smoothing (the left filter exists: RE8-344). A left-hand
   pose spot "<gun> @ left hand" for Tefa to pose; until then the right hand's pose mirrored by numbers.
3. **The shot.** LT fires along the spare's own muzzle; its own rounds; an empty one clicks (dryclick). The kick and the
   accuracy rule count it as a one-handed gun; with both guns out both are one-handed.
4. **What stands down while it is out.** Every other left-hand job: the magazine grab, the pouch, steering a long gun, the
   grip zones, the left hand's sub weapons. They come back when the spare is away.
5. **Away.** By Tefa's answer to question A below.
6. **Rounds.** By Tefa's answer to question C below.
7. **The same design for The Darkness (DRK-065) and Fallout (FO-080)**: one spot (left back), one way out and away. The
   Darkness's game pairs two pistols itself; Village does not, so the code differs, the feel must not.

## 3. RE8-274, the left-handed profile: the plan

What it is: the gun hand is the LEFT hand; every right thing is a left thing.

What it costs, honestly: rebuild 2 has 194 source files of ours and 139 of them name a side. It is the biggest single job
on the board. The spare handgun is its groundwork: after RE8-273 a gun in the left hand exists, is drawn, held and fired.

1. **One table of sides** (new, small): "gun hand" and "other hand", each = a controller, its buttons, its hand joints, its
   game slot. Right-handed it says what the code says today. Nothing else changes in this step; the robot's full round must
   pass unchanged.
2. **Buttons and sticks** read through the table (bridge slots S_R_* / S_L_*). Sticks by question E below.
3. **The body's spots mirrored**: holsters, back spots, the pouch (left / right numbers change sign).
4. **Zones and gun shapes mirrored** by numbers (a gun is close to symmetric; the bolt, the ejection port and the charging
   handle are not: those zones stay on the gun's real side, and the other hand reaches over).
5. **Hand poses mirrored by numbers** from Tefa's saved poses; he repaints only what looks wrong.
6. **The gun in the left hand through the game's left slot** (P1 proves it), the right hand's jobs (rack, bolt, magazine)
   done by the mirrored code.
7. **Reload animations** that take over (shotguns, GM 79) are the game's right-handed moves: mirrored they cannot be. They
   need their own answer when the step is reached `[hypothesis: our own hand-fed loading for those guns in the left-handed
   profile]`.
8. **A row on the VR options screen**: Gun hand: right / left.

Each step is built and robot-checked right-handed first (must be the same as before), then left-handed.

## 4. What is NOT established

- Nothing was run. P1, P2 and P3 are the whole risk of RE8-273's first shape; shape B stands behind them.
- Whether the plain handguns can be mounted on the left hand joint with a mounting of ours (they have none of the game's).
- Whether a second gun's `shoot` plays its slide and flash without `app.PlayerGun` behind it.
- Step 7 of the left-handed profile has no answer yet.

If P2 fires but hits nothing or flies from the right gun's muzzle, the reading of point 4 in section 1 is wrong (the hook's
`re8vr.weapon` check), not a number to tune.

## 5. Questions for Tefa

- A. The spare gun: held only while LG is held, and letting go puts it back in its spot (The Darkness's rule, DRK-049)? Or
  does it stay in the hand like the right gun until put away?
- B. The journal lives at the left back today. Where does it go?
- C. Rounds for the spare: refilled from the carried ammo when it goes back in its spot? Or loaded by hand?
- D. Which handgun is the spare: picked on the VR options screen?
- E. Left-handed: do the sticks swap too (walk on the right, turn on the left)?
