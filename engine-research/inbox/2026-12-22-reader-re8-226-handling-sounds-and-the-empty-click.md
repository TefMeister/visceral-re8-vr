# 2026-12-22 reader: RE8-226, handling sounds (slide, pump, bolt) and the empty click, as the old build (b178) had them

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/lua/visceral_re8_sounds.lua` (643 lines), `dev-archive/native/src/dryfire.cpp` (116),
`foley.cpp` (54), `bridge.cpp` / `bridge.h` (the sound request), the call sites in `rack.cpp`, `reload.cpp`,
`breech.cpp`, `gate.cpp`, `settings.h`, and `dev-archive/native/sfx/` (three wav files).
Rebuild 2 = `dev-archive/rebuild2/`. Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a
note says it was measured, worn or run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.
(The old script's after-shot CUT, `sounds.lua:299-312` and `:570-590`, is in the earlier note
`2026-12-22-reader-f2-aftershot-and-w870-shell.md` section 1 and is not repeated here.)

## 0. The four pieces

| piece | where | what it does |
| --- | --- | --- |
| the request | `bridge.cpp:190-206`, `bridge.h:62-63, 179-195` | the plugin says "handling sound N now" through two slots of the shared array |
| the player | `visceral_re8_sounds.lua` | plays the game's OWN sound for N, per gun; also listens and learns |
| the empty click | `dryfire.cpp` | a click on every RT press that will not fire |
| the silencer | `foley.cpp` (and two cuts inside the sounds script) | keeps the game's own handling sounds quiet where the hand now does the move |

## 1. The request (plugin side)

- 13 codes (`bridge.h:179-185`; the script's `JOBS`, `sounds.lua:35-44`): 1 slide pulled back, 2 slide goes home,
  3 pump pulled back, 4 pump pushed forward, 5 bolt turned up, 6 bolt back (click), 7 bolt forward (click), 8 bolt
  turned down, 9 magazine out, 10 magazine in, 11 shell in, 12 empty click, 13 drum turned.
- `bridge::sfx(code)` (`bridge.cpp:193-206`): writes slot 61 `S_SFX_CODE` = the code, adds 1 to slot 62 `S_SFX_SEQ`
  (so a repeat plays again), remembers the time (`last_sfx_s()`, for the silencer). Slot 63 `S_SFX_LUA_HAS` is written
  by the SCRIPT: bit `1 << code` = "I have a game sound for this code". When the bit is clear the plugin plays a wav
  itself, but only for codes 6 and 7: `bolt_click.wav` with Windows `PlaySoundW` ("Andyalpa's chamber click (RE7 VR
  Reloaded), the only wav we carry", `:188-189`). Every request logs one line.
- **Who asks, and at which moment** `[inferred-static]`:

| code | asked by | the moment |
| --- | --- | --- |
| 1 / 3 | `rack.cpp:748` | the slide's / pump's travel first reaches 0.97 of the pull (with a left-hand rumble; the pump also throws the spent shell, `eject::by_hand()`) |
| 2 | `rack.cpp:297` | the slide slams home (`if (!pump() && !bolt())`) |
| 4 | `rack.cpp:757` | the pump, after having been back, comes forward to travel <= 0.10 |
| 5 | `rack.cpp:365` | the bolt's turn reaches 1 (it turned up by itself over `BOLT_LIFT_SEC` once LT was held) |
| 6 | `rack.cpp:375` | bolt travel >= 0.97 (+ the spent case, + rumble) |
| 7 | `rack.cpp:387` | bolt travel back to <= `BOLT_HOME` (+ rumble) |
| 8 | `rack.cpp:399` | the bolt's turn back at 0 ("bolt locked") |
| 9 | `reload.cpp:461, 701`; `breech.cpp:368, 376, 609` | the magazine leaves the gun; on the revolvers / GM 79 the spent cases falling out reuse this code |
| 10 | `reload.cpp:407, 553` | the magazine seats (`:553`: once the rail push is past half, with a rumble) |
| 11 | `reload.cpp:237` | `insert_round()`: one round or shell in |
| 12 | `dryfire.cpp:84` | the empty click, only if the script has a sound for job 12 |
| 13 | `gate.cpp:396` | the Wolfsbane's drum turned by LT |

## 2. The player (`visceral_re8_sounds.lua`)

**How Village plays weapon handling sounds** (the header, `:11-16, :46-52`; found on the 2026-10-24 wears and with the
REFramework connector's type dump) `[reported]`:
- NOT through a `via.wwise.WwiseContainer` trigger that a script can hear: the first wear heard 0 ids there.
- Through `app.WwiseWeaponMotionSequence.weaponTrigger(GameObject, TreeLayer, tracks, UInt32)` and
  `.manualTrigger(TreeLayer, tracks, UInt32)`, fired from the player's upper-body motion (layer 1): 21xx ready, 23xx
  lowered, 2422 fire + bolt, 2500 reload. The `UInt32` is 1 or 2 for every motion: not the sound.
- The sound is the `tracks` object (`app.WwiseWeaponTriggerTracks`, of `via.wwise.WwiseTriggerTracks`): `get_TriggerId()`
  and `get_TriggerIdName()` give the game's own Wwise trigger, the same in every run; its field `OnCharacter` says
  whether it plays on the player or on the weapon. A sound is keyed `"wwise:<trigger id>"`.
- A trigger id is the RE Engine name hash: murmur3_32 of the UTF-16LE name, seed 0xFFFFFFFF ("checked on three",
  `:462`).

**Listening and learning** (`:260-318`): a Lua pre-hook on both methods reads the layer's `get_MotionID`, the tracks'
id and name, notes it (log line, the menu's "heard" list, at most 60 rows; 400 log lines per id) and records it into
the "run" of that motion. Runs of the fire family (24xx) and the reload family (25xx) are kept per gun number as
"learned" (`finish_run()`, `:147-160`; a run ends when the motion changes or after 2.0 s of quiet; the fullest run
seen wins). All of it is saved in `reframework/data/visceral_re8/sounds.json` (jobs, learned, names, on_player,
cid_of, `pump_split_ms`, `after_shot_cut_frame`).

**Which sound a code means for the gun in hand** (`job_keys()`, `:557-564`), first hit wins:
1. a job set by hand in the menu (`jobs[code]`);
2. the gun's row in `GUN_SOUNDS` (`:464-540`), or its base gun's through `VARIANT_OF` (`:546-555`);
3. counted from the END of the learned run (`FROM_END`, `:556`): slide home = the reload run's last; pump back /
   forward = the fire run's last two; bolt up / back / forward / down = the fire run's last four.

**`GUN_SOUNDS`, as written** (ids are Wwise trigger ids; the names are the game's) `[reported: measured 2026-10-24 by
name and order in flat, n=1-2 per gun; "which one is which is [hypothesis] until heard" unless a Tefa line is quoted]`:

| gun | code: sound |
| --- | --- |
| 3046 LEMI | 1: 3326354725 `RI3046_SE_RELOAD_C` + 2079149791 `_D` (Tefa, worn: "a louder click when it's all the way at the back": D joins C); 2: 3043993691 `_F`; 9: 1178490312 `_E`; 10: 2121001178 `_B` + 1786646228 `_A` |
| 3036 M1897 | 3: 3138231974 `RI_SE_SHOTGUN_MVT_PUMP` `@stop`; 4: the same `@stop@v1.1`; 11: 2908618300 `RI_SE_SHOTGUN_SHELL` |
| 3042 F2 | 5: 3835880431 `RI3042_SE_GRAB_LEVER`; 6: 3430096898 `RI_SE_SHOTGUN_PICKUP_I`; 7: 1762366329 `RI_SE_SHOTGUN_PICKUP_H`; 8: 3713528881 `RI_SE_SHOTGUN_HAND_RELOAD_A`; 9: 1306247460 `RI3042_SE_RELOAD_A`; 10: 2626270253 `RI3042_SE_RELOAD_B` |
| 3040 M1911 | 9: 4011733426 `RI3040_SE_RELOAD_A`; 10: 1723664427 `_B`; 1: 3748353186 `_C`; 2: 1375402122 `_E` + 599071332 `_D` |
| 3047 V61 | 9: 999252073 `RI3047_SE_RELOAD_B`; 10: 1860130758 `_C`; 1: 4094454040 `_A`; 2: 527011809 `_D` |
| 3124 USM-AI | 9: 696504162 `RI3117_SE_RELOAD_E`; 10: 3903860849 `RI3117_SE_RELOAD_F`; 1: 2826146651 `RI3047_SE_GET_WEP_D`; 2: 1083173504 `RI3047_SE_GET_WEP_B` |
| 3048 SYG-12 | 9: 1028693329 `RI3048_SE_RELOAD_C`; 10: 3994740882 `_B`; 1: 3430096898 (the F2's bolt-back click); 2: 1762366329 (the F2's bolt-forward click) |
| 3049 WCX | 9: 2654909845 `RI3048_SE_RELOAD_A`; 10: 3994740882; 1: 3430096898; 2: 1762366329 |
| 3125 Dragoon | 9: 1675735353 `RI3113_SE_RELOAD_A`; 10: 949146101 `RI3113_SE_RELOAD_B`; 1: 3430096898; 2: 1762366329 |
| 3023 GM 79 | 11: 194076821 `RI3023_SE_RELOAD_B`; 12: 1523159280 `_RELOAD_START`; 13: 3941260967 `_RELOAD_END` ("code 12 / 13 not wired yet") |
| 3008 Wolfsbane | 11: 315834017 `RI3008_SE_RELOAD_BULLET`; 12: 719712247 `RI3008_SE_EJECT_BULLET`; 13: 372434422 `RI3008_SE_MVT_CYLINDER_ROLL` |

`VARIANT_OF`: 3081, 3135 -> 3046; 3087 -> 3042; 3084, 3147 -> 3036; **3021, 3085 (W870) -> 3036** ("the survey backs
it: the W870 knows SHOTGUN_MVT_PUMP and _SHELL"); 3082 -> 3040; 3083 -> 3047; 3086 -> 3048; 3129 -> 3125; 3050, 3122 ->
3040 (S.T.A.K.E and Samurai Edge reload with the M1911's names); 3116 -> 3008.

**The pump's one sound cut in two** (`:467-476`, four Tefa lines of 2026-10-24): the M1897 has ONE pump sound holding
both "chhk"s. A key's suffixes: `@stop` = play, then `stopTriggered(id)` after `pump_split_ms` (220 ms, in
sounds.json); `@seek` = start at the split with `seekTrigger(id, ms)`; `@v1.1` = volume through a
`via.wwise.RequestInfo` (`set_Volume`) handed to `trigger(UInt32, RequestInfo)`. Final state, Tefa worn 15:27: the
FIRST half both ways ("it's more subtle"), the push forward 10 % louder `[reported]`.

**How a sound is actually played** (`play()`, `:393-455`), tried in this order `[inferred-static]`:
1. **The container that knows it:** every `via.wwise.WwiseContainer` on the player, its children three deep, and the
   weapon is asked `exists(System.UInt32)`; the first that says yes is kept per sound (`find_container()`, `:352-374`)
   and `trigger(System.UInt32)` (or the RequestInfo form) is called on it. The header's history says this is the one
   that made sounds audible: "With the container search live ...: every gun's handling sounds play"
   (`modding-notes/2026-10-24b-first-wear-grab-palm-clicks.md:147`) `[reported, worn 2026-10-24]`.
2. The container the game itself used for a weapon-motion sound, if it says it knows the id (only filled while
   `LISTEN_CONTAINERS` is on; it is OFF, see 5).
3. A made track: a fresh `app.WwiseWeaponTriggerTracks` with `set_TriggerId`, handed to the player's
   `WwiseWeaponMotionSequence.weaponTrigger(...)` with layer 1 ("accepted but silent" on build 7, `:325-326`).
4. The weapon's own container, then the player's (or the other way round for an `OnCharacter` sound).
A wrong guess is silent, not wrong: a sound only plays through a container that knows it (`:543-545`).

**When it runs:** `re.on_pre_application_entry("UpdateHID", ...)` (`:592-609`): writes the has-mask for codes 1-13,
and when slot 62 moved plays every key of that code and logs "handling sound N -> key 'name': played / FAILED (how)".

## 3. The empty click (`dryfire.cpp`)

Tefa, 2026-10-30 (`dryfire.h:1-2`): "add an empty click sound to every RT press if gun is empty or needs racking before
the shot ... a quick short click, so that on repeated presses the sound doesn't cut out anywhere".

1. **When:** a fresh RT press (`bridge::pressed(S_RTRIG)`), hands free (`S_CAN_USE_HANDS`, no cutscene), a gun our
   reload handles (`reload::managed_now()`), and the gun will not fire (`why_not()`, `:39-45`), in this order: a rack
   is due, a revolver / GM 79 is open, the magazine is out, loaded == 0. Not on the open Wolfsbane held in the left
   hand (there RT puts a round in, `:103`).
2. **Never cut off:** a press within `DRY_CLICK_GAP_S` 0.15 s of the last counted one stays quiet (`:107-110`).
3. **Wait for the game first** (Tefa 2026-11-01: "the game also plays an empty sound once, sometimes multiple times
   before going quiet, so the hammer cocking sound cannot play with the games own sound"): the press is held
   `DRY_WAIT_S` 0.12 s; if slot 182 `S_GAME_SFX_SEQ` moved meanwhile, ours stays quiet. Slot 182 is bumped by the
   sounds script's listener on every gun sound the game itself plays, except our own replays and names holding
   `_MVT_SMALL`, `_MVT_RUN`, `_MVT_WALK`, `WHOOSH` (`sounds.lua:127-135`).
4. **What plays** (`play_click()`, `:81-88`): (a) `app.PlayerGun.requestShootNoneBullet()` only if `DRY_GAME_SHOT`,
   which is `false`: measured, it is a BLANK SHOT, the full gunshot sound, -9 dBFS, and counted as a shot
   (`settings.h:281`); (b) the game sound given job 12 in the menu, if any; (c) else the wav
   `reframework/data/visceral_re8/sfx/dry_hammer.wav`, read once into memory, `PlaySoundA(SND_MEMORY | SND_ASYNC |
   SND_NODEFAULT)`.
5. **The wav:** `dry_hammer.wav` is a recording of the game's own M1851 hammer cock
   (`SND_MOT_RI3008_SE_MVT_PRE_SHOT`, wwise 740255369), 133 ms, -13 dBFS (`modding-notes/2026-11-01d-the-empty-click.md:24-26`)
   `[reported]`. Before it: `dry_click.wav`, 40 ms made by `tools/make_dry_click.py`, about -14 dBFS for 80 ms; Tefa:
   "it doesn't sound like the gun click sound ... swap every empty click sound for a short one like the hammer being
   cocked". Both files and `bolt_click.wav` are in `dev-archive/native/sfx/`.
6. A test switch: a file `dry_click_off` in the data folder mutes ours (`:67-79`).

**What the game has by itself** (`2026-11-01d...md:5-17, 27-28`) `[reported, simulator, n=1 each]`: Village has no
empty click of its own that could be found (224 name guesses, none exists); it asks to reload instead. Its own empty
sound was heard once: on the first empty pull of the F2 run dry WITH spare rounds (-26 dBFS), then nothing on eight
more pulls; never with no spare rounds.

## 4. The silencer (`foley.cpp`, and the script's two skips)

- `foley.cpp`: native pre-hooks on every `weaponTrigger` / `manualTrigger` overload of
  `app.WwiseWeaponMotionSequence` (the layer is `argv[3]` / `argv[2]`). The game's sound is SKIPPED when (a) the
  Wolfsbane is held in the left hand (`gate::holding()`) and the layer's motion is ready / aim / lowered
  (2100..2399, or 2421), or (b) the palm is on its hammer (`gate::on_hammer()`) and the motion is a shot motion
  (2400..2499). Our own replays pass: nothing is skipped within `FOLEY_OWN_SOUND_S` 0.5 s of a `bridge::sfx()` call.
  Wolfsbane only. Tefa 2026-11-06 lines in the header; the cause is tagged `[hypothesis]` there.
- In the sounds script's own hook: in VR, the block's gun foley is skipped on every gun (`BLOCK_SOUNDS_OFF`,
  `:286-298`, Tefa 2026-11-09: "remove the gun sound from blocking, and only leave the exhale breath sound"): names
  holding `_SE_MVT_GUARD`, and in 23xx motions `_SE_HAND` and `_SE_MVT_AIM`. And the after-shot skip of a hand-owned
  sound (codes 1-8 of the held gun) in a 24xx motion (the earlier note).

## 5. Faults and lessons written in the old files

- Hooking all ~30 `WwiseContainer` trigger methods from Lua: "game is performing very poorly" (Tefa, worn 2026-10-24
  15:39); it found nothing the two motion-sequence hooks do not. Off (`LISTEN_CONTAINERS = false`, `:186-188`).
- The two motion-sequence hooks are LUA hooks that run on every weapon sound the game plays, with several game calls
  inside (`get_MotionID`, `get_TriggerId`, `get_TriggerIdName`, `get_field`).
- Sound objects kept across frames are held with `add_ref` and let go with `release` (`:171-180`).
- First wear of the sounds: "no handling sound played at all" until the container search
  (`2026-10-24b...md:100, 136, 147`).

## 6. What rebuild 2 already has

- **No sound part for guns at all.** `reload.h:28-29` lists "rumble and sounds (step 6)" as not in the step; RE8-202..204
  name the LEMI's sounds as not done (`modding-notes/2026-12-19-lemi-gun-shapes-wrap-rack-release.md:55-56`)
  `[reported]`. The old sounds script is not installed (`rebuild2/lua/` has no sounds file).
- **A native sound call through the gate, proven on doors:** `doors.cpp:254-263`: `gate::ask(gate::Kind::DoorSound,
  ...)` calling `app.DoorBehavior.CallSE(System.UInt32)`. The gate's own text names "a sound trigger" as a thing that
  must be asked of it (`gate.h:3-4`). So a gun sound is a new `gate::Kind` (e.g. `GunSound`), asked from a part's
  frame step `[inferred-static]`.
- **Every MOMENT the old build asked a sound at already exists as a log line or a pulse:**
  - slide / pump / bolt: `rack.cpp:85` ("is back (N %)": the pump or bolt at FULL -> codes 3 / 6), `:86-92` ("PUMPED" /
    "BOLTED" -> 4 / 7), `:110` ("part is pulled" -> 1), `:115-129` ("RACKED" -> 2); the bolt's lift:
    `partmove.cpp:318-319` ("the bolt is up" / "is down" -> 5 / 8).
  - magazine out / in: `reload.cpp` (`take_rounds_out()` `:256`; the seats `:413, :432, :559`); shell in:
    `shells.cpp:165-173` ("the shell is in").
  - `haptics.cpp` / `bridge::pulse()` (RE8-221, today) already rides most of these moments: the sound asks can sit on
    the same lines.
- **"Will not fire now" for the empty click:** `rack::due()`, `rack::pump_due()` (`rack.h:41-42`), `reload::mag_seated()`
  (`reload.h:43`), `ammo::loaded()`, `boltright::active()`; the right trigger: bridge slot `S_R_TRIGGER` (43); and the
  plugin already tells the script not to hand RT to the game (`S_BLOCK_FIRE`, slot 64 -> `__visceral_block_fire`,
  `re8_vr.lua:370`). `trigger.cpp` already eases the trigger joint on the same button.
- **Hook rules to keep:** `doorsounds.h:23-25` (rule 8): a hook may run on any game thread, so it only reads its own
  argument, compares with numbers worked out beforehand on the main thread, and counts. "No game call, no log line,
  no object from inside them."

## 7. What rebuild 2 lacks (this is the port), and what must change shape

1. **The player, native.** The container search (`exists(UInt32)` over the player's and the weapon's
   `via.wwise.WwiseContainer` components, three children deep), `trigger(System.UInt32)`,
   `trigger(System.UInt32, via.wwise.RequestInfo)` with `set_Volume`, `stopTriggered(System.UInt32)` after
   `pump_split_ms`, all as gate requests. The found container is per sound AND per gun object: drop it on a new
   `gun::now().generation` / `ready::now().generation` (rule 7); the old script kept it for the whole run, across guns.
2. **The table.** `GUN_SOUNDS` + `VARIANT_OF` as a data file (e.g. `gunsounds.json` in the data folder, read like the
   other tuning files) rather than code: 11 guns' rows and the variants are in section 2. The learned-run fallback
   and the menu's "heard" list need the Lua hooks and can stay behind (see 4).
3. **The empty click.** `why_not()` on rebuild 2's states (section 6); the 0.15 s gap; the wav from memory. Two things
   to decide, not to copy blindly:
   - the "wait 0.12 s for the game's own sound" needs slot 182, i.e. a listener on the game's weapon sounds. In
     rebuild 2 the trigger is held back from the game while a pump / bolt is due (`S_BLOCK_FIRE`), so the game cannot
     make its own empty sound then; for "empty" and "rack due" (`rack.cpp` keeps the gun at 0 for the game) the game
     DOES get the trigger and may play its one-time sound or ask to reload (`reload.cpp`'s hook skips the game's
     reload request for our guns) `[inferred-static]`. Whether the game's own empty sound still happens in rebuild 2
     is `[hypothesis]`: one robot run with the recorder (`tools/sim/hear.py` in the old tools) says.
   - `PlaySoundA` plays through Windows, not the game: not placed in the world, not under the game's volume, and one
     at a time. The old build lived with it (the 2026-11-19 ideas check lists item 31 as "DONE with a
     substitute"). The game-sound way is job 12 = the hammer's own trigger 740255369 on a container that knows it,
     which only the Wolfsbane's does `[hypothesis]`.
4. **Listening, if wanted at all.** The old listener broke rule 8 as rebuild 2 writes it (game calls inside a hook,
   in Lua, on every weapon sound). A rebuild-2 listener can only count and compare `argv` against values prepared on
   the main thread. What is lost without it: learning new guns' sounds (the table is already filled for every gun
   but the GM 79's open / close), and slot 182 (point 3).
5. **The silencer.** `foley.cpp`'s test needs the layer's `get_MotionID` inside the hook: also a game call in a hook.
   Rebuild-2 shape: the frame step reads the upper-body layer's motion id once a frame (`fireclip.cpp` already reads
   layers) into an atomic; the hook compares that and returns skip / call. The same hook then serves the block foley
   (Tefa 2026-11-09) and the after-shot hand-owned sounds (ids from the table, as an atomic set).
   With `partmove::keep_shut` (b302) the F2's bolt no longer moves after a shot but its four sounds still play
   (`...f2-aftershot-and-w870-shell.md`, "Why it might not be enough"): this hook is where they go quiet.
6. **Not in the old build either:** a sound for the slide stop, the F2's case hitting the floor, the magazine landing
   (floormag.cpp, today). The board row asks only for slide, pump, bolt and the dry click.

## 8. Order I would build it in `[hypothesis]`

1. the native player + the table, with ONE gun's codes wired (the LEMI's 1, 2, 9, 10: Tefa's worn words exist for
   them); proof = the log line "played (the container that knows it)" and the PC's sound recorded on the robot run;
2. pump (3, 4 with the split) and bolt (5-8) on `rack.cpp` / `partmove.cpp`'s existing moments;
3. the empty click;
4. the silencer hook (after-shot sounds, block foley);
then a build number each, as the row says.
