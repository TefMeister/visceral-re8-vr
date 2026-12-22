# 2026-12-22 reader: what the old build (b178) knew about the bolt's lift, the right hand on a bolt, the spent case and the thrown magazine

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/` (C++) and `dev-archive/native/lua/` (its Lua; `dev-archive/original-lua/` holds only
Andyalpa's originals). Rebuild 2 = `dev-archive/rebuild2/native/src/` and `dev-archive/rebuild2/lua/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or note says it was measured or worn.
Line numbers are the old files' as they stand today.

## 0. Two corrections to the question first

- **ri3147 is not the F2.** In both tables `ri3147_Inventory` is "M1897 - Shadows of Rose", a pump gun
  (old `weapons.cpp:44`, rebuild 2 `gun.cpp` KINDS) `[inferred-static]`. The F2 Rifle is `ri3042_Inventory`, its
  Mercenaries copy `ri3087_Inventory` (old `weapons.cpp:33-34`). These two are the ONLY guns with `bolt = true`
  `[inferred-static]`. The WCX (`ri3049`), Dragoon (`ri3125`, `ri3129`) and SYG-12 (`ri3048`, `ri3086`) are `rack = true`
  but not bolt: charging handles, worked like a slide (old `weapons.cpp:35-39`).
- **Old `pumpbolt.cpp` has nothing to do with the F2's bolt lift.** It makes the M1897's "Bolt" joint (the cover on the
  receiver's right side) follow the pump joint "Reload_Slider" by the pump's own offset from rest, for `ri3036`, `ri3084`,
  `ri3147` (`pumpbolt.cpp:16-19, 44-47`; Tefa 2026-11-01 quoted in `pumpbolt.h:1-4`). Constants: `PUMP_BOLT_ON = true`,
  `PUMP_BOLT_SETTLE_FRAMES = 30` (the rests are taken 30 frames after a draw; `settings.h:273-274`). The W870's ejection
  port "has no moving joint in its model" (`pumpbolt.cpp:17`) `[inferred-static]`. Rebuild 2 already has this: `partmove.cpp:36`
  FOLLOW lists the same three guns with `L"Bolt"`. Nothing left to port from that file.

## 1. The bolt's lift before its pull (the F2, ri3042 / ri3087)

All of it is in old `rack.cpp`; settings in old `settings.h:426-433`.

**Which joint.** The part's joint is the first found of `Slide`, `Handle`, `Lever`, `Bolt` (non-pump guns; `rack.cpp:540-542`).
On the F2 that is **`Slide`**: its joints are `root, Body, Magazine, Slide, Trigger, vfx_muzzle, Cartridge`, all under `Body`
(`dev-archive/recon/2026-10-24-gun-survey/survey-log.txt:91-98`) `[reported, survey 2026-10-24]`. There is no separate
"Bolt" or handle joint on the F2: the one joint both slides and turns.

**The turn.** `write_joint()` (`rack.cpp:326-343`): the joint's local position is rest + travel along local Z
(`via.Joint.set_LocalPosition`), and for a bolt gun its local rotation is
`rest_rotation * Quat{0, 0, sin(h), cos(h)}` with `h = BOLT_TURN_DEG * turn * pi / 360` (a half angle), written with
`via.Joint.set_LocalRotation`. So: **about the joint's own local Z (the barrel's line), -60 degrees at full lift**.
`BOLT_TURN_DEG = -60.0f`, comment: "+60 went into the gun, 2026-10-19" (`settings.h:431`) `[reported]`.
The rest (local position and rotation) is read once per gun id and kept (`rack.cpp:543-553`), because a rest re-read after a
swap was taken with the slide already back: "rests at local 0.000 0.041 0.020" (2026-11-01, worn + simulator) `[reported]`.
The write runs at three points each frame: LateUpdateBehavior post, PrepareRendering post and BeginRendering pre;
`rack.h:16`: "the F2 bolt did not move with the first two, 2026-10-19" `[reported]`.

