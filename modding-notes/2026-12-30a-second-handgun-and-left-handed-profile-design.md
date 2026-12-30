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

## 6. The three looks, the same evening (pretend headset, the robot, the church save, b325 untouched)

Tefa, 2026-12-30: *"start the game on pretend headset whenever you need"*. One run, by the probe (scripts, nothing built, nothing
installed; the probe is out again, the game closed by its own quit, no save written). All `[verified-live 2026-12-30, simulator, n=1]`
unless said; n=1 is a first look, not proof.

- **P1, drawn on the left hand: YES, with one condition.** `equipWeaponOther(M1911, "ri3008_Lefty", Slot01)` put the M1911 into
  "other" slot 1, drawn, hanging on Ethan's `L_Wep` joint (7 cm from it, as the mounting says), seen in the picture at the left hand.
  THE CONDITION: the game keeps a gun as a living object only once it has been in the right hand (`ManagedWeapons` was 1, then 2
  after M1911 out and LEMI back). Before that the same call did nothing and said nothing. So the spare must be drawn once in the
  right hand first, or we find what makes the object (`createManagedWeapons`, not looked at).
- **It stays through a weapon change on the right**: LEMI to M1897 with the spare out: still in slot 1, drawn, on `L_Wep`. A door,
  a load and a scene: not tried.
- **The mountings have names by item**: `ri3040` (right), `ri3008_Lefty` (left) ... 56 in all. The game's own left-hand ones: the
  knife, the Wolfsbane, the Handcannon, and the long guns (their own right-hand numbers, for the hand that carries them in a
  reload). The Wolfsbane's left one is its right one mirrored (place -0.058 -0.031 -0.001 -> 0.062 -0.037 0.010; angles 19.9 -81.6
  -77.0 -> 14.0 96.0 85.0): the pattern for a handgun's mounting of our own. With the Wolfsbane's mounting the M1911 pointed at
  the floor in the robot's flat hand: its own mirrored mounting is the first thing to make. The words of section 1 point 2
  ("KnifeLefty", "RevolverHandGunLefty") are NOT the mounting's names: `[disproved 2026-12-30]` as names to pass.
