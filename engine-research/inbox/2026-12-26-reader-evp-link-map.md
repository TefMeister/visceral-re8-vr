# EVP link map: every file, key and command between Enhanced VR Presence and the Village mod (rebuild 2, b317 source)

2026-12-26, the session's reader. Static reading only: nothing was launched, built or run. Sources:
`~/github-backups/enhanced-vr-presence/app` + `/kit` (the app, C#) and
`~/github-backups/visceral-re8-vr/dev-archive/rebuild2` (`native/src`, `lua`, `data`, `tools/sim`).

Tags: **[read in source]** = the code says so as it stands (the house tag would be `[inferred-static]`: nothing here was
seen running); **[inferred]** = my conclusion from two or more places, not written in one line of code.
App paths below are relative to `enhanced-vr-presence/app/`, mod paths to `rebuild2/native/src/` unless said.

---

## 1. SUSPICIONS FIRST (most likely a real fault at the top)

| # | What looks wrong | Where | Tag |
|---|---|---|---|
| S1 | **A stale `aim_live.json` beats `zones.json` for good.** The script keeps the last live file (`live`) and uses it whenever its `gun` is the gun in hand; nothing ever clears it and the file stays on disk over a game restart. LOAD SETUP (writes zones.json only), Weapon Poser, or a hand edit of zones.json change nothing in the game for that one gun until a Weapon-tab slider is touched again. Test: tune LEMI, LOAD an older setup, read `gun_w`: predicted unchanged. | `lua/visceral_re8_aim.lua:47-50, 76-77`; `TabWeapon.cs:159-167`; `Setup.cs:132-139` | read in source |
| S2 | **The guns that open to load (GM 79, Wolfsbane, Handcannon): the app shows "default"'s zone numbers, the mod ignores "default" for them.** First touch of the SIZE slider on "part" writes 141 mm +-1 (default's) over the live 80 / 100 mm; the "well" row the same with 160 mm. The zone jumps. | `leftgrip.cpp:236-239` (layers) vs `Zones.cs:68-76, 84-87` | read in source |
| S3 | **Big-magazine row ("mag-hc"): the mod starts it from the "mag" numbers, the app does not.** With only "mag" tuned (the LEMI: 68 / 39 / 21 mm), the app shows mag-hc at 0 / 0 / 0; the first place step writes x y z near zero and the zone jumps by the whole "mag" offset. Only seen with the custom magazine fitted. | `leftgrip.cpp:260-273` vs `Zones.cs:79-83` | read in source |
| S4 | **LENGTH and ALONG are dead on the "well" row** (and on the breech guns' well): the well is placed by `zone_numbers`, which reads x y z r only; its sphere is always a ball. | `leftgrip.cpp:632-646`; `reload.cpp:290-296`; `breech.cpp:435`; `gateload.cpp:422`; `TabZones.cs:150` | read in source |
| S5 | **Spheres tab, TILT does nothing on a hand sphere.** The line is the bone's own direction, tilted about the joint's x FIRST, then turned about y; a bone lying along its joint's x is not changed by a turn about x. TURN works. (Palm and forearm lines are not exactly on x: a small effect there.) | `fingerwall.cpp:275-282`; bones along x: `bodyposer.cpp:178` | inferred |
| S6 | **Spheres tab rows are named "left / right, up / down, back / front" but move along the BONE's own x / y / z** (hands, body) or the WORLD's x / y / z (world spheres). They cannot pass "left is left". The Collision tab's same numbers are honestly named "bone x / y / z". Needs Tefa's word (rename, or turn the move into the viewer's sides). | `TabSpheres.cs:40-41, 370-375`; `solids.cpp:125, 134`; `HandZones.cs:94-95` | read in source |
| S7 | **Spheres tab sizes past the mod's clamps do nothing:** size goes to 300 mm, length to 600; the mod stops a gun shape at r 100 mm, a hand sphere at r 200 mm / len 500 mm. (Body and world: r 1 m, len 3 m: fine.) | `TabSpheres.cs:42`; `gunshapes.cpp:148`; `fingerwall.cpp:233-234`; `solids.cpp:87-88` | read in source |
| S8 | **A hand more than 20 cm inside a body or world sphere is not pushed at all** (the push is thrown away as "a reading gone wrong"). A big world sphere (a wall as one r = 0.5 m ball) lets a fast hand through its middle. | `wall.cpp:40, 205` | read in source |
| S9 | **Body and world spheres stop only the two HAND balls** (3.5 cm round the palm's middle). Not the fingers, not the forearm, not the gun's shapes. And not while: the app holds the hand, a controller sleeps, another part placed the hand that frame, the left hand is docked on the gun. "wall" in off.txt also switches them off (the push lives in wall.cpp); `collide.on` 0 does NOT. | `wall.cpp:193-201`; `solids.h`; `plugin.cpp:188-189` | read in source |
| S10 | **No code stops a hand or a gun on the game's own walls, doors, tables, floor.** rebuild 2 never asks the game's physics for the hands (the only collider code is the doors', and praydog's rays in re8_vr.lua are his own). "World" collision today = spheres Tefa places by hand in `solids.json`, drawn and counted only within 8 m. | grep of `native/src` + `lua`; `solids.cpp:21, 126` | read in source |
| S11 | **Holsters tab DOWN / UP slider runs to +40 cm, the mod keeps every spot's height at or under 0.** A value above the head snaps back to 0 about 1.5 s later. | `TabHolsters.cs:28`; `holsters.h:53`; `gamevalues.cpp:71`; `reload.cpp:199` | read in source |
| S12 | **PLAY SLOW at 100 % holds the shot instead of playing it** (100 is turned into 0 = "held"). The slider's own help says 100 % = "as in play". | `TabFire.cs:77` | read in source |
| S13 | **"Magazine insert", its key frames, the FINISH flag and the band's "magazine on its way in" exist for the LEMI only.** The app's track gun is the constant "3046"; the mod looks the move up under the gun IN HAND. Every other magazine gun has no guided way in and no finish mark, and the app cannot make one. The spot list's GO on "magazine in hand" still fires the move on any gun: the mod then logs `puppet: tracks.json has no move "mag-insert" for gun N`. | `Tracks.cs:27-32`; `Link.cs:358-376`; `MainWindow.cs:570`; `TabSpots.cs:81`; `puppet.cpp:258-280, 322`; `reload.cpp:69, 449` | read in source |
| S14 | **The gun picker has 12 guns; the mod knows 15** (GM 79 item 2576167331, Wolfsbane 331140406, Handcannon PZ 634755339 are missing from the app). The command `gun:<item id>` takes any id, so the robot's own `evp.py set cmd=gun:<id>` reaches them; no button does. | `TabWeapon.cs:33-40`; `gunpick.cpp:24-29, 216-229` | read in source |
| S15 | **zones.json carries rows nothing reads:** `"pump"` (M1897 "3036", W870 "3021": Tefa's old tuned sizes) and `"handle"` (default). The pump guns' front zone is the "grip" row at the built-in 10 cm on the pump's joint. Their `"well"` rows are dead too: the shell port is not a zone (S16). | `data/zones.json`; `leftgrip.cpp:247-256, 492-501` | read in source |
| S16 | **The shotguns' shell port has no row, no sphere and no control in the app.** Its reach is the 7th number of `shells.txt` (5 cm), measured from the shell's middle to the `Bullet` / `LoadingGate_FK_0` joint. The Grip zones tab shows a pump shotgun one row only ("front grip" = the pump). | `shells.cpp:30-31, 189-226`; `reload.cpp:185-189, 429-434` | read in source |
| S17 | **SAVE SETUP / LOAD SETUP / autosave leave out per-gun tuning:** the gun's kick keys (`kick.json`), its collision shapes (`gunshapes.json`), its finger poses (`hand_poser/guns/*.json`), its number keys. Saved: tracks, zones (with "aim"), gripdata lines, magtune. | `Setup.cs:79-95, 124-146` | read in source |
| S18 | **Finger-gap line on the Collision tab: "(n) = the shape" is really the n-th measured TUBE**; a shape with nodes shifts every number after it. | `GunShapes.cs:241`; `gunshapes.cpp:209, 222, 320` | read in source |
| S19 | **A missing "show" means opposite things for handzones.json:** the mod hides (needs `show: true`), the app shows VISIBLE lit. Gun shapes and solids default to shown on both sides. Only until the app's first write. | `fingerwall.cpp:222`; `HandZones.cs:245` | read in source |
| S20 | **"gun air" (0.5 mm built in) cannot be shown or set on its row:** the fine rows step whole millimetres; the first touch makes it 0 or 1 mm. | `TabCollision.cs:91-97, 133`; `fingersettings.h` (air_gun) | read in source |
| S21 | **Spheres tab, ON: arrows on a body or world sphere write a junk `"shape"` number** (the "body shape stays" guard sits in the gun's branch, where it can never run). The mod ignores it; UNDO gets a step for nothing. COPY's limit there is 256, the mod's room 96. | `TabSpheres.cs:333-350, 305` | read in source |
| S22 | **Magazine in hand / spare: LEFT / RIGHT's sign is a guess in the app's own words** ("[hypothesis 2026-12-17: the seated magazine's axes are the gun's]"). The mod applies the shift in the magazine's own axes. Must be measured. | `HandBand.cs:149-151`; `magtune.cpp:39, 103-113` | read in source |
| S23 | **One bad number anywhere in evp_state.json (a "nan") makes the whole app say "not in play".** `hmd_room` is printed raw from the bridge with no check. | `Link.cs:257-353`; `puppet.cpp:391-393` | inferred |
| S24 | Polish: the tab title and status say "gun 3040", not "M1911"; the status line is amber for every gun but the LEMI; the kick line says "(the mod's built-in)" when "default" keys are in use; TabHolsters' header still says Village has one spot. | `Shell.cs:261`; `MainWindow.cs:568`; `TabKick.cs:179-181` | read in source |

**Keys the mod reads that the app never writes** (not faults: the robot's own): evp.json `"pose"` (7 numbers, the hand's
target in the gun's space, `puppet.cpp:178-179`), commands `rounds:<n>` and `reloadarm:0|1` (`puppet.cpp:584-598`),
zones.json `"on"`, `"_visual"` (`show`, `see_through`), tracks.json `"travel"`, `spheres.txt`, `shapes_on_top.txt`,
`off.txt`, `shells.txt`, `breech.txt`, `boltright.txt`, `trigger.txt`, `second_items.txt`.
**Files the app writes that the mod never reads** (by design): `sphere_colours.json`, `spot_numbers.json`,
`pose_diary.jsonl`, `%APPDATA%\EnhancedVRPresence\Village\game-values.json` (never used for Village: every value is `[kept]`).

### What the stand-in folder switch does NOT keep away from the real PC (matters for step 2 of the job)

All [read in source]:
- `--game <folder>` alone still writes the gun autosaves into the real `Documents\Enhanced VR Presence\setups`; `--setups <folder>` is needed too (`Program.cs:25`, `Setup.cs:34-35`; theme.txt and hotkeys.json follow it).
- The robot's command file is a fixed path, `~/github-backups/visceral-re8-vr/dev-archive/rebuild2/tools/sim/puppet_cmd.json` (`Input.cs:249-252`): every HELD / PRESS, HANDS UP, AMMO, GAME MENUS, F1 / F2 drag and FIRE writes the REAL one. HANDS UP and "robot back" START `python puppet.py` (`Input.cs:288-321`).
- The Game / Collision / Holsters tabs find ANY running game by its program name and talk to its pipe, whatever folder was given (`TabGame.cs:71-75`).
- The fly camera writes `%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json` (`Link.cs:381-387`); the Freeze tab opens Hand Freeze's real shared block (`TabFreeze.cs:61-69`).
- At start: the registry (`HKCU\Software\Classes\.evpsetup` pointed at the exe that ran, `Setup.cs:167-178`), `evp_start.log` beside the exe, `%LOCALAPPDATA%\EnhancedVRPresence\input.txt`, two system-wide low-level hooks (keys, mouse; `Input.cs:75-96`).
- One copy only: a second start hands over to the running one and ends (`Program.cs:30-31`).
- Opening a Grip zones row or picking a sphere turns FLY on and takes the foreground (`MouseTarget.cs:39-42`, `MainWindow.cs:277-285`).
- Files changed in the data folder with no "real" edit: `evp.json` (always, every 0.4 s), `tracks.json` (start: adds "3046" "mag-insert" when missing; HAND ON / APPROACH add a move), `zones_open.json` (a row opened), `handzones.json` / `solids.json` (a Spheres category clicked: sel, node, show), `aim_live.json`, and beside it `hand_poser\spot_numbers.json` and `hand_poser\pose_diary.jsonl`.

---

## 2. THE LINK MAP

The mod's data folder: `<game>\reframework\data\visceral_re8\` (`paths.h`). Log lines go to REFramework's own log
[inferred: `base.h:29-31` calls its `log_info`], every line starts `[visceral-re8] <part>:`.
The mod's answer file `evp_state.json` is written 4 times a second after the hands are final (`puppet.cpp:356-441`, `STATE_S`).
`off.txt` (switch names, one a word) is read ONCE at start (`switches.cpp`).

### 2a. evp.json (the heart beat and the commands)

Written whole by `Link.SayNow()` on a thread of its own: 30 ms after any change, every 400 ms regardless (`Link.cs:195-238`).
Read by `puppet.cpp read_said()` every 50 ms when its time stamp changed; older than 2 s = the app is gone, everything off (`puppet.cpp:149-181`, `STALE_S`).

Example: `{"puppet":true,"fly":false,"lg":true,"move":"rack","zone":"part","step":12,"cmd":"take","cmd_seq":3,"fire":false,"fire_seq":0,"fire_frame":0,"fire_slow":0,"near_dir":[1,0,0],"show_spot":{"hand":"l","spot":"magazine in hand"}}`

| Key | Set by (app) | Read into (mod) | Units / sense | See it |
|---|---|---|---|---|
| `puppet` | HOLD box, HAND ON, Magazine insert, HAND APPROACH (`MainWindow.cs:243-259`, `TabZones.cs:217-234`, `Approach.cs:57-71`) | `g_said.puppet` -> `g_on` (needs a known gun in hand, the hands the player's, and a move, zone or pose) `puppet.cpp:554-555` | bool | state `puppet`; log `puppet: ON: the left hand is the app's (...)` / `puppet: off: ...` |
| `fly` | F3 FLY/MOVE, key F, a hand mode, GO, opening a zone row (`MainWindow.cs:421-434`) | `g_fly` -> bridge slot 59, read by `lua/visceral_re8_bridge.lua` (head does not move the body); holster spots hang from the head as it was (`holsters.cpp:264-288`) | bool | state `fly`, `body_w` must stand still while `cam_w` moves; log `puppet: the fly switch is ON` |
| `lg` | HAND ON (true), approach (false) | `puppet::lg()`: counts only with no zone, or a zone that HAS a kept hold (`puppet.cpp:519`) | bool | state `lg`, `dock` |
| `zone` | HAND ON / open row with a hand already on / approach: the row name `part`, `slide-left`, `mag`, `mag-hc`, `grip`, `well` | hand's target = that zone's middle minus the controller offset `c2t` (`puppet.cpp:288-318`) | row name | state `zone`, `ltarget_w`, `ltarget_gun`; log `puppet: the hand onto the zone "..." (its kept hold \| no kept hold...)` |
| `move` | `mag-insert` (LEMI), a part's move from the state file (`rack`, `rack-left`), `near-<row>` | track looked up under the gun in hand's number (`puppet.cpp:258-280`) | name | state `move`, `steps`; log `puppet: gun N move "x": k keys of 60 steps: ...` on every read of tracks.json |
| `step` | the big slider, FIRST / LAST / steps, Q / E with its tick (`MainWindow.cs:314-318`) | part pulled = step / steps (`partmove.cpp:247-253`); magazine place = `track_at` (`puppet.cpp:325`) | frames 0..60 | state `step`, `part.p` (0..1), `part.by` = "app" |
| `cmd` + `cmd_seq` | `take`, `letgo` (Magazine insert / LET GO), `gun:<item id>` (gun picker) | done once per new number (`puppet.cpp:575-602`); `gun:` needs no puppet | text | log `puppet: the app asked "x" but puppet is not on`; `gunpick: gun N (name): given \| had it`, `... asked the weapon change for it`; state `gun`, `guns` |
| `fire`, `fire_seq`, `fire_frame`, `fire_slow` | Timings tab: FIRE, LET GO, PLAY SLOW, the shot slider (`TabFire.cs:66-84`) | `fireclip.cpp` (`puppet::fire_on()` etc.) | frame of the gun's firing clip; slow in percent, 0 = hold | state `fire`: `state` idle / armed / held / slow, `clip`, `frames`, `frame`, `body`; log `fireclip: armed -> held: the gun's clip N (...)` |
| `near_dir` | HAND APPROACH: unit vector, the gun's own axes, from the zone's middle toward the drawn left hand (`Approach.cs:33-43`); only while the move is `near-` | `g_said.near_dir`; none = {1,0,0} = the gun's LEFT (`puppet.cpp:302`) | gun axes, +x = left | state `near.dir` |
| `show_spot` {hand,spot} | Hand poses tab: a click on a spot; FOLLOW THE HAND clears it (`TabSpots.cs:61-75`) | `puppet::show_spot()` -> `handpose.cpp:420-455` | hand "l" / "r" | state `show` ("l:spot"), `lspot`, `lspot_at`, `lpose`; log `handpose: left hand at '...'`, `... takes '<file>'` |

### 2b. evp_state.json keys the app reads (`Link.Read`, `Link.cs:257-354`)

`gun` (number from "riNNNN"; 0 = none or a gun the table does not know), `gunname`, `puppet`, `fly`, `hands`, `lg`, `step`, `steps`,
`mag` (0 seated, 1 released, 2 in hand, 3 falling, 4 out, 5 going in, 6 on its path, 7 finished by the game; +10 a spare, +20 the old one in the palm: `reload.h`),
`dock` (0 none, 1 grip, 2 slide, 3 slide-left, 4 mag, 5 mag-hc: `leftgrip.h:23`),
`gun_w`, `lhand_w`, `rhand_w`, `mag_w`, `cam_w` (world: x y z then the turn x y z w), `hmd_room`,
`zone`, `zones` [{id, w[3], r, fitted}], `lspot`, `rspot`, `lspot_at`, `rspot_at`, `lpose`, `rpose`, `lj`, `rj` (15 joints x 3, degrees),
`fire{}`, `magtune{gun,file,fade,hold[3],spare[3]}`, `handzones{n,sel,sel_ok,sel_at,sel_q}`,
`gunshapes{gun,joints,n,sel,sel_ok,sel_at,sel_q,l_mm,r_mm,l_with,r_with}`, `part{joint,ok,p,by}`, `partmoves[{row,move,title}]`, `tabs` (Village sends none = all tabs).

More in the file that the app does NOT read but a test can: `app`, `move`, `lshoulder_w`, `neck_w`, `body_w`, `ltarget_w`, `ltarget_gun`,
`c2t`, `t`, `near{row,move,depth,frame,wrote,shift,turn_q,dir}`, `magtune.reads / hold_rot / spare_rot`, `part.game_p / travel / turn`, `part_at`, `part_rest`,
`fingers{l_mm,r_mm,l_with,r_with,l_bend,r_bend,l_gone,r_gone}`, `wrap{on,gun_mm,toward}`, `gunshapes.lh_gun`, `solids{n,shapes,world_near,sel,sel_ok,sel_at,push_mm[2]}`,
`shells{st,in_pouch,pouch_d,port_d,shell_w,port_w,taken,in,loaded,carried}`, `rack{due,kept,held,worked,pump}`, `breech{kind,found,open,k,latch,hand,rounds,...}`,
`boltright{phase,k,...}`, `floormag{}`, `magrounds{}`, `trigger{held,k,deg,finger}`, `bbutton{}`, `tablets{}`, `guns[]` (item ids in the case), `holsters{in,cm,waits,aim_back,second}`, `backspots{}`.

### 2c. The files, tab by tab

| File (example) | App writes: where, on what | Mod reads: where, how often, into | Units, signs | See it |
|---|---|---|---|---|
| **zones.json** `{"3046":{"slide":{"x":-0.029,"y":-0.001,"z":-0.048,"r":0.12,"len":0.04,"axis":"z"},"aim":{...}},"default":{...}}` | Grip zones tab: `Zones.Step / ForgetOne / SetAxis` from `ZoneStepMm`, `ZoneSet`, `ZoneRowUndo`, `ZoneResetOne`, `ZoneAlong` (`TabZones.cs`), saved by swap (`Zones.cs:46-56`). Row "part" = key `slide`. | `leftgrip.cpp read_zones()` every 50 ms on a time-stamp change -> `g_zone_file`; `zone_of()` each frame; the well through `zone_numbers("well")` | metres in the GUN's own axes: +x LEFT, +y up, +z muzzle. The app shows right = -x (`Zones.cs:79-83`). One zone for both hands: no mirror. Size 10..400 mm in the app, no clamp in the mod; `len` 0..1 m (mod), 0..300 mm (app) | state `zones[].w` and `.r` (the well too); `zones_state.json` (r_cm, hand_cm); log `leftgrip: zones.json read (N entries)`; the sphere |
| **zones_open.json** `{ "key": "part", "t": 1766700000 }` | `Zones.WriteOpen`: a row opened / closed (zones and holster spots: key = `pouch`, `right_shoulder`, `right_hip`, `left_hip`, `left_shoulder`, `right_back`, `left_back`), again every ~1 s; SPHERE HIDDEN writes "" | `leftgrip.cpp:199-218`: every 50 ms; closed by itself after 3 s without a rewrite -> `g_open_key`; asked by `sphere_wanted()` in leftgrip, reload (pouch, well), holsters, backspots, breech, gateload | row name | log `leftgrip: the row open in the Grip Zones window: <key>`; the sphere |
| **aim_live.json** `{"gun":3046,"n":17,"aim":{"pitch":2,"yaw":-1,"roll":0,"x":0.5,"y":0,"z":-1,"size":0}}` + zones.json `"aim"` | Weapon tab sliders, RESET ALL, UNDO / REDO, and the hand band with nothing else to move (`TabWeapon.cs:159-218`, `HandBand.cs:188-196`) | `lua/visceral_re8_aim.lua`: live file 30 x a second, zones.json 4 x; applied to `re8vr.right_hand_rotation_offset / position_offset`; size = the weapon transform's local scale | degrees, cm, percent. File: + pitch up, + yaw LEFT, + roll LEFT, + x RIGHT, + y up, + z forward, all in the gun's own axes. The app turns yaw and roll round so slider-right = right (`TabWeapon.cs:21-22, 110`). Limits +-45 deg, +-10 cm, +-50 % | `gun_w` in the state file before / after; REFramework log `[visceral-re8 aim] weapon N: turned a / b / c deg ..., moved x / y / z cm` and `... size +N% (scale s)` |
| **tracks.json** `{"3046":{"rack":{"steps":60,"keys":[{"at":0,"pos":[0,0,0]},{"at":30,"pos":[0,0,-0.004],"rot":[0,0,10]},{"at":60,"pos":[0,0,0]}],"finish":24}}}` | KEY HERE, REMOVE KEY, FINISH FROM HERE, REMOVE FLAG, the hand band's six sliders (`Tracks.cs`), `EnsureMove` (HAND ON, APPROACH), `EnsureTracks` (start) | `puppet.cpp track_of()` every 50 ms on change -> `g_tracks`; used by puppet (app's hand), partmove (hand on a moving part, `hold-<row>` keys), approach (`near-<row>`), reload (`mag-insert` path, `finish`), handpose (key frames' pose files) | `pos` metres in the gun's own axes (+x left: the app's "right" = -x, `HandBand.cs:151`); `rot` degrees about the gun's x (tilt), y (turn), z (roll), engine order y*x*z (`handpose.cpp:358-370`); frame 0 of a `near-` move is locked at zero | log `puppet: tracks.json read (N gun(s))` + one line a move with every key in mm; state `ltarget_gun`, `near.shift`, `part.p` |
| **magtune.json** `{"3046":{"hold":{"pos":[0,0.03,0],"rot":[0,0,0]},"spare":{...}}}` | hand band with a magazine or spare in hand, or pinned (`MagTune.cs:61-86`); never writes "default" | `magtune.cpp look()` every 0.5 s -> `shift()` at each use | metres / degrees in the MAGAZINE's own axes; ignored past 0.30 m; left-right sign unproven (S22) | state `magtune` (`hold`, `spare`, `hold_rot`, `spare_rot`, `reads`, `fade`); log `magtune: magtune.json read (N entries)`; `mag_w` |
| **kick.json** `{"3046":{"keys":[[0,0,0,0],[2,2.5,0.6,7],[10,0,0,0]]}}` | Timings tab: KICK KEY HERE, REMOVE, three sliders, RESET THIS KICK (`TabKick.cs`) | `kick.cpp read_file()` every 0.25 s -> `g_keys`; own, else "default", else built in | [frame, back cm 0..15, up cm -10..10, muzzle-up deg 0..45]; back = against the gun's +z, up = its +y; applied to the RIGHT hand's target while a shot's clip is on | log `kick: kick.json read: keys for N gun(s)`, `kick: the shot is over (the gun went X cm back at its furthest)`; `gun_w` while FIRE holds the frame |
| **body.json** `{"joints":{"L_UpperArm":{"length":10,"width":-5,"size":0}}}` | Body tab sliders, BOTH SIDES, RESET THE BODY, UNDO / REDO (`TabBody.cs:123-166`) | `bodyposer.cpp read_file()` every 0.25 s -> `g_tune[side][part]` | percent -50..50. Parts `Shoulder` (length), `UpperArm` / `Forearm` (length, width, size), `Hand` (size), `Thigh` / `Shin` (width). L_ and R_ are separate numbers; BOTH SIDES writes both. Lengths only while the hands are the player's | log `bodyposer: L_UpperArm: length +10 %, width -5 %, size +0 %`, `bodyposer: body.json read: N part(s) changed`, every 5 s `... the hands are X m (left) and Y m (right) from their targets`; joint local places / scales by REFramework |
| **handzones.json** `{"show":true,"sel":0,"node":-1,"zones":[{"arm":"L","shape":1,"x":0,"y":0.008,"z":0,"len":0,"r":0.008,"yaw":0,"pitch":0,"rgb":[1,0.4,0.7],"name":"index finger 1","nodes":[{"x":0.004,"y":0,"z":0,"r":0.003}]}]}` | Collision tab's hand panel (`HandZones.cs`) and the Spheres tab's 14 hand categories (`TabSpheres.cs SpEdit`) | `fingerwall.cpp read_handzones()` every 50 ms -> `g_hz`; added to each arm's shapes after the flush | metres in the bone's first joint's own axes; `shape` 0..16 (index knuckle ... thumb tip, palm, forearm); arm "L" / "R" each its own list (no mirror made); yaw / pitch degrees | log `fingerwall: handzones.json read: N added zone spheres (left hand a, right hand b ...), picked s, shown yes`; state `handzones` (`sel_at` = the picked one's middle in the world) |
| **gunshapes.json** `{"show":true,"sel":0,"node":-1,"guns":{"ri3046_Inventory":[{"name":"slide top","on":"Slide","x":0,"y":0.01,"z":0,"len":0.14,"r":0.007,"yaw":0,"pitch":0}]}}` | Collision tab's gun panel (`GunShapes.cs`), Spheres tab's "gun" category | `gunshapes.cpp read_file()` every 50 ms, `cut()` on a change of file or gun -> `g_shapes` | metres from the joint named in `on` (or the gun itself), its own axes; yaw 90 = along its x, pitch 90 = along its y; r <= 0.1, len <= 0.6; OTHER SIDE mirrors x and yaw (`GunShapes.cs:68-77`) | log `gunshapes: <id>: joints a shape may ride: ...`, `gunshapes: <id>: N shapes read, picked s, shown yes`, `gunshapes: the left index finger is X mm inside the gun's shape n (name)`; state `gunshapes` (`sel_at`, `l_mm`, `r_mm`) |
| **solids.json** `{"show":true,"sel":0,"node":-1,"spheres":[{"name":"chest 1","on":"Spine_2","x":0,"y":0,"z":0,"len":0,"r":0.14,"yaw":0,"pitch":0},{"name":"the world 1","on":"world","wx":27.6,"wy":-33,"wz":89,"x":0,"y":0,"z":0,"r":0.06}]}` | Spheres tab, the 15 body categories and World (`TabSpheres.cs:269-300`); a world sphere is made at the RIGHT hand's place from the state file | `solids.cpp read_file()` every 50 ms -> `g_shapes`; `place()` each frame; the push in `wall.cpp:193-201` | metres; body: the joint's own axes (joints Head, Neck_0, Spine_2, Spine_0, Hip, L/R_Shoulder, L/R_UpperArm, L/R_Thigh, L/R_Shin, L/R_Foot); world: the WORLD's axes from wx wy wz. A joint name the body does not have = the sphere silently never shows | log `solids: solids.json read: N shapes (a in the world, b on the body), picked s, shown yes`; state `solids`: `n` (placed) against `shapes` (in the file), `world_near`, `push_mm` [left, right] |
| **colours.txt** 8 lines `r g b   # name` | GROUP COLOURS buttons, a zone row's COLOUR (`Colours.cs`) | `pool.cpp read_colours()` every 0.5 s -> `g_colours`; order MOVING, MAG, FRONT_GRIP, DRUM, WELL, HOLSTER, WALL, FINGER | 0..1 | log `pool: colours.txt read: N of 8 group colours`; the sphere |
| **hand_poser\guns\<gun> @ <spot>[ @ N].json** `{"joints":{"L_IndexF1":[0,0,-30]}}` (one folder up from the data folder) | Hand poses tab's 45 sliders, at most 20 x a second (`TabPoses.cs:238-255`); right hand on the grip: `<gun>.json`; no gun: `no gun @ empty hand.json` | `handpose.cpp file_for()`: a file in use every 50 ms, a missing one every 0.25 s; chain `<gun> @ spot` -> `any gun @ spot` | degrees, the joint's local Euler x (ROTATE), y (SEPARATE), z (CURL). The file is raw for each hand; the app turns the RIGHT hand's x and z round for show only (`TabPoses.cs:38`), so slider-right means the same on both hands | log `handpose: '<name>' read (N left finger joints, read k times)`, `handpose: left hand takes '<name>'`; state `lj` / `rj` (degrees as drawn), `lpose` / `rpose` |
| **reload.txt** `7 8 -20 -62 2 15` | never written by the app (the bridge writes it); `Ammo.cs:23-34` READS numbers 3..5 for the AMMO trip | `reload.cpp read_file()` every 0.5 s (`reloadparts.h:27`; reload.h's "every 2 s" is stale) | cm: well, pull-out, pouch right, up, forward, size | bridge `get`; log `reload: the well takes a magazine within N cm, ... the pouch is N cm big now` |
| **gripdata.txt / gripdata-learned.txt** `hold ri3046_Inventory slide x y z qx qy qz qw` | only LOAD SETUP rewrites the gun's lines (`Setup.cs:140-144`) | `leftgrip.cpp read_files()` every 2 s; a first LG on a part with no hold APPENDS to the learned file | metres + turn in the RIGHT hand target's frame | log `leftgrip: N holds read`, `leftgrip: LG took the slide of the LEMI (the kept hold \| NEW: the hand as it came, kept ...)` |

### 2d. The MCP Game Bridge (Game, Collision, Holsters tabs)

A named pipe `\\.\pipe\mcp-game-bridge-<game pid>`, one request a line (`<id> list`, `<id> set <name> <value>`), opened for one question at a
time (`TabGame.cs:82-122`). The mod side: `gamevalues.cpp` + `gamebridge/bridge.c`; every value is one number of a text file,
read at each `get` and written (whole file, by swap, rounded to 0.1 of the file's unit) at each `set` (`gamevalues.cpp:148-182`).
All are `[kept]` (the game's file keeps them), so they survive both restarts with no help from the app. `gamevalues` in off.txt = no bridge.

| Bridge name | File, number | Owner reads it | App control | Units (bridge = metres / degrees) |
|---|---|---|---|---|
| `holster.pouch_right / _up / _fwd / _size` | reload.txt 3..6 | reload.cpp, 0.5 s | Holsters tab, 4 sliders (1 cm) | file cm; right + = right of the head, up + = above (clamped -120..0), fwd + = ahead; turned with the head's left / right only |
| `holster.<right_shoulder, right_hip, left_hip, left_shoulder>_*` | holsters.txt 1..16 | holsters.cpp, 0.5 s | Holsters tab | the same; log `holsters: <key> (quick slot X): a cm right, b up, c forward of the head, d cm big` |
| `holster.<right_back, left_back>_*` | backspots.txt 1..8 | backspots.cpp | Holsters tab | the same |
| `reload.well`, `reload.pull` | reload.txt 1, 2 | reload.cpp | Game tab only | cm 2..30 |
| `collide.on` | wall.txt 1 | wall.cpp, 0.5 s | Collision tab tick | 1 = the hand wall pushes; log `wall: it pushes \| it only measures; the hand ball X cm, the forearm tube Y cm, the palm Z cm ...; the shapes are drawn \| not drawn` |
| `collide.show` | wall.txt 5 | wall.cpp | SPHERES VISIBLE / HIDDEN pair | grey balls of the hand wall |
| `collide.hand`, `collide.arm`, `collide.palm` | wall.txt 2, 3, 4 | wall.cpp | sliders, 0.5 cm steps | cm 1..12, 1..12, 0..15 |
| `collide.finger_knuckle / _middle / _tip`, `collide.thumb`, `collide.finger_palm`, `collide.finger_forearm` | fingerwall.txt 1..6 | fingerwall.cpp, 0.5 s | sliders in mm (1 mm steps) | mm |
| `collide.bend_max`, `collide.thumb_bend_max` | fingerwall.txt 7, 8 | fingerwall.cpp | sliders in degrees | deg 0..90, 0..60 |
| `collide.air_knuckle ... air_forearm` | fingerwall.txt 9..14 | fingerwall.cpp | sliders in mm | mm 0..15 |
| `collide.reach` | fingerwall.txt 15 | fingerwall.cpp | slider in cm | cm 30..150 |
| `collide.show_fingers` | fingerwall.txt 16 | fingerwall.cpp:517 | tick | pink finger shapes |
| `collide.gun_fingers`, `collide.air_gun` | fingerwall.txt 17, 18 (the shipped file has 16 numbers: the fallbacks 1 and 0.5 apply until first set) | fingerwall.cpp:524 | tick, slider | 1 = the left fingers stop on the gun's shapes; mm |
| `mod.series` | - | - | Game tab, read only | text |

Log on any fingerwall.txt change: `fingerwall: fingerwall.txt: knuckle a, middle b, tip c, thumb d, palm e, forearm f mm; a finger bends up to X deg, the thumb Y (knuckle air Z mm)` and `fingerwall: air kept, ...; hands checked within N cm`.
The Collision tab builds its rows from the `[switch]`, `[m lo..hi]`, `[deg lo..hi]` tags in each value's own sentence (`TabCollision.cs:59-111`); the Holsters tab from every `holster.<spot>_right` it finds (`TabHolsters.cs:96-134`).

### 2e. Things that never reach the mod

| Control | Where it goes |
|---|---|
| Freeze tab (FREEZE LEFT / RIGHT / BOTH, LET GO, BUTTONS TOO, RIGHT STICK CLICK FREEZES) | Hand Freeze's shared memory `Local\FlatToVR_HandFreeze_v4` (`TabFreeze.cs`): frozen mask at byte 8, buttons 180, stick toggle 188, the layer's heart beat 16, game name 40. Observable only there (and by the controllers standing still in the game). The layer must be on in the registry. |
| Fly camera (W A S D Z X, mouse, wheel, camera row GO) | `%LOCALAPPDATA%\OpenXR-Simulator\head_pose_command.json` `{"x":..,"y":..,"z":..,"yaw":rad,"pitch":rad,"roll":0}`; room metres, yaw + = left, 0 looks down -Z, pitch + = up (`Link.cs:381-387`, `FlyCam.cs`). Read back: `runtime_status.json` `head_tracking`. The room-to-world map comes from `cam_w` against `hmd_room`. Camera row sides are the viewer's own (the head's turn when flying began), distances 20 / 40 / 80 cm. |
| F1 LEFT HAND, F2 RIGHT HAND (mouse moves the robot's hand), LG / LT / RG / RT HELD, B / LT / RT PRESS (0.25 s), HANDS UP, F5 AMMO, F4 GAME MENUS, FIRE's own trigger pull, W A S D with FLY off | `tools/sim/puppet_cmd.json` (keys `left` / `right` = [right, height, forward (minus = ahead), yaw, pitch], `lg rg lt rt a b x y` 0..1, `lstick`, `stop`), read by `puppet.py run`, which feeds the simulator. The mod sees them as real controllers. `puppet.py` reads the REAL game folder's evp.json for the fly switch (its line 69). |
| THEME, hotkeys (Ctrl + number), SAVE / LOAD SETUP | `Documents\Enhanced VR Presence\theme.txt`, `hotkeys.json` `{"3046":{"1":"slide-left"}}`, `setups\<gun name> (<number>)\*.evpsetup` (+ `autosave.evpsetup`, `before-load\`) |
| SAVE MILESTONE / SAVE COMPLETE, the slider diary | `reframework\data\hand_poser\milestones\`, `complete\`, `pose_diary.jsonl` |
| FACE button | AUTO looks at Window View's block `Local\FlatToVR_WindowView_v2` (control mode at byte 536); the VR face hides the fly strip, the pad row, the camera row and the timeline and lets go of any app hand |
| Keys | F = fly; F1..F5 = the five top buttons; 1..0 = open that zone, Ctrl + number = give it to the open zone; Q / E = step every ticked slider; kept from the game by the keyboard hook while the app or the game is in front (`Input.cs:176-203`) |
| Sort Layout, HELP & INFO, narrow-window wrap (Reflow.cs) | the windows only |

---

## 3. THE WEAPONS AND THEIR ZONES

The table is `gun.cpp:19-58` (`KINDS`). The state file's `gun` is the number in the id; a gun not in the table reads 0.
Zones are worked out in `leftgrip.cpp zone_of()` (`:247-288`) from the gun's kind; their numbers come from zones.json (own over "default"; "default" not for the breech guns).

| Gun (id) | Kind | Rows the Grip zones tab can show | Built-in size | In the app's picker |
|---|---|---|---|---|
| M1911 3040, LEMI 3046, V61 Custom 3047, S.T.A.K.E 3050, Samurai Edge 3122, USM-AI 3124 (+ Mercenaries / Rose copies 3081, 3082, 3083, 3130, 3135) | magazine pistol, racks | `part` (slide, right), `slide-left`, `mag` or `mag-hc` (whichever is fitted is live), `well` | slide 14 cm, slide-left 10, mag 12, well = reload.txt 7 cm unless zones.json names one | the six main ones yes; the copies no |
| F2 Rifle 3042 (+3087) | magazine, long, BOLT | `part` (bolt), `mag`, `well`, `grip` (front) | 14, 12, well, 10 | yes |
| WCX 3049, Dragoon 3125 (+3129), SYG-12 3048 (+3086) | magazine, long, racks (joint Slide, else Handle, else Lever) | `part`, `mag`, `well`, `grip` | the same | yes |
| W870 TAC 3021 (+3085), M1897 3036 (+3084, 3147) | pump shotgun, rounds | `grip` only (the pump: it sits on the pump's joint until a hold is kept). NO well row, NO shell-port row | 10 cm | yes |
| GM 79 3023 | break-open, long | `part` (top of the barrel), `grip` (on its kept hold), `well` (chamber end) | 10, 10, well from breech.cpp | **no** |
| M1851 Wolfsbane 3008 | revolver, loading cover | `part` (drum), `well` (the cover, only drawn while open) | 8 cm | **no** |
| Handcannon PZ 3116 | revolver, swing-out drum | `part` (drum), `well` | 8 cm | **no** |
| Rocket Pistol 3115 | not handled | none | - | no |
| Knife 3022, throwables 3044, 3051, 3095, 3096, 3149, 3058, 3132, 3118, 3131 | not guns | none (the Weapon tab and the hand band's "weapon in hand" still work: `gun` > 0) | - | no |

The front grip of a long gun with no kept hold sits 40 % of the way from the part's joint to the muzzle joint (`leftgrip.cpp:436-447`); with a kept hold it sits ON the hold.
Kept holds shipped (`data/gripdata.txt`): LEMI grip, slide, slide-left; Wolfsbane grip; GM 79 grip. Every other part takes "the hand as it came" at the first LG and keeps it in `gripdata-learned.txt`.
Which zone wins: the hand (the PALM as drawn; the app's hand: its controller point) must be inside, then the nearest middle (`leftgrip.cpp:397-413`, `:327-339`). At most 6 zone spheres (`pool.h ZONE_COUNT`).

### Which mod code runs each zone's job

| Job | Code | How it is triggered | See it |
|---|---|---|---|
| Take hold (dock), let go | `leftgrip::pose()` (`leftgrip.cpp:560-604`) | LG pressed inside a zone; let go = LG up; glides on over 0.10 s | state `dock`; log `leftgrip: LG took the <part> of the <gun> (...)`, `leftgrip: the left hand let go of the <part> (LG let go)` |
| Rack: slide, charging handle, pump, bolt | `partmove::pose()` (`partmove.cpp:222-336`): docked + LT held, the controller's travel along the part's line (slide 4.5 cm, pump 8 cm; a move's `travel` in tracks.json overrides); `rack::frame()` counts it (pulled >= 0.85, then let go / pump home < 0.30) and gives the kept rounds; `eject::by_hand()` throws the case; a bolt lifts -60 deg first | LG on `part` (pump: `grip`) + LT + pull | state `part.p`, `part.by` ("hand"), `rack.due / worked / pump`; log `partmove: the hand's pull is live ...`, `rack: the <gun> is RACKED: N round(s) in`, `rack: the <gun> is PUMPED \| BOLTED: it fires again` |
| Bolt by the right hand | `boltright::carry() / hand()` + partmove's third source | LG + LT on the front grip, then a fresh RG | state `boltright.phase`, `part.p` |
| Magazine out and in | `reload::frame() / pose()` (states in `reload.h`); the way in: `mag-insert` path + finish mark when the gun has one, else the quick way | hand docked on `mag` + right B TAPPED (under 0.25 s) = released; pulled 8 cm (reload.txt 2) = out; back at the `well` = in; nobody docked + B = it falls; LG at the pouch = a spare | state `mag` code, `mag_w`; log `reload: <id> magazine: seated -> released, on the hand (...)`, `reload: a fresh \| kept magazine is in: N round(s) now ...` |
| Shell in (pump shotguns) | `shells::frame() / pose()` | LG in the pouch = a shell in hand; its middle within 5 cm of the port = slides in over 0.45 s | state `shells.st` (0 none, 1 hand, 2 slide), `port_d`, `in`, `loaded`; log `shells: a shell is in the left hand`, `shells: the shell is at the port (X cm): it slides in`, `shells: the shell is in: one round added` |
| Handcannon drum, GM 79 barrel and latch | `breech::frame() / pose() / hands()` (rules in `breechmath.h`, numbers in `breech.txt`) | drum: LG on it + LT + drag 5 cm left; LT with rounds = one in; LT empty = shut. GM 79: B tap = latch; LG on top or front grip + LT + 2 cm down / up | state `breech` (`open`, `k`, `latch`, `rounds`, `loaded`); log `breech: ...` |
| Wolfsbane cover | `gateload::frame() / carry() / hands()` | B tap = cover; LG = left hand carries the gun; RG at the pouch = rounds; RT = one in | state `breech` with `"kind":"gate"`, `phase`, `turns`; log `gateload: ...` |

Stretched zones: `len` + `axis` on any of the five gun rows (`leftgrip.cpp:270-275, 407-412`); not on the well (S4).
There is no "cylinder", "cover", "latch" or "shell port" ROW: the drum and barrel top are `part`, the cover and chamber are `well`, the port is shells.txt.

---

## 4. THE COLLISION CODE IN REBUILD 2

| Part | File | What stops on what | Switches | What it writes |
|---|---|---|---|---|
| Hand wall | `wall.cpp`, `wallmath.h` | each hand ball and forearm tube against the OTHER arm's; moves the hand's IK target | `collide.on` (wall.txt 1; 0 = measures only), `wall` in off.txt; stands down when docked, magazine out, another part placed a hand, the game's reload, the app's hand, a sleeping controller | log every 30 s `wall: in the last N s the hands were held apart in a of b pictures; the biggest push X cm; ...` and `wall: did the pushes arrive: left a asked, b placed by another part, c fell short; right ...`; `walkrec\wall-<time>.csv` (gaps and pushes in cm, every picture with a gap under 15 cm) |
| Finger shapes (17 a hand) | `fingerwall.cpp`, `fingermath.h`, `fingersettings.h` | each finger against the other arm's shapes: the finger BENDS (does not push the hand), up to `bend_max` | `fingerwall`, `fingerbend`, `fingertrace` in off.txt; sizes, airs, reach in fingerwall.txt | state `fingers` (gap mm per finger, the shape it met, bend deg); log `fingerwall: the left index finger is X mm inside the other arm's <shape>`; `fingertrace.csv` (every frame a finger is within 8 mm or bent) |
| Added spheres on the hands | `fingerwall.cpp:200-321` (handzones.json) | part of their arm: the OTHER hand's fingers bend on them | drawn with `show` or `collide.show_fingers` | state `handzones`; log on read |
| Gun shapes | `gunshapes.cpp` (gunshapes.json) | measured to every finger of both hands; the LEFT fingers stop / wrap on them while the hand holds a part or a magazine, the RIGHT fingers close on the grip (`fingerwall.cpp:519-555`) | `gunshapes` in off.txt; `collide.gun_fingers`, `collide.air_gun` | state `gunshapes.l_mm / r_mm`, `wrap`; log `gunshapes: the left ... is X mm inside the gun's shape n (name)`, every 10 s `gunshapes: same-frame check (F-488) ...` |
| Body spheres | `solids.cpp` (solids.json, `on` = a body joint) | each HAND ball (3.5 cm) | `solids` (and `wall`) in off.txt | state `solids.push_mm` [left, right], `n`, `shapes` |
| World spheres | the same file, `on` = "world" | the same hand balls, within 8 m of the player | the same | the same + `world_near` |
| Hands or guns on the game's own geometry | **none** | nothing | - | - |

Order in a frame (`plugin.cpp:159-210`): kick -> boltright / gateload carry -> partmove -> breech -> puppet -> leftgrip -> reload -> holsters -> approach -> solids::place -> wall::pose (hand wall + solids push) -> shells -> ... -> pool -> bodyposer -> armstretch -> fingerwall::pose -> [flush] -> gunshapes::place -> fingerwall::after_flush -> gunshapes::after_flush -> puppet::after_flush (the state file).
For "how far does the hand go in": `solids.push_mm` is the depth the hand ball WOULD be in (mm) at the last frame; the leftover after the push is `lhand_w` / `rhand_w` against the sphere's middle (`solids.sel_at` for the picked one) and its `r`.

---

## 5. WHAT I COULD NOT FIND OR DID NOT READ

- Whether the body joint names the Spheres tab uses (`Head`, `Hip`, `Spine_0`, `L_Foot` ...) all exist on Ethan: nothing in the source proves it; `solids.n` against `solids.shapes` will tell.
- The true sign of the magazine's own x (S22) and whether finger bones lie exactly on their joint's x (S5): both need the game.
- Not read line by line: `breech.cpp`, `gateload.cpp`, `boltright.cpp`, `rack.cpp`, `fireclip.cpp` (headers and log lines only), the app's `Reflow.cs`, `Help.cs`, `Pick.cs`, `PoseDiary.cs`, `KeyMarks.cs`, `SphereView.cs`, `Term*.cs`, the kit's `Nudge*.cs` / `Skin.cs`. Nothing in them writes a file the mod reads, as far as the file-name sweep shows.
- What the game does with the state file while its own menus are open (F-433): `puppet::after_flush` runs at PrepareRendering; whether that still fires in a menu is not in the source.
- The installed build's files were not compared with this source (the job said b317 is installed; this map is the SOURCE's).