**How the hand's motion was mapped: it was NOT, for the lift.** History in `settings.h:426-429`:
- 2026-10-19 (Tefa: "turn the bolt up, pull backwards, then a gun click sound must play to signify that i can now push the
  bolt back forward and then back down to lock it in"): the turns were first read from the left hand going up / down against
  the right one, because "the controllers' turn readings jumped around" `[reported]`.
- 2026-10-24 (Tefa, `rack.cpp:348-352`): "LG puts the left hand on the bolt, holding LT then lifts the bolt up with hand so
  player only has to do the backward and forward motion, click must play both when bolt is in the back and when pushed
  forward again ... then when the bolt is all the way back in front, it automatically goes back down." So the lift and the
  drop are **done by the bolt itself, on a timer**; the hand only does back and forward.

**The cycle** (`bolt_step()`, `rack.cpp:353-405`; state `g_bstate`, `g_turn` 0..1, `g_travel` 0..1):
- step 0, locked: while LT is held (and the last cycle's LT was let go once: `g_spent`), `turn += dt / BOLT_LIFT_SEC`
  (`BOLT_LIFT_SEC = 0.12 s`). At turn 1: step 1, sound `SFX_BOLT_UP`, and **the pull's zero point is taken NOW**
  (`g_base = along_gun()`): "the pull is measured from where the hand is once the bolt is up".
- step 1, up: with LT held, `want = clamp01((base - along_gun()) / RACK_PULL_M)`, `travel += (want - travel) * RACK_FOLLOW`
  (`RACK_PULL_M = 0.08 m` of controller travel for a full pull, "Andyalpa's pull_dist"; `RACK_FOLLOW = 0.92` per frame).
  At `travel >= 0.97`: step 2, `g_pulled = true`, sound `SFX_BOLT_BACK`, `eject::by_hand()` (the case leaves here),
  a rumble (`RACK_BUZZ_AMP 0.45`, `RACK_BUZZ_SEC 0.05`, `RELOAD_BUZZ_HZ 160`).
- step 2, back: the same follow; at `travel <= BOLT_HOME` (`0.08`): step 3, travel snapped to 0, sound `SFX_BOLT_FORWARD`, rumble.
- step 3, home: `turn -= dt / BOLT_LIFT_SEC` **by itself, LT or not, hand or not** (`rack.cpp:664`: with no hand on, step 3
  still runs down). At turn 0: step 0, sound `SFX_BOLT_DOWN`, `complete()` (the rack counts: `reload::on_racked()`).
- `along_gun()` = (working hand - other hand) dotted with the barrel's line in the room, frozen when LT arms the pull
  (`rack.cpp:219-222, 685-687`). The barrel's line is gun origin -> `vfx_muzzle` joint when that is more than
  `BARREL_MUZZLE_MIN_M = 0.05 m` away; the old "+Z of the gun object" guess is only the fallback (`rack.cpp:189-218`).
  Why: Tefa 2026-10-24 "i think the bolt racking works backwards" `[reported]`; and 2026-10-19: the pull read along the
  line between the hands "is short and crooked when the left hand sits over the receiver, and the bolt would not follow the
  controller" `[reported]`. (Rebuild 2's partmove.cpp measures in the gun's own frame already.)
- Travel length of the joint: `SLIDE_BACK_M = -0.045 m` local Z for the bolt too (`z_now()`, `rack.cpp:181`; `settings.h:434`).

**On the way back / when let go** (`rack.cpp:306-321, 680-696`):
- LT must be HELD through the whole cycle (Tefa 2026-10-24: "LT needs to be held the whole time to work it"). LT let go
  mid-way: the bolt "stays at step N" where it is; LT held again carries on, and the base is re-taken so the travel
  continues from where the bolt is (`g_base = along_gun() + g_travel * RACK_PULL_M`).
- LG let go: the hand comes off; a bolt mid-cycle (turned or open) **stays where it is** until a hand takes it again
  (weapons.h:34, Tefa 2026-10-19: "it stays where it is let go"). No spring back for a bolt.
- A gun put away mid-cycle keeps `needed, parked, bstate, turn, travel` per gun id and gets them back
  (`rack.cpp:52-56, 507-533`; Tefa 2026-10-24).
- The left hand's target rides all four moves: the travel along the gun's Z, and the same turn about the joint's rest
  frame Z applied to the hand's offset and its rotation (`rack.cpp:948-955`; Tefa 2026-10-24: "left hand must follow the
  bolt racking movement all 4 moves") `[inferred-static]`. The palm offset is NOT applied for a bolt (`rack.cpp:947`).
- The trigger is blocked while a rack is needed and while the right hand is on the bolt (old `reload.cpp:895`).
- When a bolt is due: after every shot that leaves rounds (`rack.cpp:563`), plus the usual empty-gun rack.
- The game's own after-shot motion (the bolt animation it plays by itself) was cut in Lua: `visceral_re8_sounds.lua:563-580`,
  motion ids 24xx on the upper-body layer of the player's `via.motion.Motion` are ended with `layer:set_Frame(EndFrame)` once
  the frame passes `after_shot_cut_frame = 8` (`sounds.lua:63`). Tefa, worn: "rifle still plays about a second of the game
  reloading animation before snapping back into my hand" `[reported]`.

**Zones / who gets the hand** (relevant to the open F2 overlap question): bolt grab radius `RACK_BOLT_GRAB_M = 0.09 m`
(`settings.h:192`), measured from the real left controller since 2026-11-04 (`rack.cpp:227-230`, Tefa: "real hand please").
"On the F2 the magazine sits right under the bolt and their zones overlap; the magazine took the hand first"
(`rack.cpp:437-442`): 2026-11-01 Tefa said yes to "a due bolt wins over the magazine"; 2026-11-23 the robot found an EMPTY F2
could then never be reloaded ("LG at the magazine, 13 cm from the bolt ... the bolt takes it"), so a merely empty gun's bolt
wins only if the hand is nearer the bolt than the magazine (`bolt_wants_left()`, `rack.cpp:471-477`); b157: a bolt with
nothing to do is not offered at all (`part_reach()`, `rack.cpp:447-456`) `[reported]`.

**Sounds of the four moves** (the old `bridge::sfx` codes 5-8, played by `visceral_re8_sounds.lua:481-484` on the gun's
`via.wwise.WwiseContainer` with `trigger(System.UInt32)`): F2 up = `wwise:3835880431` (SND_MOT_RI3042_SE_GRAB_LEVER),
back = `wwise:3430096898` (SND_MOT_RI_SE_SHOTGUN_PICKUP_I), forward = `wwise:1762366329` (..._PICKUP_H),
down = `wwise:3713528881` (SND_MOT_RI_SE_SHOTGUN_HAND_RELOAD_A). Picked by name and timing `[measured 2026-10-24, n=1-2 per
gun]`, "which one is which is [hypothesis] until heard" (`sounds.lua:455-459`).

## 2. The right hand working a bolt (old `rack_right.cpp`, 313 lines; `rack_right.h`)

Worn once: b025 "really cool! it works" `[verified-live 2026-11-01, n=1]`; the final rules (b027, third pass) are marked
unworn in `modding-notes/2026-11-01-the-right-hand-racks-the-bolt.md` `[reported]`.

**When allowed** (`rack_right.cpp:213-222`): only a bolt gun (`rack::part_name() == "bolt"`, so the F2 and its Mercenaries
copy); the left hand must hold the gun's FRONT with LG (the VR layer's `S_GRIPPING_WEAPON` flag) AND hold LT; in play (hands
free, no cutscene); not while a magazine is out, a reload session runs, the hand is on the magazine or the left hand has the
part; and `rack::bolt_free()` (nobody holds the bolt). It may be done ANY time, not only when due (Tefa 2026-11-01: "bolt
racking can be done at any time with RG, not only when it's needed"); a rack with no shot before it is cosmetic: no round
lost, no case thrown (`rack.cpp:434-436`).

**What starts it:** a fresh press of **RG** (right grip) while LG + LT are on the front. "LG + LT on the front only make RG
ready" (Tefa's third pass, `rack_right.cpp:29-35`). A short rumble on the right hand (`RIGHT_RACK_BUZZ_AMP 0.25`).

**Who holds the gun then: the LEFT controller.** The gun hangs off the right hand in the game, so at the take
(`take()`, `rack_right.cpp:105-154`) three things are stored: the gun's pose in the left controller's frame, and both hands'
IK targets in the gun's frame. While on:
- the gun's own `via.Transform` is written every frame (`player::set_pose` = set_Position / set_Rotation) at
  LateUpdateBehavior post, PrepareRendering post and BeginRendering pre (`rack_right.cpp:302-311`);
- the gun does not sit rigidly on the left controller: it **trails it slowly**, an exponential ease with
  `RIGHT_RACK_LOCK_FOLLOW_SEC = 0.40 s` (63 % of the way). Tefa 2026-11-01: "not freeze in place, but very slow to move ...
  i need the left hand docked on the front end at all times for it to look good" `[reported]`;
- BOTH hands are drawn on the gun, not on the controllers: the left stays on the front, the right glides from the grip onto
  the bolt joint over `RIGHT_RACK_GLIDE_SEC = 0.15 s` and rides it (travel and turn) (`on_ik()`, `rack_right.cpp:272-300`;
  `bolt_hand()`, `:82-92`). The palm (R_Hand -> R_Palm offset, `RIGHT_PALM_ON_BOLT = true`) goes on the joint; the three
  nudges `RIGHT_BOLT_HAND_X/Y/Z_M` are all 0.0 ("first try right on the joint, moved after Tefa has seen it");
- the bolt cycle itself is section 1's `bolt_step()`, with the pull read from the RIGHT controller against the left
  (`along_gun()` flips, `rack.cpp:219-221`); once the bolt has moved it finishes without LT (`rack.cpp:592-594`);
- no shot while the right hand is on or gliding (`active()`, used by old `reload.cpp:895`, `righthand.cpp:181, 209`);
- once a second the log says how far the drawn gun is from where it was put (`check_drift()`): the proof the game did not
  take the gun back.
The gun's local pose is remembered when the gun's transform has a parent (`get_Parent`) and put back at the end.

**How it ends** (`frame()`, `rack_right.cpp:230-246`):
- RG let go (or the rack let go of it, or LT let go with no rack under way): the right hand glides back to the grip
  (0.15 s), then a HANDOVER eases the gun and the right hand back onto the right controller over
  `RIGHT_RACK_HANDOVER_SEC = 0.30 s` ("0.20 'throws the gun a little', 2026-11-01") `[reported]`; the left hand rides the gun
  through it and is eased to where the grip script asks, because "the left hand turned 175 deg in one frame as the hand-back
  ended [verified-live 2026-11-01, n=1]" on the simulator (`rack_right.cpp:288-290`).
- LT let go mid-rack: the rifle stays held until the bolt is done.
- LG let go mid-rack (or a cutscene): the rifle goes back to the right hand quickly, `RIGHT_RACK_DROP_SEC = 0.12 s`, the
  bolt left where it was, to be finished later.
- The gun changed / no gun / no headset: `abort()`, everything put back at once.
The handover target is the right IK target "as the VR layer asked it", read at the frame's first solve (`g_praydog`).

## 3. The spent case when the action is worked (old `eject.cpp`, 61 lines)

**It calls the game's own function; it spawns nothing.** `[inferred-static]`
- `install()` hooks **`app.WeaponCore.ejectCartridge()`** (found with `tdb()->find_method("app.WeaponCore", "ejectCartridge")`,
  `eject.cpp:39-45`). The pre-hook returns `REFRAMEWORK_HOOK_SKIP_ORIGINAL` when the `this` is the player's gun and the gun
  in hand is a pump or bolt gun worked by hand (`weapons` `pump || bolt`, VR, manual reload on): that is how the game's
  automatic throw at the shot is suppressed (`eject.cpp:27-36`). Handguns and every other gun keep the game's own eject.
- `on_shot()`: rack.cpp sees a shot (the loaded count dropped by one with no magazine out, `rack.cpp:557-560`) and sets
  "a spent case waits".
- `by_hand()`: when the pump reaches the back (`rack.cpp:749`, travel >= 0.97) or the bolt reaches the back (`rack.cpp:376`),
  the SAME game method is called on the gun (`call_direct(gun, "ejectCartridge")`) with a thread-local flag so our own hook
  lets it through; once per shot (`eject.cpp:49-57`). No shot before = nothing thrown.
- `reset()` on a weapon change.
- The related game member is `app.PlayerComponent.get_isEjectCartridge` (a motion event that asks for it; `eject.h:4-5`),
  and the gun has `get_cartridgeJoint` (old `drumrounds.cpp:451-455`): the game throws from its own cartridge joint. Every
  surveyed gun has a joint named **`Cartridge`** under `Body` (F2, M1911, W870, M1897; survey log); the M1897 also has
  `EmptyBullet`, the W870 `ShotgunCartridge_FK_0` and `LoadingGate_FK_0` `[reported, survey 2026-10-24]`.
- **Velocity, effect, sound: none of ours.** No numbers exist in the old build: the case's flight, model and sound are
  whatever the game's `ejectCartridge` does. Per-gun differences: only "pump or bolt = by hand, the rest = at the shot".
  The Wolfsbane's revolver cases are a different system (`drumrounds.cpp`: a round joint dropped by us, plus
  `wwise:719712247` RI3008_SE_EJECT_BULLET).
- **Never proven by eye.** `eject.h` tags the whole thing `[inferred-static 2026-10-24]`, and the note
  `modding-notes/2026-10-24c-pd-loading-flood-stale-objects-eject-shell.md:38-47` says: "Builds 8 and 9 already cut the
  game's after-shot motion at frame 8, which may have removed the shell already; nobody has looked since", and gives the
  test: "`eject: shell thrown by the hand` in the log with no shell seen means the call needs its motion's state (then
  spawn it from the `EmptyBullet` joint instead); no `eject: ... skipped` line at all means the shell does not come through
  this call." I found no later note saying a shell was SEEN leaving with the pump or bolt. Treat as `[hypothesis]` for
  rebuild 2: the first robot proof should look for both log lines and a picture.
