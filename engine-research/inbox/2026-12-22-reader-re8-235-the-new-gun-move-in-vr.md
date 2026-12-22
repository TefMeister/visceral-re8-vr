# 2026-12-22 reader: RE8-235, the game's "new gun found" move shown in VR, as the old build (b115-b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/lua/visceral_re8_newgun.lua` (194 lines); no C++. Notes:
`modding-notes/2026-11-08-the-new-gun-animation.md` (how the move was found), `2026-11-11c-...md:58-70` (b115).
Rebuild 2 = `dev-archive/rebuild2/`. Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a
note says it was measured, worn or run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. What it is, and where it stood

Tefa, 2026-11-08: "when finding a new gun in the game, the game takes over hands and plays the games original
animations in front of the player". Built b115 (2026-11-11). **Off by default and never worn**: "on the simulator the
arms pass very close to the eyes mid-move" (`newgun.lua:42`); one simulator picture "shows the sleeves filling the
lower half of the view, very close to the eyes, no gun in sight [n=1 picture]: whether the move reads well in VR is
not known" (`2026-11-11c...md:66-69`); the 2026-11-19 check: "38 PARTLY: the new-gun move b115, off by default, not
worn" `[reported]`.

## 1. What the game has (`2026-11-08-the-new-gun-animation.md`) `[reported, verified-live 2026-11-08, flat, n=12 guns]`