- **P2, the shot: HALF.** `shoot(ray, false, false, false)` on the spare: called, gave nothing back, no round gone: the M1911 had
  been given a moment before and was empty (the item's count read 1, so "empty" is my reading `[hypothesis]`). With the round
  check off (`shoot(ray, false, false, true)`) it gave back an object: a bullet was made along OUR line (from its own muzzle
  joint). NOT seen: the flash, the sound, a hit on anything, a round counted. No crash, the right gun unharmed.
- **P3, the left-hand flag:** `isUseLeftHandWeapon` and `isUseLeftHandSequence` both read false in play (reached by the updater's
  `get_playerstatus`, small s). Setting them: not tried.

What this changes in the plan: section 2 stands on shape A (the game's own second gun). New first build step, before "the spot":
**0. the spare's object** (how to have it alive without a draw in the right hand) **and its own mirrored mounting**; and the next
robot look is P2 with a LOADED spare at an enemy or a breakable: the flash, the sound, the hit, the round.

Probe scripts kept: `tools/sim/q_equip.lua`, `q_spare.lua`, `q_spare_where.lua` (test only).

## 7. Tefa's answers, 2026-12-30 (the five questions were numbered 9 to 13 in the reply: A = 9 ... E = 13)

Tefa: *9 no, LG takes it out, only Lemi or 1911 handgun. RG + B on the gun ejects the mag, right hand puts the mag in and has to work like a left hand normally works on the handgun, when it is held in right hand, with racking and all, but no 2 mags in hand for it. 10 no key for it, lives in the map menu. 11 answered 12 answered 13 no they stay the same*

What they settle:

- **A (9):** NOT The Darkness's rule. LG at the left back takes the spare out and it stays in the hand. The spare is the LEMI or the
  M1911, no other gun.
- **The spare is a full gun, mirrored:** RG + B with the right hand on the spare ejects its magazine; the right hand puts the new one
  in and does everything the left hand does on a handgun held in the right hand, the rack too. Only the two-magazines-in-hand move
  is left out for it.
- **B (10):** the journal gets no spot and no key: it is reached through the map menu. The left back spot is the spare's alone.
- **C (11), D (12):** answered by the above: loaded by hand; LEMI or M1911.
- **E (13):** left-handed profile: the sticks stay as they are (walk left, turn right).

My readings, NOT Tefa's words (to check at the first wear, not asked again now): the spare goes away by LG at the left back spot,
as the holsters do; of the two guns the spare is the one that is not in the right hand; the right hand does its work on the spare
when it is empty.

What this changes: section 2 steps 5 and 6 are settled (away = the spot; rounds = by hand). The right hand's work on the spare is
the left hand's handgun code mirrored (zones, magazine, rack), so RE8-273 already needs the table of sides of section 3 step 1:
that table is built FIRST, for both jobs. backspots: the journal's row at the left back comes out (journal.cpp stays for the map
menu's way in).

## 8. Tefa on the three readings, 2026-12-30

Tefa: *spare goes back with LG press again, i have to be able which gun lives in the spare holster somehow , right hand has to be empty yes to work it. this work will get used to make a left handed profile as well, so this work is more improtant than just the spare gun*

- Away: LG pressed again (at the left back spot: my reading of "again").
- **He must be able to choose which gun lives in the spare holster.** Not designed yet. Offered: a row on the VR options screen,
  "Spare handgun: LEMI / M1911" (one line in optionslist.h). Open until he says yes to that or names another way.
- The right hand must be empty to work on the spare: yes.
- **Weight:** this is the left-handed profile's groundwork, so it counts for more than the spare gun alone. Build it as the
  general thing (the table of sides, the handgun's left-hand code able to run for either hand), never as a special case for the
  spare.

## 9. Which gun lives in the spare holster: Tefa's rule, 2026-12-30 (no options row)

Tefa: *which ever is not equipped or in the holsters, you were right! and when none is put in holsters, it's the last one that was in there. when the one in the spare holster gets sold, it automatically changes to the other. so it does have to automatically live there, but remember ammo counts for both pistols*

The rule, chosen by the mod itself, never by a setting:

1. Of the LEMI and the M1911, the spare is the one that is neither in the right hand nor in a holster (a quick slot's spot).
2. When neither of the two is in a holster: the one that was the spare last (kept in a file, so it holds over a load and a restart).
3. When the spare is sold: the other one becomes the spare at once (if it is carried).
4. **The loaded rounds of BOTH pistols are remembered**: each gun keeps its own magazine count whichever hand or spot it is in, and a
   gun that becomes the spare comes out with the rounds it had.

Not said, my reading: with only one of the two carried and it is in the right hand or a holster, the spare holster is empty.
The options row offered in section 8 is dropped.

## 10. Step 1 built, 2026-12-30 evening: the table of sides

**What it is.** `native/src/sidestable.h` (the two sides: which hand, which IK, grip, trigger, X/Y or A/B, wrist joint; sums only) and
`native/src/sides.h` (which hand holds the gun that is worked on NOW, and which hand works on it). `tests/sidestest.cpp`, 14 checks.
Until `sides::gun_is_in(true)` is called, and nothing calls it yet, everything is as before: the gun in the right hand.
Builds, all no-game tests pass `[compile-verified 2026-12-30]`; the robot's round for "right-handed is unchanged" is under way.

**One gun is worked on at a time.** The right hand works on the spare only while it is empty, so there is never a second gun to work
on at the same moment: `gun::now()` describes that one gun, and `sides.h` says which hand holds it. For the spare, gun.cpp will
describe the spare while the right hand is empty and the spare is out. The left-handed profile is the same switch, always on.

**The mirror rule.** All kept holds, zones and paths are for a gun in the RIGHT hand. For one in the left they are mirrored across the
gun's own x: place (x, y, z) -> (-x, y, z), turn (x, y, z, w) -> (x, -y, -z, w). Checked on the game's own numbers for the one gun
that has both mountings, the Wolfsbane: the two mountings are 146.1 degrees apart as they are; with x flipped the right one lands
15.4 degrees from the game's left one (y flipped 178.1, z flipped 163.7) `[verified-numerically 2026-12-30, n=1 gun]`. So the rule is right
and the game's own left hold differs from a pure mirror by a hand's tilt.

**Goes through the table now:** leftgrip, reload, reloadpose, rack, partmove, approach, floormag, haptics.
**Still names a side (each needs its turn before the spare can be worked on):** handpose (poses kept per side; whether the finger joints
mirror by the same rule is a `[hypothesis]`), magrelease / bbutton (the eject is still the right B; for the spare it is the WORK hand's B
with its grip on the gun), nodock, steer, smoothgate, breech, shells, boltright, gateload, puppet, holsters, backspots, trigger, dryclick.

**The pouch and the left hip holster share one place** (both at -20, -62, 2 cm; the pouch is the left hand's LG, the holster the right
hand's RG). With the spare out the right hand needs the pouch. MY IDEA, not told to Tefa, not built: the pouch stays where it is for
either hand; while the spare is out and its magazine is out of it, RG there gives a magazine and the holster stands down; otherwise
the holster draws as always.

**A miss in the robot's round, mine:** `evp.py run` was not going, so the mod took no gun change, and `magseen` said "M1911 ok" with the LEMI
in hand. Since then `playround.gun()` checks which gun arrived and `testq.py run` refuses to start without that helper.

**Step 0, read in the class list, NOT tried** `[inferred-static 2026-12-30]`: `equipWeaponOther` has a second form that takes the weapon itself
(`app.WeaponCore, String, app.EquipSlot`) instead of its number. Only the number form has to find it in `ManagedWeapons`. The weapon
objects are called `ri3046_Inventory`, and `app.InventoryManager` keeps an `InventoryInstanceHolder`, so every carried gun probably has its
object from the start `[hypothesis]`. If so, the spare needs no draw in the right hand first. Next: try that form on a gun that was never drawn.

## 11. The spare itself, 2026-12-30 late: built in two parts, NOT RUN

**A carried gun has its body from the start** `[verified-live 2026-12-30, n=1 run: the M1897, never drawn in that run]`: `ri3036_Inventory`, draw on, update on,
not in `ManagedWeapons`. So the hypothesis at the end of section 10 holds for the object; whether the weapon form of `equipWeaponOther` mounts it is
still to be tried. The weapon IS the case's item (`app.WeaponGunCore`, derived from the item class); its body is found through the `Mesh` field's object
(`weaponRefContainer` reads nil). A pistol that was drawn and put away: draw off, update off, managed.

**Part one (pushed):** `sparerule.h` (which pistol, 18 checks), `spare.cpp` (LG at the left back spot takes it out and puts it back; mounted by the weapon form
on the game's left-hand mounting, then set to the gun's OWN right-hand mounting, mirrored; the last spare kept in `spare.txt`; switch `spare`). The left back spot
is the spare's alone: the journal's ask and the right hand's use there are gone.

**Part two (this save):** the right hand empty and the spare out = `gun::now()` describes the spare (`left` = true) and `sides::gun_is_in(true)` turns the work
round. With the med bottle in the right hand, or anything else, it does not. What follows the gun's hand now: the trigger's reading, the dry click, the fire
animation, the kick, the finger on the trigger, the fingers stopping on the gun, the hand poses, the smoothing. The magazine: RG on the gun + B lets it go, B
away from the gun does nothing, no second magazine in the hand. While its magazine is out, RG at the left hip is the pouch and the holster stands down
(section 10's idea, built; TELL TEFA).

**The two hands of Ethan's skeleton are each other's exact mirror** `[measured 2026-12-30, q_mirror_joints.lua: 15 joint pairs]`: by the same rule as the holds
(place x flipped, turn y and z flipped), 0.0 mm apart in all 15, 0.0 degrees in 13, the wrist 0.5 and the last index joint 0.3. So a pose kept for one hand
is put on the other by that rule: section 10's hypothesis about the finger joints is confirmed for the rest pose.

**Robot, step 1's round (right-handed play unchanged), the step 1 test DLL:** 15 of 15 passed, RT-047 to RT-061. It covers step 1 only, not the parts built after it.

**NOT built yet:** LT does not fire the spare. Both pistols' rounds over a load. The parts that still name a side: nodock, steer, breech, shells, boltright,
gateload, puppet, wall. `seconds.py back` tests the journal at the left back spot: out of date.

## 12. The spare run by the robot, 2026-12-30 late (pretend headset, the church save)

**What the game does for a left-hand shot** `[verified-live 2026-12-30, simulator]`:
- `shoot(ray, false, false, false)` on the loaded M1911 in the left hand, the ray along its muzzle joint from 2 cm out: rounds 5 -> 4 -> 3 (n=2), the bullet
  `BulletDefault09`, smoke at the left muzzle in the picture. The same chain as a right-hand shot (`shoot, expendBullet, createBullet, createBulletImple,
  shootEvent, shootCommon, callWeaponEffect`), without `requestIdleMotion` and `shootEnd`. NOT seen: the flash itself (1 or 2 frames), a hit on an enemy, the
  sound by ear.
- The gun's own clip does not come with it. `requestMotion(app.WeaponCore.MotionID, Single)` plays it, with the game's own static objects (a number is refused):
  `Attack` = 42 frames, slide back and home; `LastShoot` = the slide stays 5 cm back; `Idle` brings it home (n=1 each).
- `ShootableTime`: M1911 0.27 s, LEMI 0.45 s. Nothing runs the left gun's own shot timing (`readyShootBySequence` stays false), so the mod keeps the time.

**The first robot look at the mod's spare (`secondgun.py`)** `[verified-live 2026-12-30, simulator, n=1 run]`: out by the mod's own word, 9.2 cm from the left hand;
back again; taken over by the right hand and dropped cleanly on the left. Two checks failed; what was behind them:
- *points*: 30 degrees between the barrels. The CHECK was wrong: two mirrored hands give mirrored barrels, not the same direction. It now compares with the mirror.
  Whether the hold itself is right is therefore still open until that check has run.
- *stays*: with the M1897 in the right hand the spare hung 57 cm off. The shotgun's body motion carries the left hand's weapon joint `L_Wep` away
  `[measured: -10, -1, -49 cm]`; with a pistol it sits at zero. Fix written: `spare::pose()` holds it at zero while the spare is out.
- Found on the way: after the right hand had taken the spare over, the game went on listing it in `EquipOtherWeaponSlot[1]` and refused every later take-out without a
  word (n=6). `offEquipWeaponOther` did not clear it; setting the entry to nothing by hand did (n=1). Fix written: the mod clears a stale entry of the two pistols,
  at the loss and before each take-out, and leaves anything else in that place alone.
- A gun that is given or picked up goes into the first free holster by itself, and a gun in a holster is not the spare (the rule of section 9). The robot takes it out
  of the holster first (`q_unslot.lua`).

**Built after that look, compiled and its rules tested without the game (28 checks), NOT RUN at the time of writing:** both fixes above; `sparefire.cpp` (LT fires the
spare: one pull one shot, the gun's own time between shots, its clip, the slide back when empty, a rumble in the left controller); a kick for each hand
(`kick.cpp`); the spare's own spread beside another gun (`accuracy.cpp`); a dry click for it; the left grip and trigger leaving the right-hand gun alone while the
spare is out; the pistol's right-hand finger pose mirrored onto the left hand.

## 13. The spare works on the pretend headset, 2026-12-30 late (test DLL `4cf10004dc8fa11b`, NOT a numbered build, not worn)

All by the robot at the church save, the M1911 as the spare, the LEMI in the right hand `[verified-live 2026-12-30, simulator, n=1 round each]`:
- `secondgun.py` PASS: out, on the left hand (9.2 cm, as the right-hand gun sits on its own), the barrel 3.8 degrees off the exact mirror of the right one, it stays there with
  the M1897 in the right hand (drawn frame), back in with LG, taken over by the right hand and usable again after it.
- `sparework.py` PASS, loaded and `empty`: right hand empty = the mod works on the spare; B away from the gun does nothing; RG on the gun + B drops the magazine (one round
  stays in the chamber); RG at the left hip = a magazine in the RIGHT hand, no weapon drawn; in; the rack due only when it was empty; racked with RG + RT; RG at the right
  shoulder draws the LEMI and the spare stays out.
- `spareshot.py` PASS: one pull one shot (held on: no second one), LT + RT together take one round out of each gun, the slide stays back on the last round, a click when
  empty, a kick for each hand, the spare's bullets inside a one-handed spread (75 % standing, 1.25 degrees). The empty case flies out (picture).

**The check that was wrong, not the mod:** the probe's scripts run right after `UpdateMotion`, before the mod puts the left weapon joint back; `q_wep_when.lua` reads a value at
every moment of the frame. In the same look a real fault showed: the kick read the spare's turn before that write. The write is now the first thing of the frame's last part.

**NOT seen:** a hit on an enemy, the flash, the sound by ear, a door, a scene, the LEMI as the spare, anything in the headset. **To tell Tefa:** while the spare is out with its magazine out
and the right hand is empty, the left hip gives a magazine and no weapon.

## 14. The LEMI as the spare, and the M1911's repeat, 2026-12-30 night (still the church save on the pretend headset)

**A left-hand LEMI had no flash and no smoke.** `spareshot.py lemi` failed (test DLL `4cf10004dc8fa11b`): the bullet left and the round went, then `shoot` threw
`System.IndexOutOfRangeException` (n=5), so no `shootEnd`, no clip, no kick, no rumble. Where it breaks `[verified-live 2026-12-30, simulator]`:
- The gun's own `callWeaponEffect` (flash and smoke, no bullet) throws the same thing when a script or our gate asks for it: at nine moments of the frame, in the LEFT hand and in the
  RIGHT hand alike (n=1 each). So it is not the hand. Flash and smoke fail one by one too, at the effect manager's `requestEffect`.
- The game's own right-hand shot makes both, no error. The same `callWeaponEffect` asked from INSIDE the gun's own `update` or `lateUpdate` (a hook) makes both as well, in the right hand
  and in the left (n=1 each). **It is the place in the frame's work it is asked from that decides.** WHY the place matters is not known `[hypothesis: a per-thread or per-update context of the
  effect system]`.
- The M1911 never minded: it has a flash of its own (`_VfxMuzzleFlashCustom` set, the LEMI's is nil) `[inferred: it takes the other branch of callWeaponEffect]`.

**Built, compiled, 39 no-game checks pass, NOT RUN at the time of writing (`spare10`, `ef64707bb0d1247e`):** the gate still says yes to a shot; the shot itself is made in the same frame from inside
that gun's own `update` (hook on `app.WeaponGunCore.update`, main thread only, one shot per yes); if the update does not come by the next frame it is made at the gate after all. This bends rule 8
("a hook makes no game call") on purpose, for this one call and on the main thread only: anywhere else the LEMI has no flash. A shot that throws after its round has gone still counts as a shot.

**The M1911 fires on while the trigger is held, in the right hand too, with no spare out** `[verified-live 2026-12-30, simulator, n=1 each]`: RT 0.15 s 6 -> 5, 0.40 s 6 -> 4, 1.5 s 6 -> 1; the LEMI one shot a
pull (0.4 s and 1.5 s: 6 -> 5). It is the game's own rule, `app.WeaponGunCore.enableFullAuto()`: M1911 true, LEMI, M1897 and F2 false. The spare now asks the gun the same question (before: always one a pull).

**Error lines after every load** (about 130, `CharacterUpdater.get_equipController`, null): the spare looked for the hand's equipment before the player's parts were there. Fix in `spare10`: no look until the hands
have been the player's once after a load.

**Built in `spare9`, never run:** the spare is not drawn while a scene runs or the game moves the arms, and drawn again after.

**Robot, more passes on `4cf10004dc8fa11b`** (n=1 each): `spareload.py` (a load with the spare out: clean, the menu button works with it out), `dryround.py`. The right-handed round so far: accround, medround,
healgrab, boltrightround, breechround (hand cannon, GM 79, Wolfsbane), dryround pass; 22 still open in the queue. The queue's `soundround` line had no argument and counted as a fail (the list was wrong, mended).

## 15. An idea for the left-handed profile that would save most of section 3 (RE8-274), NOT TRIED

Leave the main gun the game's RIGHT-hand weapon in every respect and only hang its body on the left hand: re-parent it from `R_Wep` to `L_Wep` with the mirrored place. Then the reload moves, the menus, the holster slots, the
shot, the flash and the sounds stay the game's own right-hand ones, and praydog's aim follows by itself, since it takes the ray from the weapon's own `MuzzleJoint` wherever that hangs
`[inferred-static: re8_vr.lua]`. What is left for us: `sides::gun_is_in(true)` always on, LT and RT and the two grips swapped where the pad is read (as `menubutton.cpp` does), zones and spots mirrored by the table.
The trial is written: `tools/sim/mainleft.py` with `q_main_left.lua`; it is run after the right-handed round, since it can disturb the other checks.
Parts that still name a side (lines): wall 7, shells 7, gateload 7, leftgrip 6, armstretch 6, puppet 4, breech 4, boltright 4, holsters 3, tablets 3, sleephands 3, rec 3, doors 3, bbutton 3, backspots 3, smoothgate 2,
kick 2, bodyposer 2, and one each in fingerwall, reload, sparefire, options, nodock, medhand, carryarms; steer too.

## 16. Section 14's fixes run, and one of them corrected, 2026-12-30 22:0x (test DLL `e10275cf60ac88c0`, not a numbered build, not worn)

**Corrects section 14: "main thread only" was wrong.** On `ef64707bb0d1247e` the LEMI still broke off 5 of 6 shots: the gun's own `update` runs on a helper thread most of the time (LEMI 167 of 197 updates, M1897 173, M1911 168)
and my hook waited for the main one. The game does the same with its own shot: the right hand's `shoot`, `createBullet` and `callWeaponEffect` were on a helper thread in 5 of 5 shots, during `UpdateBehavior`, inside none of
`PlayerUpdaterFPS.update`, `PlayerGun.update`, a gun's `update` `[verified-live 2026-12-30, simulator, n=5 and n=6]`; the caller is most likely the player's action tree `[inferred]`.
**Now:** the hook makes that one call (`shoot`) on whatever thread the update runs; the line of the shot is worked out before it at the gate; the count, the kick, the rumble are the main thread's in the same frame, `shootEnd`
and the clip at the next frame's gate. This is the mod's one exception to rule 8, written in `sparefire.h`.

**The error lines after a load:** the hands' flag was no help (it says yes by then). The updater's own `isSetupFinished` is: 118 lines before, 0 after (n=1 load each).

**Robot, all on `e10275cf60ac88c0`** `[verified-live 2026-12-30, simulator, n=1 each]`:
- `spareshot.py lemi` PASS: 6 pulls, 6 shots, all in the gun's own update (4 on a helper thread), none broken off; the kick 8 to 9 cm, as the LEMI's in the right hand (8.7, 9.0, 9.9); the M1911 kicks 2.2 to 2.3 in either.
- `sparemany.py` (new) PASS: both guns fired in the same frame 18 times: 18 and 18 rounds, 16 of ours on a helper thread, no error line.
- `sparescene.py` (new) PASS: "the game moves the hands" said by a script (not a real scene): the spare is not drawn, stays out, LT does nothing; after it drawn again and firing.
- `spareaside.py` PASS on the build before (`ef64707bb0d1247e`): the spare put aside with its magazine out, the LEMI drawn beside it, fired, put back, taken out again: nothing came for free; the hip then gave the magazine.
- The rest of the spare's set and the right-handed round: in the robot's queue (RT-075 to RT-109).

**Still nobody has seen:** a hit on an enemy, the flash by eye, the sound by ear, a door, a real scene, anything in the headset.

## 17. The short way, what the script layer needs (read 2026-12-30, our `lua/re8_vr.lua`; nothing changed yet) `[inferred-static]`

Only if the trial of section 15 says the gun stays on the left hand. The layer is our own copy, so the swap is made in it, not on the pad afterwards:
1. **The buttons:** one function passes everything on to the game (lines 365 to 505). RT = shoot, RG = aim, the bomb's wind-up, `is_holding_left_grip`, A, B, X, Y are each read there from `right_joystick` or `left_joystick`,
   two locals set at its top. A `holder` and a `worker` beside them, chosen by the profile, cover RT, RG, the bomb and the left grip in 6 lines. The movement and turning sticks and their clicks keep their side (Tefa 2026-12-30:
   "no they stay the same").
2. **The swing of a melee weapon:** lines 1721 to 1757 take the right controller's speed and grip: the holder's instead.
3. **The rumble:** one place each for left and right (2186 to 2257, 1880 to 1887): the shot's goes to the holder.
4. **The aim:** nothing. It is read off the gun's own `MuzzleJoint` (204 to 254).
5. **Who is the holder in our plugin:** `sides::gun_is_in(true)`; the table (`sidestable.h`) already gives the holder's and the worker's grip, trigger and buttons.
**Not decided, for Tefa when it is there to try:** whether A / B and X / Y change hands too in play (magazine out is B, on the hand that holds the gun: with the gun left that would be Y), and that menus keep the buttons as they are.

## 18. PAUSED on Tefa's word, 2026-12-30 22:2x ("can it be paused until later tonight?")

**The state:** Village closed by its own quit, b325's own library back in the game folder (hash `ca5c760c41278b5e`, the ten scripts beside it were never changed), the probe out, the robot off. The test library with
the spare is `e10275cf60ac88c0`; it can be built again from this commit.
**The right-handed round on `e10275cf60ac88c0`** `[verified-live 2026-12-30, simulator, n=1 each]`: tiltlook, gripround (24 of 24), maground LEMI F2, seconds right_hip and left_shoulder, bombhip, holsters, potround swap, trip, steerround
F2 M1897 LEMI and F2:mag, rackround LEMI and SYG-12 empty, pumpround W870, spareround M1911, magseen (3 guns), slowpull and slowpull worn, caseround, hammerround: all PASS. No right-handed fault found so far.
Two of the TESTS were wrong and are mended: `bombhip` met an F2 that an earlier check had left in the left hip (it clears the spot now: `q_freespot.lua`) and knew only one wording for an empty spot.
**`optround` FAILED on 2 of its checks, to be run again (RT-096):** (a) "the menu button: the mod sees the pause menu": the press reached the game's pad by our log and no pause menu was seen; one lost press was seen before today as well
(section 14's `spareload`), cause not known; (b) "the free left hand too": the test looked for a log line I had reworded the same day; the hand itself was smoothed (1.33 mm raw, 0.48 mm smoothed). The test knows the new words now.
**Left, in this order:** the 11 open rows (`testq.py list`), the numbered build b326 for a wear, then the trial of the short way (`mainleft.py`, sections 15 and 17). Gold Digger has not read today's logs yet.