- The game's own pump sound was split in two for the hand: `wwise:3138231974` (SND_MOT_RI_SE_SHOTGUN_MVT_PUMP) played and
  stopped at `pump_split_ms = 220` for "back", played again at volume 1.1 for "forward" (`sounds.lua:62, 479`); "a first
  guess; tuned from Tefa's ears" `[reported]`.

## 4. The thrown-away magazine on the floor (old `reload_throw.cpp` + `visceral_re8_magthrow.lua`; `twomag.cpp`)

Status in the old build: "35 PARTLY: the thrown magazine, simulator only" (`modding-notes/2026-11-19-ideas-and-board-check.md:36`);
the Lua's own header says "Everything here is [hypothesis] until seen: the copy's look, where it lies, the sound" `[reported]`.

**The plugin's half** (`reload_throw.cpp`):
- While the magazine is in the hand, the LEFT CONTROLLER's place (room space) is sampled every frame, `THROW_SAMPLES = 12`
  kept. On let-go the speed is (newest - oldest sample within `THROW_WINDOW_SEC = 0.08 s`) / dt, capped at
  `THROW_MAX_SPEED = 12 m/s`, then turned from room to world (`reload_throw.cpp:31-62`; `settings.h:79-81`).
- Hard-won: the samples must be the controller's, not the drawn hand's. "2026-11-23 (robot hands, the hand held still 1.5 s,
  then LG let go: 'speed 2.50 m/s', 2.58, 2.83, 5.52 on four tries; Tefa 2026-11-15: 'the mag that came out of the gun still
  flies out of my hand'): the DRAWN hand jumps when its owner or its pose changes at the let-go, and that jump was read as a
  throw" (`reload_throw.cpp:32-35`) `[reported]`. And the history is cleared whenever the hand changes owner
  (`throw_reset()`, 2026-11-16).