- The player's action trees (`via.motion.MotionFsm2` on `pl1000`; trees 1, 2 and 9 to 14) hold a step `Gun.GetWeapon`
  (also `Melee.GetWeapon`, `Gun.GetWeaponSp`). Its actions: `via.motion.Fsm2ActionPlayMotion` **bank 0, motion 2007**
  and an `app.MotionDelegateTagAction` tag `GunGetWeapon`. The knife's is **2006**. Bank 0 is the held weapon's own
  set, so every gun has its own 2007 (the W870's: `ch01_0000_Shotgun02_010_GetWep`, 130 frames).
- **The gun plays its own half**: the weapon's GameObject has its own `via.motion.Motion` (one layer) whose
  `GetWeapon` step plays the gun's own motion: **Wolfsbane 0, SYG-12 2, every other gun 3**
  (`it02_<nnn>_<Gun>_010_GetWep`, the same length as the arms' half). Parts that move: the Wolfsbane's `Lid` 62
  degrees, the W870's `Slide` 10 cm, the GM 79's carrier, the M1897's bolt, carrier and hammer, the pistols' slide,
  hammer and magazine (out about 20 cm), the F2's bolt (80 degrees) and magazine, the SYG-12's magazine and slide.
- **What starts it by hand:** `via.motion.TreeLayer.changeMotion(UInt32 bank, UInt32 id, Single start, Single inter,
  InterpolationMode, InterpolationCurve)` on the player's `via.motion.Motion` layers **1, 2, 9 and 10** with
  `(0, 2007, 0, 0..6, 2, 0)`, and on the gun's layer 0 with the gun's id in the same frame; "the game takes the layers
  back at the end".
- **What did NOT start it:** `app.PlayerMovement.requestUseGetWeapon(app.ItemCore)` (accepted, nothing played),
  `requestActionExternal("Gun.GetWeapon", 0, 0)`, `MotionFsm2.setCurrentNode("Gun.GetWeapon", layer, nil)` (accepted,
  the layers stayed on `Gun.ReadyIdle`).
- The game's own first-time flag "is very likely `GameRecord_ItemGetOnce` (a name in the program)" `[hypothesis in
  the note]`; never used.
- Take lengths at about 90 frames a second: Wolfsbane 245, W870 169, knife 308, GM 79 179, M1897 260, M1911 254, F2 313,
  LEMI 252, V61 317, SYG-12 272, S.T.A.K.E 249, Samurai Edge 250. The W870 take's hands relative to the camera: the
  left hand travels up to 44 cm, the right 22 cm `[measured]`. The per-frame takes are local only (the game's
  animation data): "getwep-takes/2026-11-08" on the old D: work folder, not in the repo.

## 2. What the old script did, step by step

Settings `reframework/data/visceral_re8/newgun.json`: `{ on = false, seen = { <gun id> = true } }`. Numbers
(`newgun.lua:25-39`): arm layers 1, 2, 9, 10; bank 0, motion 2007; gun layer 0, bank 0, gun motion 0 (`ri3008`), 2
(`ri3048`), else 3; `BLEND_FRAMES` 6.0; interpolation mode 2, curve 0; `START_AFTER_S` 0.8; `MAX_S` 8.0; `MIN_S` 0.5;
`END_MARGIN_FRAMES` 2.0.

1. **When** (`re.on_frame`, every 6th frame, `:139-150`): switched on, a player, the headset active, not in a
   cutscene; the gun in hand (found as in the smoothing script: the equipped object is an `app.WeaponGunCore`; its
   short id = the leading `ri<digits>` of its object's name) has been the same for `START_AFTER_S` 0.8 s ("its draw
   finishes first"), is not in `seen`, and no reload is busy. Then it is marked seen, the file saved, and the move
   started. "Every gun already on the save when this script first runs counts as seen only once it has been in the
   hand, so each plays once" (`:18-20`): the list is OURS, per install, not per save.
2. **Start** (`start()`, `:86-109`): `changeMotion(0, 2007, 0.0, 6.0, 2, 0)` on each of the player's layers 1, 2, 9, 10
   (any refusal aborts); the same call with the gun's id on the gun's layer 0 (a failure only logs "the arms play
   alone"); the first arm layer is kept to watch; the global `__visceral_newgun_playing = true`.
3. **Handing the hands over while it plays:**
   - the arm IK is skipped: the script chains itself into `__re8_arm_ik_update_override` (our entry in praydog's
     `update_hand_ik`, old `re8_vr.lua:821-833`) and answers "handled" while playing (`:112-121`), so praydog's layer
     does not put the arms on the controllers;
   - the plugin is told "cutscene": the bridge script adds `__visceral_newgun_playing` to its cutscene slot, "the
     switch every hand job of the plugin already stands down for".
4. **End** (`:128-137`): after `MAX_S` 8 s; or, after `MIN_S` 0.5 s, when the watched layer's `get_MotionID` is no
   longer 2007 ("the game took the arm layers back") or its `get_Frame` is within 2 frames of `get_EndFrame`; or no
   player. The global is cleared; "the controllers have the hands back the next frame".
5. **By hand:** the Emporium's Comfort switch and "Play the new-gun move again"; a REFramework menu node; the desk's
   file `newgun_cmd.json` (`play`, `forget`, `state`), looked at every 30 frames.

Seen `[reported, verified-live 2026-11-11, simulator, n=3, W870]`: "started on the gun's first time in the hand, the arm
layer ran frame 0 to 130, over after 2.13 s, the hands back."

## 3. What rebuild 2 already has

- **A "the game's own arms are showing" part with a scene list:** `gamearms.cpp` / `gamearms.h` (Rose carried): it
  decides from the running event, writes bridge slot 5 `S_GAME_ARMS`, and praydog's script skips `update_hand_ik`
  while it is set (`rebuild2/lua/re8_vr.lua:616-626`, our VISCERAL lines of 2026-11-26). `carryarms.cpp` holds the
  game's own arms steady meanwhile. **This is the rebuild-2 form of the old "arm IK skipped" half**, already wired
  through to praydog's layer `[inferred-static]`.
- **The one flag every hand part reads:** `ready::now().hands_are_players` (`ready.h:16-19`: false in a cutscene, with
  the game's own arms, when the hands are not the player's). Every hand part already stands down on it: the old
  "told cutscene" half.
- **Layer calls natively:** `fireclip.cpp` reads and drives `via.motion.TreeLayer` (`getLayer`, `get_MotionID`,
  `get_Frame`, `get_EndFrame`, `set_Frame`, `set_Speed`, `:78-79`) on the player's and the gun's `via.motion.Motion`.
- **The gate names it:** "a motion request" is in `gate.h:3-4`'s own list of things that must be asked of the gate.
  `changeMotion` on five layers is exactly that; it needs a new `gate::Kind` (e.g. `Motion`).
- **The gun and "first time":** `gun::now()` (id, kind, generation, object), `gunpick.cpp` (which known guns the case
  holds, once a second, RE8-174).
- **The parts that would fight it if not told:** `partmove.cpp` (it writes the slide / pump / bolt joint while it
  "drives" the part; with `keep_shut` it writes it EVERY frame for a pump or bolt gun that is due), `trigger.cpp`,
  `reload.cpp` (the magazine's joints), `fingerwall` / `gunshapes`. The gun's half of the move animates exactly those
  joints (section 1) `[inferred-static]`.

## 4. What rebuild 2 lacks (this is the port)

1. The start (five `changeMotion` calls through the gate), the watch (motion id, frame, end frame, the time limits),
   the first-time rule and its file.
2. A way to say "the game's own arms are showing" that is not a scene: `gamearms` decides by the running EVENT; here
   the reason is our own play. One more reason inside `gamearms` (it already owns `S_GAME_ARMS` and the stand-down),
   set by the new part while its move runs.
3. The gun's joints left to the game while it plays: the parts in section 3's last point must stand down on the same
   flag, and `partmove::keep_shut` must not hold a pump / bolt shut through the move (the W870's `Slide` travels 10 cm
   in it, the F2's bolt turns 80 degrees). Check that `hands_are_players == false` already stops each of them; the
   ones that only check "a gun is in hand" would write over the move.

## 5. To settle before building (the old open points, still open)

- **Does it read well in VR at all?** The only picture says the sleeves fill the lower half of the view. In rebuild 2
  the body is placed differently (bodyturn, the lean fix, the camera glide) and `gamearms` has a per-scene "body" and
  "head" switch for exactly this kind of thing (Rose). The first build should be play-on-demand only (a command in the
  app's file, as every robot proof uses), pictures from the head's own view at four moments of the move, and Tefa's
  look before any automatic play.
- **Which moment is "found"?** The old rule was "first time in the hand, 0.8 s after the draw", from our own list.
  Tefa's words are "when finding a new gun". The game's own pickup most likely calls
  `app.PlayerMovement.requestUseGetWeapon` itself (the note's guess) and, flat, plays the move then; what the VR layer
  does with it today on a real pickup is not written anywhere. Watch the first real pickup in rebuild 2 (the LEMI at
  the start of the village) with the log before deciding: if the game already asks for the move, the port is only
  "let the arms show it" (the `gamearms` half), with no `changeMotion` of ours at all `[hypothesis]`.
- **The list per save, not per install:** a new game started on the same install would never play any move again.
  If the game's own flag (`GameRecord_ItemGetOnce`, a guess) cannot be read, key our list by something of the save.
- **The left hand:** the move is two-handed (the left hand travels 44 cm). If the left hand is docked on the gun or
  holds a magazine when it starts, the old rule only checked "no reload busy"; rebuild 2 has more states (`leftgrip`
  docked, a shell or spare in the hand, boltright, a rack due). Start only with both hands free of jobs.
- **Ending early:** the game "takes the layers back at the end"; if the player puts the gun away or a cutscene starts
  mid-move, the old script only noticed through the motion id. Add: a new `gun::now().generation` or
  `ready::now().generation` ends it at once.

## 6. Proof on the robot

On demand, W870 in hand (the old test's gun): the log's "arm layer frame 0 to 130, over after about 2.1 s", the bridge's
game-arms slot 1 for exactly that time, no "refused" joint ask and no "Exception occurred" line during it, the pump
joint's place in the state file moving by itself (the gun's half), and the hands back on the controllers the frame
after (wall.cpp's "ride" at 0 again). Then the same with a pump due beforehand, to prove the kept-shut pump lets the
move through and is due again after.
