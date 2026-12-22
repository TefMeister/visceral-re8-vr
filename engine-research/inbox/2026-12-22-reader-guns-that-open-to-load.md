# 2026-12-22 reader: RE8-224, the guns that open to load, as the old build (b178) had them

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/` (`breech.cpp` 912 lines, `gate.cpp` 799, `drumrounds.cpp` 499, `player.cpp`,
`reload.cpp`, `pairs.cpp`, `settings.h`) and `dev-archive/native/lua/visceral_re8_gl_rounds.lua` (354).
Rebuild 2 = `dev-archive/rebuild2/`. Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a
note says it was measured, worn or run. Line numbers are the old files' as they stand today.

## 0. The three families and their guns

Old `weapons.cpp:45-47`, the same rows in rebuild 2 `gun.cpp:46-48` `[inferred-static]`:

| family | id | name | table |
| --- | --- | --- | --- |
| swing-out drum | `ri3116_Inventory` | Handcannon PZ | `R::ROUND, S::PISTOL, B::CYLINDER` |
| loading cover (gate) | `ri3008_Inventory` | M1851 Wolfsbane | `R::ROUND, S::PISTOL, B::CYLINDER`, and `GATE_GUN` (`settings.h:288`) |
| break action | `ri3023_Inventory` | GM 79 | `R::ROUND, S::LONG, B::BREAK` |

No Mercenaries / Shadows of Rose copies of these three are in either table. The Wolfsbane is told apart from the
Handcannon only by its id (`gate_gun()`, `breech.cpp:89`).

Joints, from the gun survey (`dev-archive/recon/2026-10-24-gun-survey/survey-log.txt`) `[reported, 2026-10-24]`:
- **Handcannon** `ri3116`: root, Body, Trigger, Hammer, **Cylinder**, **Bullet00..04** (under Cylinder), **Lid**, vfx_muzzle.
- **Wolfsbane** `ri3008`: root, Body, Trigger, **Hammer**, **Cylinder**, **Five_Bullet00..04** and **Seven_Bullet00..06**
  (both sets under Cylinder; the bigger drum is an upgrade), **Lid**, vfx_muzzle, vfx_muzzle2.
- **GM 79** `ri3023`: root, Body, **Carrier** (the barrel; under Body), **Ammo01..04** (under Carrier), Sight,
  Chain01_00/_end, vfx_muzzle1, **vfx_muzzle2** (all under Carrier), **Lever** (the latch; under Body), Trigger, Chain00_00/_end.

Shared game calls for the count (old `player.cpp:183-300`) `[inferred-static]`; `work()` is the gun's item record, `gun()` the
`app.WeaponGunCore`:
- loaded: `get_includeStackSize` on the record (fallback `getBulletNum` on the gun); capacity `getMaxIncludeStackSize`;
  infinite ammo `get_isLoadNumInfinity`.
- set loaded: `set_includeStackSize(System.Int32)` on the record.
- one round in from the carried ones: `WeaponGunCore.reload(int)` with 1 (`game_reload`, `player.cpp:241-250`); `reload()` fills.
- carried: `getBulletItemID()` (the exact 0-parameter overload: "by bare name found the (int) overload and read 0",
  headset 2026-10-18 `[reported]`), then the inventory's `getTotalStackSize(id, false, false)` (3 parameters).
- A round by hand is `reload.cpp:230-243 insert_round()`: `game_reload(1)`, sound code `SFX_SHELL_IN` (11), the game's own
  finger clip `round_in`. A round that was taken OUT by hand ("pocket") goes back in with `set_loaded(loaded + 1)` instead,
  because it never left the carried count.
- Fire is refused while open: `breech::blocks_fire()` (`breech.cpp:209`), read by old `reload.cpp:895`.

## 1. The swing-out drum (Handcannon PZ)

**What is drawn: nothing moves.** `breech.h:10-11`: "The cylinder / barrel is not drawn moving yet"; `pose_point()`
(`breech.cpp:881-910`) writes a joint only for the GM 79 and the Wolfsbane. The Handcannon's drum swinging out is state and
sound only: no joint, no axis, no degrees exist for it in the old build `[inferred-static]`. Its `Cylinder` and `Lid` joints
were never written. (So the "which axis" answer for a swing-out crane is: not known; nobody measured it.)

**Open** (history in `breech.h:1-32`, `breech.cpp:199-201`):
- 2026-10-19 first cut: right B, or a flick of the gun hand rolled left; closed by B or the opposite flick.
- 2026-10-27 (Tefa: "B does not open the drum, only LG at the drum does"): LG at the drum docks the left hand (the DRUM dock
  of `pairs.cpp:40, 98`; zone `DRUM_ZONE_M = 0.06 m`, `DRUM_OFF{0, 0.04, 0.08}` from the gun hand, `settings.h:203`), then
  **LG + LT held and the left controller dragged out to the gun's left** by `DRUM_DRAG_M = 0.05 m` until it "clicks" open
  (`drum_dock_frame()`, `breech.cpp:271-291`; `across()` = the left controller's sideways offset in the right controller's
  own axes, `:219-224`). LT let go before the click: nothing.
- 2026-11-01 (Tefa: revolvers' handle zone moved under the grip, it overlapped the drum's on the Handcannon and "took the
  hand meant for the drum"): `HANDLE_OFF{0, -0.09, -0.02}`, `HANDLE_ZONE_M 0.08` (`settings.h:198-202`) `[reported]`.

**Load, one by one** (`breech.cpp:292-311`): rounds come ONLY from the pouch (2026-11-01 21:1x, Tefa: "please leave only the
trip to pouch one"): a pouch grab takes exactly as many as the free chambers need (`free_chambers()` = capacity - loaded -
spent casings still in, `:324-330`). With the hand docked on the open drum, each **LT press** puts one in
(`reload::insert_from_hand()` -> `insert_round()` -> `reload(1)`), a rumble on the left hand. While rounds go in the hand
eases to a "loading place" `DRUM_LOAD_HAND_OFF{0, 0.02, -0.05}` from the dock over `DRUM_LOAD_EASE_SEC 0.15`
(`settings.h:213-214`; "a first guess, Tefa fine-tunes").

**Close** (`breech.cpp:305-310, 233-260`): LT on the open drum with no round in the hand closes it; or, hand off the drum,
the gun hand's swing right or kick up (Andyalpa's RE7 gesture `try_close_motion`): `swing_close()`, window 0.035-0.17 s,
right = 0.07 m and 1.3 m/s, up = 0.08 m and 1.6 m/s, 0.8 s cooldown; "firmer than Andyalpa's RE7 numbers (were 0.04 m /
0.85 m/s right, 0.05 m / 1.15 m/s up)" after Tefa, worn 2026-11-01: "flick is too sensitive" (`settings.h:215-222`)
`[reported]`. A flick (roll rate over `BREECH_FLICK_DEG_S 420`, smoothing 0.6, cooldown 0.35 s) only ever closes.

**Spent casings** (`breech.cpp:604-611`): every shot seen while closed adds one to `g_spent_n`; with the drum open and the
muzzle tipped up at least `DRUM_TILT_DEG 30` (`muzzle_up()`, `:225-230`) ALL spent casings "fall out" at once: a counter
reset, the sound code `SFX_MAG_OUT` and a rumble. **Nothing is drawn falling** for the Handcannon `[inferred-static]`.

**Sounds:** open / close = `bolt_click.wav` played with Windows `PlaySoundW` from `reframework/data/visceral_re8/sfx/`
(`click()`, `breech.cpp:132-138`), not a game sound. Round in = sound code 11; for `3116` that maps to the Wolfsbane's
`wwise:315834017` (RI3008_SE_RELOAD_BULLET) through `VARIANT_OF` (`visceral_re8_sounds.lua:531-535, 553`).

**Worn or not:** the robot ran it on 2026-11-23: "cylinder OPEN (dragged open)", 5 rounds from the pouch, one per LT, 3
loaded `[verified-live, n=1]` (`modding-notes/2026-11-23b-...:131-136`) `[reported]`. Round 2 (23c:116) lists the Handcannon
as NOT looked at for poses. A known mismatch (`2026-11-04-the-games-fingers...:41-43`): "the game loads it with the RIGHT
hand; our breech code loads it with the LEFT", so its `round_in` finger clip may look wrong (untested). I found no note of
Tefa wearing the Handcannon's drum drag; treat the feel as unworn.

## 2. The Wolfsbane through its loading cover (gate.cpp + breech.cpp + drumrounds.cpp)

Worn a lot: `modding-notes/2026-11-02-the-wolfsbane-by-hand.md` (builds b041-b052, Tefa in the headset): "the reload system
works and feels awesome!" `[verified-live 2026-11-01, headset, n=1]`, "the bullets are counting right!", fanning "shooting
works" `[verified-live 2026-11-02]`; the 2026-11-06/07/11 changes below quote Tefa wearing them; robot 2026-11-23c:9-11 ran
the whole load five times `[reported]`.

**Joints and their moves** `[inferred-static]` unless noted:
- **`Lid`** (the cover): local rotation = rest * turn about `LID_AXIS{0,0,1}` by `LID_OPEN_DEG 80` over `LID_SWING_SEC 0.12`
  (`breech.cpp:886-909`; `settings.h:289-291`). Rest read once (`get_LocalRotation`). "The cover's swing is a first guess,
  tuned live by lid_swing.json"; the shipped file is `{"axis":[0,0,1],"deg":80,"sec":0.12}`. Shut = nothing written (the
  animation's own pose stands). The Lid joint is the cover's HINGE, not the hole (see cases).
- **`Cylinder`** (the drum): local rotation = rest * turn about `GATE_CYL_AXIS{0,0,1}` by `360 / capacity` per chamber,
  drawn over `GATE_CYL_TURN_SEC 0.08` (`turn_drum()`, `gate.cpp:477-501`), or frame by frame from the game's `round_in`
  clip (2026-11-08, Tefa: "only half of the solution if the drum doesn't travel frame by frame as well").
- **`Hammer`**: local rotation = cocked (as read at the dock) * turn about `GATE_HAMMER_AXIS{1,0,0}` by
  `GATE_HAMMER_DOWN_DEG -35` ("a first guess"), only during the press (`hold_hammer()`, `gate.cpp:754-786`).
- **`Five_Bullet00-04` / `Seven_Bullet00-06`**: the rounds, one joint per chamber, used by `drumrounds.cpp` for the round in
  the hand, the rounds in the palm and the falling case.
- Player joints used: `R_Thumb1-3` (held still / flicked), `R_Thumb3`, `R_IndexF3`, `R_IndexF1`, `R_Hand`, `R_PinkyF1`.

**Open / close:**
- **Right B** (`breech.cpp:637-643`). 2026-11-01 22:4x, Tefa: "with the wolfsbane magnum revolver i got it wrong, that needs
  B to open the reloading cover". Since 2026-11-06 B first LIFTS the right hand on the gun so the thumb goes over the hammer
  (`GATE_LIFT_SEC 0.35`, `GATE_LIFT_OFF{0, 0.025, -0.01}`, a roll of `GATE_LIFT_DEG 15` about the barrel), THEN the cover opens
  with a thumb flick (`R_Thumb1-3` each `GATE_FLICK_DEG -35` about its own Z over `GATE_FLICK_SEC 0.25`); the hand stays
  lifted while open. Tefa: "thumb flicks it the right way, nice! please use the same flick when closing too" `[reported]`.
- Close: right B again; or by itself when the drum is full or the right hand is empty: the right hand glides back to the grip
  (`GATE_RETURN_SEC 0.25`), "then the thumb shuts the cover".

**The hold while open** (the phases, `gate.h:13-22`, `gate.cpp:617-694`): with the cover open, ANY fresh LG takes the gun into
the LEFT hand (2026-11-01 23:0x, Tefa: "LG anywhere will smoothly but quickly take the left hand to the weapon ... and
release the right hand"). It is rack_right.cpp's method: the gun's `via.Transform` written where the left controller carries
it, the left hand drawn at the drum (`Cylinder` joint + `GATE_LEFT_OFF{0,-0.04,0}`), the right hand free. Follow smoothing:
`GATE_HELD_FOLLOW_SEC 0.03` (2026-11-06, Tefa: "must not be frozen but move normally, frozen works with rifle but it's weird
when handling a single hand weapon"; was the rifle's 0.40) `[reported]`. The left hand's turn at its first dock is kept per
gun in `gate_turns.json` (2026-11-02, Tefa: the hand docked "at an angle my hand currently is").

**Rounds in, one by one, by the RIGHT hand** (`right_hand()`, `gate.cpp:388-446`):
1. **RG** at the left-hip pouch (`reload::pouch_dist(RIGHT) < POUCH_ENTER_M 0.15`): `n = min(free chambers, carried)` rounds in
   the right hand (no game call yet). RG let go: they go back.
2. RG held within `GATE_DOCK_M 0.10` of the cover (`Lid` joint + `GATE_RIGHT_OFF{0,0,-0.03}`): the right hand docks there.
3. **RT** there: `reload::insert_direct()` -> `insert_round()` -> the game's `reload(1)`. The first round needs no turn.
4. **LT** turns the drum one chamber before the next round (refused with a deny buzz otherwise): "LT is used to rotate the
   drum after each bullet insert ... which makes the old casing fall out automatically, regardless of the angle".
5. Hand empty or drum full: RETURN, the cover shuts, HANDOVER (0.30 s) back to the right controller; the left hand STAYS
   (2026-11-06: it glides from the drum to the game's own two-handed hold over `GATE_STAY_GLIDE_SEC 0.25`, Tefa: fingers
   "standing still on" a turning drum looked wrong) until LG is let go.

**How the rounds look** (`drumrounds.cpp`): the round in the right hand is a chamber's own round joint written in the world
between the right thumb and index tips (`carry_pose()`, `:205-221`; turn `DRUM_ROUND_HAND_YPR{0,-90,0}`: "b074 (90 about X)
faced LEFT (Tefa)", "b075 (+90 about Y) faced Tefa: turned 180" `[reported]`); the rest of the grab lies in a row across
the palm (2026-11-11, `DRUM_PALM_STEP_CM 1.3`, `DRUM_PALM_OFF_CM{0,0,2}`), drawn with round joints of chambers that show
nothing. How the GAME shows a filled chamber was not known, so both ways are handled: the mesh part that comes on when the
count goes up by one is learned live (`learn()`, `:183-203`, `getPartsEnable` / `setPartsEnable` on the gun's
`via.render.Mesh`; first guess = the gun's `switchVanishEmptyPartsDisp` list when `IsEnableVanishEmptyPartsDisp` and one part
per chamber), and a joint the game scaled to ~0 is drawn at full size. On RT the round travels from the hand to just behind
the cover (`DRUM_INSERT_REACH_S 0.10`, `DRUM_ENTRY_BACK_M 0.03`), then is pushed in (`DRUM_INSERT_PUSH_S 0.12`,
`DRUM_PUSH_IN_M 0.03`).

**Spent cases** (`breech.cpp:147-152`, `gate.cpp:590-592, 394-397`, `drumrounds.cpp:447-478, 418-438`):
- Count: at the opening every empty chamber holds a spent case (2026-11-06, Tefa: "old spent rounds are not coming out at
  all": only shots seen by the mod had been counted).
- One comes out as the cover opens (`DRUM_CASE_AT_OPEN_S 0.15` later; Tefa 2026-11-06: "must automatically throw out one
  casing, so the chamber looks empty"), then one per LT turn (after the turn + `DRUM_CASE_AFTER_TURN_S 0.05`).
- Drawn by us: a chamber's round joint slides back out of the hole (`DRUM_CASE_SLIDE_S 0.15`, ends `DRUM_CASE_OUT_M 0.035`
  behind), then falls: start speed `DRUM_CASE_OUT_MS 0.4 m/s` backwards, `-4.9 t^2`, tumble `DRUM_CASE_SPIN_DEG_S 540`, gone
  after `DRUM_CASE_FALL_SEC 0.6`; its chamber is then drawn empty (joint scale 0, re-written every frame because "the game's
  animation writes the drum's joints every frame", 2026-11-07 Tefa: "they get filled again before i actually put the bullet
  in"). No floor, no landing.
- The hole: the chamber nearest the `Lid` joint, then `DRUM_HOLE_STEP -1` on (2026-11-06 Tefa: "spent casings coming out of
  the wrong hole"; 2026-11-07: "rounds go into the one below the chamber guard, so has to be the previous one") `[reported]`.
- The game's own throw is also tried: `get_cartridgeJoint` on the gun, then `ejectCartridge` (`DRUM_TRY_GAME_THROW`); the
  survey shows NO `Cartridge` joint on either revolver, so this most likely logs "no cartridgeJoint" `[inferred-static]`.
- A full hand uses every round joint, so a falling case borrows one from the palm (2026-11-11).

**The hammer and fanning** (cover shut; `gate.cpp:263-356, 628-651`): LG anywhere puts the left palm on the `Hammer` joint
(+ `GATE_HAMMER_OFF{0, 0.035, -0.02}`). A shot leaves it "down"; LT presses it (`GATE_PRESS_SEC 0.25`, `GATE_PRESS_M 0.02`):
at the bottom it is cocked and the drum turns one chamber. With RT held the press also fires. Game internals used
`[verified-live 2026-11-02]` per the note: fields `readyShootBySequence`, `readyShootByTimer`, `readyShootByTriggerBack` and
`ShootableTime` on `app.WeaponGunCore` (the game's is 1.5 s; set to `GATE_FAN_SHOOTABLE_S 0.05` while the palm is on the
hammer so the game's own shot fires WITH its muzzle flash); fallback `app.PlayerGun.requestShootForProcess` +
`requestShootForProcessEffectOnly` (Tefa: "shooting works, but the muzzle don't flash"). While on the hammer the right thumb
bones and the drum are written by us so the game cannot cock or turn them (Tefa 2026-11-01 23:5x, 2026-11-06).

**Sounds:** drum turn = sound code 13 = `wwise:372434422` (RI3008_SE_MVT_CYLINDER_ROLL; 2026-11-06 Tefa: "chamber turning
sound is still not playing": code 9 had no sound on this gun); round in = 11 = `wwise:315834017` (RI3008_SE_RELOAD_BULLET);
a case out = 12 = `wwise:719712247` (RI3008_SE_EJECT_BULLET); all through `via.wwise.WwiseContainer.trigger(System.UInt32)`
(`visceral_re8_sounds.lua:531-535`). Cover open / shut = `bolt_click.wav`; hammer cocked = `dry_hammer.wav` ("the same
recording as the empty click: SND_MOT_RI3008_SE_MVT_PRE_SHOT"), both `PlaySoundW`.

**Left unworn / open in the note:** "Tefa has not worn the second fix yet" for the game still cocking the hammer
(`2026-11-02-the-wolfsbane-by-hand.md:35-42`). The hand places are "first guesses, tuned live in lid_swing.json".

## 3. The GM 79 (breech.cpp + gl_rounds.lua)

**Joints and their moves:**
- **`Carrier`** (the barrel, sight and muzzles hang from it): local rotation = rest * turn about its own **X** by
  `BREAK_OPEN_DEG 40` * `g_ang` (0 shut .. 1 open) (`breech.cpp:903-909`). "tips muzzle-down about its own X when open; 40 deg
  found live on the simulator" (2026-11-01, `settings.h:224-226`) `[reported, simulator]`. Written at LateUpdateBehavior post,
  PrepareRendering post, BeginRendering pre; shut = not written.
- **`Lever`** (the latch): local rotation = rest * `BREAK_LATCH_DEG 28` about its own `{0,1,0}` over `BREAK_LATCH_TURN_SEC 0.08`
  ("set by eye from the six views", 2026-11-23) (`lever_point()`, `:651-672`).
- **`Ammo01`** = the case at the chamber's back (local z -0.097 under Carrier); **`Ammo02` / `Ammo03`** = the fronts 4.5 cm
  ahead (z -0.052); **`Ammo04`** (z -0.037): "measured flat" b174, 2026-11-25 (`breech.cpp:692-695`) `[reported]`. Carrying
  `Ammo01` alone made a live grenade look spent (Tefa: "live grenade doesn't have a live head"), so the three fronts ride
  along (`carry_warheads()`, `:864-877`).
- **`vfx_muzzle2`** (under Carrier) = the chamber end, the insert point. Measured live (`q_gm79_insert.lua`, robot, barrel
  open): the old guessed point was "3.8 cm right of the gun's centre line, 4.7 cm under and 8.2 cm behind" it (b168,
  Tefa: "the shell insert point is off to the right by quite a bit") `[reported]`.
- The top hold: `BREAK_TOP_HOLD{0, 0.069, 0.058}` m from `Carrier`, its own axes ("6.1 cm up, 26 cm forward in the gun at rest;
  the hinge is at 20.2, the sight 29.8; the bore's line 2.3 up", b170, Tefa: "further forward please") `[reported]`.

**Open / close** (Tefa's design b152, 2026-11-23, `breech.cpp:44-48, 488-571`):
1. **Right B**: the right thumb goes onto the latch (Hand Poser right spot 5) for at least `BREAK_LATCH_FLICK_SEC 0.25` (as
   long as B is held), then flicks on release: the latch opens (spot 6), `dry_click.wav`, a rumble. Only with the barrel
   shut. No shot while the latch is open or the barrel is off shut.
2. Then either a **flick of the gun hand muzzle-down** (pitch rate <= -420 deg/s): the barrel FALLS open (start
   `BREAK_FLICK_START_PER_S 2.0`, speed-up `BREAK_FALL_PER_S2 14` whole swings/s^2, "0.38 s from shut"); or **LG + LT on the
   barrel** (the top hold, or since b176 the front grip too, `BREAK_FRONT_GRIP_MOVES`) and the hand moved DOWN: the angle
   follows how far the left controller is below the gun hand, straight down in the room (`left_down_m()`; "the first cut
   used [the gun hand's own axes]: no pull was seen"), full swing = `BREAK_LEVER_M 0.18` * 40 deg in radians, about 12.6 cm.
   Let go part way: it falls open (gravity); let go within `BREAK_SHUT_PART 0.06` of shut: it clicks shut.
3. Close: the hand lifts it shut, or a flick up (rate >= +420 with the barrel more than half open) swings it shut over
   `BREAK_SWING_SEC 0.15`. Once shut the thumb flicks the latch shut BY ITSELF (b174 / b176, Tefa wearing b175: "the guard
   still has to be closed by hand, it has to close automatically once the barrel has closed") `[reported]`.
- History: 2026-10-27 LT on the front grip opened it; 2026-11-01 Tefa: "please disable B opening and closing the grenade
  launcher"; b170: "delete the part where i can grab and open the barrel from the front part"; b176 put the front grip back
  after Tefa wore b175 ("LG + LT at the lower dock does not open the launcher"). The front-grip question flipped three times.

**The dock has two places** (`measure_mouth()`, `:725-780`): on TOP of the barrel ahead of the hinge (move the barrel) or at
the CHAMBER END (load); at a fully open barrel with work to do (a spent case, a round in the barrel or the hand) it is
whichever is nearer the left hand (b174, Tefa: "pressing LG around the front part makes the hand teleport"). It never
changes while docked. The INSERT dock is offered only once the latch is open (`pairs.cpp:101`). `INSERT_ZONE_M 0.07`.

**Rounds in and out** (`breech.cpp:346-437, 598-621`):
- A shot while shut sets `g_spent`: "the spent case stays in until taken out".
- **The spent shell is pulled out by hand** (b170): LG docked at the chamber end, **LT** puts thumb and finger on it (Hand
  Poser spot 24), then the left controller pulled `BREAK_SPENT_PULL_M 0.10` along the barrel's way out (-z of Carrier,
  measured in the right hand target's frame); let go early: it slides back in. Out: it is in the left hand (spot 3 stage);
  **LG let go throws it away (it just vanishes: no fall, no floor**; Tefa's b17x list: "a dropped spent shell just vanishes").
- With a live round already in the hand the pull is followed by an automatic push (`BREAK_PUSH_SEC 0.35`, spot 25):
  `insert_from_hand()` -> `reload(1)`; the spent shell stays in the palm (`BREAK_SPENT_BESIDE{0, 0.035, 0}`) until LG lets go.
- LG held into the pouch with the spent case in hand also takes a live round (2026-11-02, "Tefa's three ways").
- A fresh grenade goes in only once the spent case is out (`breech.h:27-28`). A round that went in by hand is "held" (the
  hand stays on it) until LG lets go.
- **A LIVE grenade can be pulled out** the same way (b174): `set_loaded(loaded - 1)`, the round counted as a "pocket" round
  in the left hand; LG let go puts it back in the pouch.
- Sounds: case / round out = sound code 9 (`SFX_MAG_OUT`); round in = 11 = `wwise:194076821` (RI3023_SE_RELOAD_B); the
  GM 79's `wwise:1523159280` (RELOAD_START, "barrel opens") and `wwise:3941260967` (RELOAD_END, "barrel shut") are listed
  as codes 12 / 13 "not wired yet" (`sounds.lua:528-530`); open / close actually plays `bolt_click.wav`, the latch
  `dry_click.wav` (b176, Tefa: "we need a different sound for the guard, something subtle and clicky").

**The ammo kind** (b174; `breech.cpp:439-480`, `player.cpp:251-300`), `[verified-live 2026-11-25, n=1 each]` flat per the
comment:
- Read: `get_usingBulletIndex` / `get_usableBulletNum` on the gun, `getBulletItemID(int slot)`; the loaded round's kind is the
  item record's `get_includeItemID`, NOT the slot.
- Change: `set_requestedUsingBulletIndex(slot)` + `applyRequestedBulletIndex()` "changes only the slot (the counter)"; the
  loaded round keeps its type; `reload(n)` takes rounds of the record's id. So the swap gives the loaded rounds back, writes
  the record's `IncludeItemID` field, switches the slot, and reloads as many.
- Trap: "A round given back through the game's addItem lands in a HIDDEN stack (slot -1) the carried count does not see", so
  rounds go back by adding to `StackSize` of the visible stack (`<items>k__BackingField`, each item's `<work>k__BackingField`:
  `ItemID`, `IsHidden`, `SlotNo`, `StackSize`). Refused when no stack is left to go back on ("a round is never lost").
- Gesture: right stick click held `BREAK_AMMO_SWAP_HOLD_S 0.2`, or LG held + LT at the pouch.
- Item ids, "MEASURED 2026-11-25 (/lm) from the GM 79's own spec": **1927571624 explosive** (short name ri2042),
  **1583016682 flash** (`dev-archive/native/data/visceral_re8/shell_bands.json:80-87`) `[reported]`. Village has only these two.

**The coloured rounds: our own models and materials, not mesh parts of the gun** (`visceral_re8_gl_rounds.lua`):
- Why: the gun's grenade "was never found among its mesh parts" (b170: the gun-copy showed no grenade), so parts could not
  be used `[reported]`.
- Files under `natives/stm/visceral/` (built by `tools/blender/build_gm79_spent_shell.py`, `tools/mdf_build_gm79_shells.py`):
  `gm79_spent_shell.mesh` (the game's case, scorched inside, a band in the base groove), `gm79_round_band.mesh` (the band
  alone, put on the gun's own live round), `gm79_live_explosive.mesh` / `gm79_live_flash.mesh` (whole live replicas, b176),
  `gm79_shell_<type>.mdf2` (one material file per type = the band's colour). All in `Ammo01`'s own frame.
- Type: `getBulletItemID()` on the held gun -> `shell_bands.json` "re8.ammo" -> "explosive" (gold, base colour 0.66 0.48
  0.18) or "flash" (blue, 0.144 0.24 0.54); unknown id = explosive. The spent shell keeps the fired round's colour.
- What is drawn (the plugin says over bridge slots 280-281 `S_GL_ROUND`: 0 nothing, 1 live, 2 spent): live -> the band on the
  joint; spent -> our spent shell on the joint and the game's case shrunk to `HIDE_SCALE 0.0005`; a live round in the hand
  with the spent one out -> our spent shell where slots 217-225 say; a live round still in the barrel while the gun's own
  round is in the hand -> our live replica (slots 283-290).
- Traps recorded: `setMesh` / `set_Material` take the HOLDER (`create_holder("...Holder")`), not the resource (b171 "drew
  nothing" `[verified-live 2026-11-25, n=1]`); a mesh must name the same materials in the same order as its mdf2; materials
  are preloaded once in play (the first load takes seconds and shows the checker pattern; on the title screen gun textures
  do not load); our objects hang under the gun's transform (`set_Parent`) and are placed in gun space after the arms; a joint
  set at BeginRendering "stops the engine drawing other things anew" (RE8-078), so the game's case is shrunk only at the
  earlier points; for a frame or two after a gun change the plugin's gun number still says GM 79 (check the object's name).
  The Lua makes and destroys objects at run time: against rebuild 2's rule 4 (design item 41 says REWRITE from the pool).
- Tefa worn: bands "they look great now!"; b174 colours x1.2 after "it is dim and needs to be a little brighter, but not by
  much at all, it blends in to the shell very well" `[reported]`.

**Worn or not (GM 79):** b170-b176 were worn by Tefa in steps on 2026-11-25 (the quotes above; note
`2026-11-25b-...:98-111`); the robot ran load / fire / spent-out on 2026-11-23c:16-27. b174's live pull and ammo change are
marked "installed, compile-checked, not worn" at line 124 of that note; the swap with a live round in hand was "Not run by
robot yet". The 40 degree barrel angle is simulator-only.

## 4. Rebuild 2: what is there

**`shells.h` / `shells.cpp` (270 lines), one round by hand, pump shotguns only** `[inferred-static]`:
- Flow: TAKE (LG pressed, or already held coming in, with the left controller inside the ammo pouch, room in the gun, rounds
  carried, the hand not docked) -> the shell is in the left hand: the pool's copy of the gun's mesh with its `Bullet` joint
  placed from the thumb, index and middle tips (`pool::want_mag_copy()` / `pool::mag_copy()`); IN (the shell within the port's
  reach of the gun's own `Bullet` joint at rest) -> slides in over `SLIDE_S`; at the end `gate::ask(gate::Kind::Reload, ...)`
  runs `ammo::load_from_carried(1)` (the game's `reload(int)`) and `ammo::tell_display()`, with pulses; LET GO before the
  port -> back to the pouch, nothing taken.
- It is gated by `shotgun()` (`shells.cpp:60-63`): `reload == ROUND && pump`. The three breech guns are `ROUND` but not
  `pump`, so nothing in rebuild 2 loads them yet.
- Reusable by another file: `shells::in_hand()`, `in_pouch()`, `tube()` (the shell as a shape the fingers close on),
  `reload::pouch_spot(room, radius)` ("shells.cpp uses it for any gun"), `ammo::loaded / capacity / carried / set_loaded /
  load_from_carried(n) / fill_from_carried / tell_display`, `gate::ask`. The pouch tracking, the settings file and the
  fingertip placement are file-local. The pool's copy picks its joint by `round_gun ? L"Bullet" : L"Magazine"`
  (`pool.cpp:621`): the Handcannon's rounds are `Bullet00-04`, the Wolfsbane's `Five_/Seven_BulletNN`, the GM 79's `Ammo01-04`,
  so a copy for these guns would fail at "the copy has no Magazine joint" until that name is made per gun.
- No ammo-kind call (slot, item id, give back) exists in rebuild 2's `ammo.h`.

**`gun.h`'s `Breech` enum:** used ONLY in the KINDS table (`gun.cpp:46-48`). A grep of `rebuild2/native/src` finds no other
reader of `kind->breech`, `CYLINDER` or `BREAK`.

**`leftgrip.h` parts and zone rows:**
- `enum class Part { NONE, GRIP, SLIDE, SLIDE_LEFT, MAG, MAG_HC }`: no part for a drum, a cover, a hammer, a latch or an
  insert point. `zone_of()` (`leftgrip.cpp:225-262`) looks rows up by `part_name()`: "grip", "slide", "slide-left", "mag",
  "mag-hc", in `zones.json` under "default" then under the gun's NUMBER ("3046"), the gun's own winning; a zone the gun does
  not have by its kind can be switched on per gun with `"on": true`. `GRIP` is built in for long guns only, `SLIDE` for
  `rack` guns, `MAG` for magazine guns: for the two revolvers (pistols, no rack, no magazine) NO zone is built in at all; the
  GM 79 (long) gets only `GRIP`.
- `rebuild2/data/zones.json` rows today: `default` {handle, slide, well}; `3042` {bolt, grip, mag, well}; `3036`, `3021`
  {pump, well}; `3046`, `3040`, `3047`, `3050`, `3122`, `3124` {mag, slide, slide-left, well}; `3048` {mag, well}. **No rows
  for 3008, 3116 or 3023.** The row names "bolt", "pump" and "handle" are in the file, but `zone_of()` as I read it asks only
  the five names above, so those rows look unread by it (worth a check before relying on them) `[inferred-static]`.
- `rebuild2/data/gripdata.txt` (kept holds) has LEMI lines only: no hold for any of the three guns.
- Old data worth carrying: `dev-archive/native/data/visceral_re8/grip_spots.json` has a two-handed hold for "3008"
  ("the game's grip", 2026-11-25) and "3023" ("yours", 2026-11-23); none for 3116. The old per-gun zones file was not kept in
  the archive (only two default-only copies), so the old DRUM / INSERT / HANDLE places are the `settings.h` defaults above.
- What a cylinder or latch could use: nothing ready-made. The pattern to copy is the `SLIDE` part: a zone anchored on a
  joint, a `partmove` "pulled" number, `jointwriter::ask_local_rotation` for the turn. New `Part` values (drum, cover /
  insert, hammer, top of barrel) and new zones.json row names would be needed.