- A magazine that simply falls out of the well (nobody holding it) is handed over with speed zero (`reload.cpp:1231`).
- Hand-over over bridge slots (old numbers 187-212): where the gun's ROOT would be so that its seated magazine sits where the
  magazine is now (`root = magazine * inverse(magazine's seated pose in the gun)`), the magazine's own point (the pivot the
  copy turns about), the speed, the mesh's magazine part number, the magazine's OWN rounds, the second magazine part, up to
  8 "vanish when empty" parts. The Lua answers with an ACK; then the gun's own falling magazine joint is cut short. Without
  an ACK the old fall stays: the joint drops `RELOAD_FALL_M = 1.2 m` over `RELOAD_FALL_SEC = 0.5 s` (u squared) and is hidden.
- The ammo is never touched by the throw (Tefa 2026-11-05: "the ammo count should not change ... but for show").

**How it is drawn** (`magthrow.lua:202-290`): a NEW object per thrown magazine, made at run time:
`via.GameObject.create(System.String, via.Folder)` into the scene folder `ModdedTemporaryObjects` (else `Debug`, `Master`),
`createComponent(via.render.Mesh)`, `setMesh(the held gun's mesh resource)`, `set_Material(the gun's)`, then
`setPartsEnable(i, false)` for every part 0..63 except the magazine part (and its rounds parts when rounds > 0, and the
second magazine part when the gun shows it), the gun's `LocalScale` copied. The whole-gun copy is placed so its magazine
sits at the pivot (set_Position / set_Rotation on the copy's transform); nothing is moved by joints.
Trap: "a gun whose magazine is not a mesh part of its own (the F2 rifle, the V61 read -1 on 2026-11-05) would give an empty
copy: those keep the plugin's old short fall" (`magthrow.lua:203-209`) `[reported]`. Rebuild 2's pool does it the other
way (Body joint 100 m under, Magazine joint written), which does not depend on a part number to place it, but its look
still reads `NormalMagazinePartsNo` (`pool.cpp:557`).
This run-time making and `destroy` is exactly what rebuild 2's rule 4 forbids; the design note says the thrown magazine
must be a pool object (`modding-notes/2026-11-25d-clean-rebuild-2-design.md:109, 149`).

**The fall** (`magthrow.lua:292-320`, run at LateUpdateBehavior): plain Euler steps, `GRAVITY = 9.81`, one step at most
`MAX_DT = 0.05 s` ("a hitch never tunnels it through the floor"). Each step casts ONE ray from the magazine (1 cm above it)
to its next place minus `lift`: there is no "floor height", the ray finds whatever is under or ahead of it.
- The ray: **`via.physics.System.castRay(via.physics.CastRayQuery, via.physics.CastRayResult)`** on the native singleton
  `via.physics.System`; the query: `setRay(via.vec3, via.vec3)`, `clearOptions`, `enableAllHits`, `enableNearSort`, filter
  `get_FilterInfo` -> `set_Group(0)`, `set_MaskBits(0xFFFFFFFF & ~1)` ("everything except the player"),
  `set_Layer(app.CollisionManager.Layer.Bullet)`, `set_FilterInfo`; the result: `get_NumContactPoints`,
  `getContactPoint(System.UInt32)` -> fields `Position`, `Normal` (`magthrow.lua:91-93, 141-162`). It is praydog's crosshair
  ray (rebuild 2 `lua/re8_vr.lua:896-921`).
- The layer matters: "the `Terrain` layer hits nothing (a ray straight down from the head: Terrain 0 hits, Bullet 1,
  Default 8): the rays now use `Bullet`, the thrown magazine's" (`modding-notes/2026-11-18-b138-walls-and-doors-by-hand.md:41-42`)
  `[reported, measured 2026-11-18]`.
