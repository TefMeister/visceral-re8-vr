# 2026-12-22 reader: RE8-227, hand smoothing (guns only, never melee), as the old build (b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/lua/visceral_re8_hand_smooth.lua` (429 lines) and the entry it hangs on in
`dev-archive/native/lua/re8_vr.lua:821-833`. Rebuild 2 = `dev-archive/rebuild2/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

Not the same thing, and not this row: old `smooth.cpp` (414 lines) is "the left hand eased onto and off the gun" (a glide
when whoever places the left hand changes, `smooth.h:1-7`). The rebuild's design note pairs the two ("KEEP `smooth` +
`visceral_re8_hand_smooth.lua` -> one native part", `modding-notes/2026-11-25d-clean-rebuild-2-design.md:83`), but the
board row names only the hand-smoothing script. Rebuild 2 already eases the left hand its own way (handpose.cpp
"eased", approach.cpp), so `smooth.cpp` is left out here.

## 0. What it is for

Tefa, 2026-11-01: "is there a way to add some smoothing to the motion controls ... to reduce the hand shakyness", then
"yes for hand smoothing" (`hand_smooth.lua:1-3`). Why the shake is the hand's own and not the game's: the Ghost Hand run
of 2026-10-31 22:29 shows the game's hand wanders 0.5-0.8 cm at 95 %, the same as the controller; a long gun makes a
small wrist tremor big at the muzzle (`:5-7`) `[reported, measured 2026-10-31]`.

## 1. Where it sits (the one trick)

REFramework's `RE8VR::update_hand_ik` (praydog's C++, `src/mods/vr/games/RE8VR.cpp`) builds each hand from the
controller (turn Rc, place Pc), the camera turn C and two per-hand offsets that live in the Lua table `re8vr`
(`:9-11`) `[reported]`:

    rot = C * Rc * Qoff            pos = cam + C * (Pc - Phmd) + C * Rc * Poff

`Qoff` = `re8vr.<side>_hand_rotation_offset`, `Poff` = `re8vr.<side>_hand_position_offset`. The script never moves a
hand itself. Right before each `update_hand_ik` it REPLACES the two offsets so that the same formula gives the hand of
a smoothed controller (Rs, Ps) (`:12-14`, `apply()`, `:186-194`):

    Qoff' = Rc^-1 * Rs * Qoff          Poff' = Rc^-1 * ((Ps - Pc) + Rs * Poff)

"so everything after it (the grip, the reloads, the muzzle, the bullet, the scope) sees the steadier hand."

The entry: old `re8_vr.lua:821-833`, our change to praydog's file: its local `update_hand_ik()` first calls the global
`__re8_arm_ik_update_override` if one is set (and skips praydog's solve if it returns true). The smoothing script puts
its own function there and chains whatever was there before (`:285-297`; the holster script's heal hold chained it
too). On script reset it puts the offsets and the old override back (`:305-309`).

## 2. What it did, step by step

Each call of the override (`run()`, `:234-283`); `update_hand_ik` is called from several places in praydog's script, so
the FILTER steps once a frame (a frame counter from `re.on_frame`, `:200-204, :246-248`) but the offsets are applied
at every call.

1. **Is a gun in hand?** (`gun_in_hand()`, `:210-232`, looked up five times a second): `app.PropsManager` ->
   `<Player>k__BackingField` -> `app.PlayerUpdater` / `app.PlayerUpdaterFPS` -> `get_playerGun` ->
   `get_equipWeaponObject`; **yes only when that object's type is (a child of) `app.WeaponGunCore`**. The gun's short id
   is the leading `ri<digits>` of its object's name. Log lines "working: a gun is in hand" / "paused: no gun in hand
   (knife, bare hands)". This is the guns-only gate, built into the smoothing itself (Tefa 2026-11-02: "hand smoothing
   must always be off for melee weapons in any game, only option for guns. smooth melee feels so bad in vr") `[reported]`.
2. **Is the left hand on the gun?** (`left_on_gun()`, `:99-104`): praydog's `re8vr.was_gripping_weapon`, or the
   plugin's left-hand state 1, 2 or 3 (two-hand grip, on the slide / bolt, on the pump; published by the bridge script
   as `__visceral_left_hand_state`). A change is logged with both hands' strengths.
3. **Active** = `cfg.on` and the headset is active and a gun is in hand and both controllers are known (`:243-246`).
4. **Per hand** (`:259-274`):
   - `track_intended()` (`:143-149`): whatever is in the two offsets now and is NOT what this script wrote last is
     taken as the value someone else wants (praydog's menu, its late OpenXR fix, the zones script's aim trim) and kept
     as "intended". The smoothed offsets are always built from the intended ones, so nothing piles up.
   - not active, or this hand not wanted: the intended offsets are put back (`restore()`), and the filter still steps
     (so on and off can be compared in the log).
   - wanted: the controller's transform from `vrmod:get_transform(vrmod:get_controllers()[1 or 2])` (left = 1,
     right = 2), the filter steps (once a frame), the offsets are written (`offsets_set()` reads them back so the next
     compare is against what is really stored).
5. **Wanted** (`wanted()`, `:132-139`): never the left hand while it holds the torch (`__visceral_torch.hand`; Tefa on
   b134: "the left hand feels a bit sluggish"); else the gun's own mode `cfg.guns[<id>]` = off / left / right / both;
   else the defaults `cfg.left` / `cfg.right`.
6. **Strength** (`strength_for()`, `:91-98`), 0..10: for the gun hand with the left hand off the gun, `cfg.hold[gun].one`;
   with both hands on, `two_r` / `two_l`; a missing one = the gun's own `cfg.gun_strength[gun]`; else `cfg.strength`.
   A left hand OFF the gun keeps the gun's strength.
7. **The proof line** every 10 s (`:275-283`): over the frames where the raw gun hand turned slower than 0.35 rad/s,
   the mean frame-to-frame turn of the controller, of the smoothed controller, and of the game's own right hand
   (`re8vr.right_hand_ik_transform`, as drawn last frame), with "% of the shake taken out".

## 3. The filter and its numbers

A One Euro filter (Casiez, Roussel, Vogel 2012) on each controller's turn and place, in the tracking space ("so
turning, walking and the head do not smear it", `:17-18`). `step()`, `:159-183`:

| number | value | what |
| --- | --- | --- |
| `CUTOFF_TOP_HZ`, `CUTOFF_STEP` | 12.0, 0.65 | the cut-off when still = 12 Hz * 0.65^strength: strength 4 = 2.1 Hz (about 75 ms of settling), 10 = 0.16 Hz |
| `BETA_ROT` | 6.0 per rad/s | the cut-off's rise with the turn speed at strength 0 ("at strength 4 a 3 rad/s flick is still followed at ~9 Hz") |
| `BETA_POS` | 20.0 per m/s | the same for the move speed |
| `BETA_STEP` | 0.8 | each strength step keeps this share of the rise: beta * 0.8^strength |
| `D_CUTOFF_HZ` | 1.0 | the speed estimate's own cut-off |
| `SNAP_M`, `SNAP_RAD` | 0.5 m, 1.0 rad | a bigger jump in one frame (recentre, tracking lost), raw or as the gap to the smoothed one: taken as it is |
| `DT_MIN`, `DT_MAX` | 1/500 s, 0.1 s | the frame time's limits (wall clock, `os.clock()`) |
| `STILL_RAD_S`, `REPORT_S` | 0.35 rad/s, 10 s | the proof line |
| default | on, strength 4, both hands | `cfg` (`:53`), saved in `reframework/data/visceral_re8/hand_smooth.json` |

- `alpha(cutoff, dt) = 1 / (1 + (1 / (2 pi cutoff)) / dt)`; the turn is blended with nlerp the short way round, the
  place with a straight lerp.
- **The speed is the CONTROLLER's own** (this frame against the last). The first build took it from the gap between
  the smoothed hand and the controller: "the harder it smoothed, the wider the gap, the faster the hand looked, the
  more it let through, so every strength ended up about the same" (`:156-158`) `[reported]`. First wear, 2026-11-01:
  "i don't think the hand smoothing works"; strength 0 and 10 logged alike (`:38-39`).

## 4. What Tefa said about it (all that is written)

- 2026-11-02: never for melee (section 2.1). Global rule since.
- 2026-11-08: "a system that allows me to switch on and off hand smoothing on guns individually, both left, right or
  both hands" -> `cfg.guns`.
- 2026-11-09: "hand smoothing has to be individual on each gun ... aiming the Lemi is just "off" with hand smoothing,
  while aiming the shotgun felt really good" -> `cfg.gun_strength`. And: "smoothing on with one hand and turned down
  when both hands are on the pistol ... when both hands are holding it, to be able to adjust left and right hand
  smoothing separately" -> `cfg.hold` (b115; `[compile-verified]`, "the switch itself was not exercised",
  `modding-notes/2026-11-11c-...md:44-55`; the 2026-11-19 check: "45 PARTLY: smoothing per gun and per hand b115, not worn").
- b134 wear: the torch hand sluggish -> the torch hand raw (b136).
- No note gives the values Tefa settled on per gun: the old `hand_smooth.json` was in the game's data folder, not in
  the repo (`dev-archive/native/data/visceral_re8/` has no such file) `[inferred-static]`.

Menus: the REFramework menu "Visceral RE8 hand smoothing" (`:312-345`) and the Visceral Emporium's Comfort group
(`:370` on). Neither exists in rebuild 2; its tuning is the Enhanced VR Presence app and the data folder's files.

## 5. What rebuild 2 already has

- **The gate's fact, native:** `gun::now().core` is the gun's `app.WeaponGunCore`, `nullptr` when the thing in hand has
  none (`gun.cpp:78-81, :114`; `gun.h:36`), and `gun::now().kind` / `.id` name the gun. The table's two knife rows are
  `R::NONE` (`gun.cpp:49-50`). So "a real gun is in hand" = `core != nullptr`, the same test as the old script's
  `is_a(app.WeaponGunCore)` `[inferred-static]`. Whether the knife object carries a `WeaponGunCore` component
  (`gun.cpp:79` also looks on the GameObject) was not checked: one log line with the knife out settles it.
- **Left hand on the gun:** `leftgrip::docked()` / `leftgrip::grip_held()`, and bridge slot 60 `S_LEFT_ON_GUN`
  (written for the rumble, `bridge.h:52`) `[inferred-static]`.
- **The controllers, per frame, in the room:** bridge slots 24-29 (places) and 50-57 (turns), written by
  `visceral_re8_bridge.lua` at UpdateHID.
- **The pattern "a script owns the two offsets":** `lua/visceral_re8_aim.lua` (RE8-113, the Weapon tab). Its header
  says why it is a script: the offsets "live in re8_vr.lua's own table; only a script can set them" (`:4-6`). It
  keeps praydog's values as a BASE and lays the per-gun aim over them every `UpdateBehavior` pre (`:103, :139-140,
  :159, :170`), RIGHT hand only `[inferred-static]`.
- **Per-gun numbers in a file the app writes:** `zones.json` (per gun number, over "default"), re-read while playing.

## 6. What rebuild 2 lacks, and what cannot be copied as it was

1. **The entry is gone.** Rebuild 2's `re8_vr.lua:616-627` `update_hand_ik()` has only the Rose check; there is no
   `__re8_arm_ik_update_override`. The design note lists "the hand-smoothing entry" among the few changes to put back
   into praydog's file, each marked with its date (`2026-11-25d...md:134`, item 49) `[reported]`. Calls of
   `update_hand_ik()` in rebuild 2's file: `:688` (inside a weapon hook), `:1603` (PrepareRendering pre), `:1622` (UpdateMotion), `:1863`
   (LateUpdateBehavior) `[inferred-static]`.
2. **Two writers of the same offsets.** `visceral_re8_aim.lua` now sets `re8vr.right_hand_*_offset` to base + aim
   every frame. The old smoothing coped with other writers by "whatever I did not write is the intended value"
   (`track_intended`). With the aim script that still works only if the order is fixed: aim writes at UpdateBehavior
   pre, smoothing reads it as intended and writes its own just before the solve; then at the next UpdateBehavior the
   aim script must lay its aim over ITS base, not over our smoothed value. `aim.lua` keeps its own `base_rot` /
   `base_pos` and treats a changed value as a new base "when re8_vr.lua sets its offsets again" (`:24-26`): a smoothed
   value left in the table would be taken as a new base and pile up (`aim.lua:103-109`: any value that is not the one it
   set last becomes "the base now") `[inferred-static]`. Safest shape: ONE owner. Either the smoothing lives inside `visceral_re8_aim.lua`'s pipeline
   (offset = base, then aim, then smoothing, written once), or the smoothing restores the intended value right after
   the solve so nobody else ever sees it.
3. **Lua or native.** The standing rule is native unless it cannot be done natively. What cannot: writing `re8vr`'s
   offsets (a Lua table) and reading the controller at the very moment of the solve. What can: the filter's state and
   the guns-only gate. Two shapes `[my suggestion]`:
   - *all in the script* (the old way, about 150 lines without the menus), with the gate's fact and the strength
     handed over by the plugin through two bridge slots ("smooth right / left: strength, or -1 = raw"). The decision
     (gun or not, torch, per-gun file, left on the gun) stays native; the script only filters and applies.
   - *filter native*: the plugin filters the bridge's controller readings and hands Rs, Ps back through the bridge;
     the script applies the two formulas with the live Rc, Pc. Risk: the bridge's controller sample is UpdateHID's,
     the solve's is later (praydog's C++ reads the runtime again), so Rs would lag by the hand's move between the two
     samples; with the old all-Lua shape both come from the same read. I would not take this risk for a part whose
     whole job is steadiness `[hypothesis]`.
4. **Things in rebuild 2 that read the RAW controller while the drawn hand is smoothed** (new since b178; none was
   checked live) `[inferred-static]`:
   - `partmove.cpp` / `boltright.cpp` measure pulls in the ROOM from the controllers (today's lesson): unaffected by
     the smoothing, good; but the gun they move rides the smoothed right hand, so a hand on the bolt sees the gun
     settle about 75 ms behind (strength 4) while its own pull is live.
   - the LEFT hand docked on the gun is placed by our own target in the gun's frame (`leftgrip`,
     `jointwriter::ask_hand_target`), after praydog's solve: its offsets do nothing then, it simply rides the smoothed
     gun. So the old `two_l` strength has nothing to act on in rebuild 2 unless the left hand also steers the aim
     (does it, in rebuild 2? not written anywhere I read). Left-hand smoothing only matters for a FREE left hand,
     which the guns-only rule says should be raw anyway (the torch lesson). **So the port may need the right hand
     only**: ask Tefa before building three strengths again.
   - `kick.cpp` moves the gun hand at a shot; the filter sees only controllers, so the kick is not smoothed away.
   - `sleephands.cpp` holds a hand whose controller reports 0 0 0: the filter must take the same "asleep" flag
     (bridge slots 12, 13) and not glide toward the origin; the old `SNAP_M` 0.5 m rule snaps instead, which is right
     by accident.
   - puppet mode / the robot: `puppet.cpp` places hands for the app; smoothing must be off while the app owns a hand,
     or every robot measurement of "where the hand is" gains a lag. A switch in off.txt (`smooth`) and "off while
     puppet" from the start.
5. **The tuning.** No menu to port. Per-gun numbers belong in the app's file (a "smooth" block per gun in
   `zones.json`, beside "aim", or its own `smooth.json`), read like the others; the old three-strength layout only if
   Tefa still wants it (point 4).
6. **Timing source.** The old filter used `os.clock()` wall time per frame. Rebuild 2's pace is in `ready::pace().dt`
   (per picture). At 90 or 120 Hz the difference is small; the filter's cut-off maths wants the real time between
   controller samples, so wall time is the right one `[hypothesis]`.

## 7. Proof on the robot (the old script's own, kept)

- The 10 s proof line (raw, smoothed, the game's hand, % taken out) with the robot's 2 mm wobble on: the wobble is the
  shake. Expect a clear drop at strength 4 with a gun, and "paused: no gun in hand" plus equal numbers with the knife
  and with bare hands: that pair of lines IS the guns-only proof.
- A fast flick of the robot's right hand: the smoothed hand must arrive within a few frames (the BETA rise), and a
  recentre must snap, not glide.
- With the aim script on and a non-zero aim for the gun: the gun's place in the hand must be the same with smoothing
  on and off after it settles (no piling up, point 2).

## 8. One line for Tefa before building

A later line of Tefa's for another game says melee may get LIGHT smoothing ("shake only"); the board row for Village
says "never melee". The row wins here unless Tefa says otherwise; it is his to say, not the port's.