- On a hit: the magazine is put `lift = 0.02 m` off the hit point along the normal; the speed is reflected with
  `bounce = 0.25`, the sideways speed times 0.6 ("the floor's grip"), the tumble times 0.4. It comes to rest when the speed
  into the floor or the whole speed is under `REST_SPEED = 0.6 m/s`.
- The tumble: about the flat axis across the throw, `spin = 4.0 rad/s` scaled by min(1, speed / 3).
- Never finds a floor: taken away after `MAX_FLIGHT_S = 4.0 s`.

**The landing sound: never picked.** `land_sound = ""` by default; the code would add a `via.wwise.WwiseContainer` to the
copy (`createComponent`) and call `trigger(System.UInt32)` with the id from "wwise:<id>", once, at the first hit
(`magthrow.lua:183-200, 311`). Comment: "not picked yet"; and a container "only knows its own triggers" (`sounds.lua:124-126`),
so a fresh container on a copy would most likely be silent `[hypothesis]`. No sound id for a magazine hitting the floor exists
anywhere in the old build. Candidates by name only: the F2 knows `SND_MOT_RI3042_SE_HAND_MAGAZINE` (890956598).

**How long, how many:** `stay_s = 60 s` on the floor (menu slider 10-120), `keep_max = 6` at once, the oldest goes first
(slider 1-20); all go on a load or a menu (`re8vr.player == nil`) (`magthrow.lua:32-40, 340-349`).

**`twomag.cpp`** holds no drawing: only which extra magazine the left hand holds (NONE / SPARE / OLD), its rounds, the LT
swap, and it publishes the hand's hold in the GUN's space for `visceral_re8_mag2.lua` (slots 226-243). The link to the throw:
an OLD magazine let go with LG "drops (the thrown magazine's copy takes over)" with its own rounds' look
(`reload.cpp:652, 688`: `throw_hand_over(p, q, true, twomag::rounds())`), unless let go in a holster spot (put away).
Trap from mag2.lua's header: a copy drawn in the world at LateUpdateBehavior "hung low right in the view and turned with the
head"; it must be written after the arms are placed (PrepareRendering / BeginRendering) `[reported, Tefa's clip 2026-11-13]`.

## 5. Rebuild 2: what is there to build on

**pool.h / pool.cpp, one more mesh copy.** The pool has NO general "make me a copy" call. For magazines it offers exactly:
`pool::want_mag_copy()` (ask every frame it may be needed soon), `pool::mag_copy_ready()`, and
`pool::mag_copy(position, rotation, rounds)` (ask every frame it should show). Inside (`pool.cpp:113-135, 582-636, 734-777`):
`Copy g_copy[COPIES]` with `COPIES = 3`, but that is ONE copy PER GUN OBJECT met in the scene (`copy_for(gun_object)`), not
three magazines of one gun; a fourth gun logs "no room". Each copy is a whole-gun mesh copy made in steps
(`make_object`, `make_mesh`, `setMesh` retried every `MESH_RETRY_S 0.5 s` for `MESH_WAIT_S 10 s`, `set_Material` ONCE,
`copy_settings`, `switch_on`), its `Body` joint kept `BODY_AWAY_M = 100 m` under, its `Magazine` joint (a round gun: `Bullet`)
written through `jointwriter::ask_joint_world`, `Magazine_second` riding along, `set_look` by rounds. Making rules: one
step per `STEP_EVERY_S 0.10 s`, only after `STEADY_S 3.0 s` of steady play, never destroyed by us. So a magazine lying on
the floor while the hand shows a second one needs MORE copies per gun: a new file with its own small list (say N floor
copies per gun, made one at a time in the background) reusing the same making steps; `make_object`, `make_mesh`,
`copy_settings`, `switch_on`, `set_look` are file-local in pool.cpp's unnamed namespace today, and pool.cpp is at 797 lines,
so they would have to be shared through a small header rather than copied. The spheres side offers
`pool::ball / tube / ball_rgb / ball_slot / object_transform / pose / pose_late` (limits: fixed slots up to `BALLS_MAX`).

**A ray cast / floor helper: none in the plugin.** No `castRay` anywhere in `rebuild2/native/src`. The only ray code is
praydog's `cast_ray()` / `cast_ray_async()` in `rebuild2/lua/re8_vr.lua:896-945` (local functions, for the crosshair), and
`visceral_re8_legs_probe.lua` only talks about the game's leg rays. The plugin would call
`via.physics.System.castRay` itself (the calls listed in section 4), through the request gate if it counts as touching the
game's state. `wall.cpp` / `solids.cpp` use our own shapes, not rays.

**A sound-playing helper: none.** `doorsounds.cpp` plays nothing: it HOOKS `app.DoorBehavior.CallSE(app.DoorSeTriggerType.Value)`
and `CallSE(System.UInt32)` and returns SKIP for muted kinds (ten kinds by name hash; `OpenKnob` muted by default), i.e. it
only mutes and counts. No `wwise` / `WwiseContainer` call exists in rebuild 2's plugin or its bridge Lua; the bridge has no
sound slot (only `S_PULSE_L / S_PULSE_R` haptics and `S_BLOCK_FIRE`). The old way to play one is in section 1:
`via.wwise.WwiseContainer.trigger(System.UInt32)` on the gun's own container, which must `exists(id)`; with volume through
`trigger(System.UInt32, via.wwise.RequestInfo)` + `set_Volume`; cut short with `stopTriggered(System.UInt32)`. A trigger id
is murmur3_32 of the UTF-16LE name, seed 0xFFFFFFFF ("checked on three", `sounds.lua:463`) `[reported]`.

**Other rebuild 2 facts that touch these four jobs** `[inferred-static]`: partmove.cpp already picks the part joint with the
same name lists (`RACK_JOINTS` Slide, Handle, Lever, Bolt; `PUMP_JOINTS`), uses `SLIDE_TRAVEL -0.045` / `PUMP_TRAVEL -0.080`
and `SLAM_S 0.07`; jointwriter offers `ask_local_rotation(owner, joint, rotation)` and `read_local_rotation` for the lift;
rack.cpp's `pump_frame()` already treats the F2 like a pump (due after each shot, FULL 0.85, PUMP_HOME 0.30) and its log
lines say "pump" for the bolt at lines 83 and 89 ("the %s's pump is back", "is PUMPED") and "no pump due" at line 77.
