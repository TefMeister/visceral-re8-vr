# 2026-12-22 reader: RE8-207, the W870's shell port: what the old build used, and how to try LoadingGate_FK_0

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, built or deployed; no source
file was changed. The diff below is a suggestion, NOT applied.
Old build = `dev-archive/native/` (b178). Rebuild 2 = `dev-archive/rebuild2/native/src/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a note, a log or a data file in the repo says it
(cited); `[measured]` only for numbers found recorded in a file; `[hypothesis]` = my guess.

## Short answer

1. **The old build never used `LoadingGate_FK_0`.** No file in the repo touches that joint; its only mentions are the
   2026-10-24 survey's joint list and today's notes `[inferred-static]`. No place, turn or axis of it is recorded.
2. **The old build's port for the W870 was the same joint rebuild 2 uses now, `ShotgunCartridge_FK_0`** (for the M1897
   `Bullet`), so "the wrong joint" is not what the old build shows. What differs is HOW BIG the port was and how the
   shell went in: the old port was a zone of **8.1 cm** (16 cm before 2026-11-04) the HAND docked to with LG, then LT
   put each shell in; rebuild 2 asks the shell's MIDDLE to come within **5 cm** of the joint with no dock
   `[inferred-static]` + `[measured, zones.json]`.
3. **The SYG-12 has no shell port in either build**: it is a magazine gun (`R::MAG`), its port is the magazine well.
4. So before swapping the joint, one probe run and a bigger reach are cheaper and tell more (section 4). The
   LoadingGate swap is written out in section 5 for when the probe says the shell joint rests in the wrong place.

## 1. What the old build did for the pump shotguns, step by step

Files: old `reload.cpp`, `reload_pose.cpp`, `shells.cpp` (68 lines), `pairs.cpp`, `zones.cpp`, `settings.h`,
`lua/visceral_re8_shell2.lua`.

1. **Which guns:** `shells::port_gun()` (old `shells.cpp:27-30`) = reload by ROUND, shape LONG, no breech: the M1897
   `ri3036` (+ `3084`, `3147`) and the W870 TAC `ri3021` (+ `3085`). The SYG-12 `ri3048` / `3086` is `R::MAG`
   (old `weapons.cpp`, the same rows in rebuild 2 `gun.cpp:38-39`) `[inferred-static]`.
2. **The shell joint:** `reload.cpp:112-117` takes the first that exists of `Bullet`, `ShotgunCartridge_FK_0`,
   `Bullet00`, `Five_Bullet00`, `Ammo01`. M1897 -> `Bullet`; W870 -> `ShotgunCartridge_FK_0` (its survey list: root,
   Body, Slide, Trigger, vfx_muzzle, `LoadingGate_FK_0`, `ShotgunCartridge_FK_0`, Cartridge, all under Body;
   `dev-archive/recon/2026-10-24-gun-survey/survey-log.txt:151-158`) `[inferred-static]` + `[reported]`.
3. **Its rest:** the joint's local place and turn are read once, while no round is in the hand (`:118-120`,
   `g_shell_rest`, `g_shell_rest_rot`) `[inferred-static]`.
4. **The port = where that joint IS while it sits at rest in the gun, measured in the world, kept relative to the right
   hand's IK target** (`capture_port()`, `:143-148`; `port_world()`, `:149-155`). It is captured only while the joint's
   local place is within 2 mm of its rest (`:1100-1101`), and again at each pouch grab (`:824, :837`). Why it is
   measured and not worked out: on 2026-10-19 the spot computed "from the joint's local numbers through the gun
   object" was 0.35 m (F2 magazine) and 0.60 m (shell) off where Tefa brought it
   (`modding-notes/2026-10-18-manual-reloads-from-re7.md`, the 00:31 run; old `reload.cpp:136-139`) `[reported]`.
5. **The zone on it:** the port is published as the zone `well` (`pairs.cpp:41`, name "shell port", hand-pose spot 8;
   `:144-148`): centre = the measured port + that gun's `well` offset in zones.json (`zones::center(WELL, port)`),
   size = that gun's `well` r, default `DOCK_ITEM_M` 0.16 m (`zones.cpp:72`, `settings.h:154`) `[inferred-static]`.
6. **Loading:** a pouch grab puts up to `SHELLS_PER_GRAB` 2 shells in the left hand (`settings.h:546`). With rounds in
   the hand and LG held, the hand entering the port zone DOCKS there (`pairs.cpp:175`: "round(s) in hand at the shell
   port: the left hand docks there (LT puts each in)"); each LT press puts ONE in (`shells.cpp:41-63`; Tefa in the
   headset 2026-11-05: "one shell at a time by pressing LT when docked") through `insert_round()` -> the game's
   `reload(1)`, sound code 11, the game's finger clip `round_in`, a rumble `[inferred-static]` + `[reported]`.
7. **No slide-in was drawn.** The shell joint was carried in the hand and put back at its rest when the round went in
   (`shell_home()`, `reload_pose.cpp:305-307`); nothing moved along the barrel. Rebuild 2's slide-in (Tefa 2026-12-19)
   is new, so the old build never needed the port joint's TURN, only its place `[inferred-static]`.

## 2. The numbers that are recorded

| what | number | where | tag |
| --- | --- | --- | --- |
| M1897 `Bullet`, rest, local to Body | 0, -0.015, -0.013 m | `modding-notes/2026-10-18-manual-reloads-from-re7.md`, the 00:19 run's joint list | `[measured 2026-10-19, n=1]` |
| M1897 `Reload_Slider` (the fore-end), rest | 0, -0.014, 0.228 m | the same line | `[measured 2026-10-19, n=1]` |
| M1897 `Bolt`, rest | 0, 0.023, -0.076 m | the same line | `[measured 2026-10-19, n=1]` |
| W870 `ShotgunCartridge_FK_0`, rest | **not written anywhere before today**; today: "27 cm in front of the gun's origin" | `modding-notes/2026-12-22f-...md:65` | `[measured 2026-12-22, n=1, simulator]`, as the session wrote it |
| W870 `LoadingGate_FK_0`, rest | **not recorded anywhere** | - | - |
| W870 zone centres, pump to shell port | 16.7 cm | `modding-notes/2026-11-04-where-the-left-hand-lands-and-the-zone-sizes.md:36` | `[measured 2026-11-04]` |
| M1897 zone centres, pump to port | 24.2 cm | the same line | `[measured 2026-11-04]` |
| W870 port zone size | 8.1 cm (Tefa's size; was 16; a measured shrink was put back) | the same note `:41-43, :58`; still in rebuild 2's `data/zones.json` `"3021": {"pump": {"r": 0.071}, "well": {"r": 0.081}}` | `[measured, file]` |
| M1897 port zone | r 9.4 cm, moved -0.001, -0.01, 0 m | `data/zones.json` `"3036"` | `[measured, file]` |
| W870 port zone offset | none (no x / y / z in its `well` row) | `data/zones.json` `"3021"` | `[measured, file]` |
| rebuild 2's reach, hold, slide | 5 cm, 0.45 s, 6.5 cm deep, hand follows 3 cm | `rebuild2/data/shells.txt` | `[measured, file]` |
| the W870's shell alone is mesh part 50 | 50 | `modding-notes/2026-11-11-two-shells-and-a-palm-of-rounds.md:40` | `[reported, flat, n=1]` |

What the numbers say `[my inference]`:
- On the M1897 the shell joint rests 1.3 cm behind and 1.5 cm under the Body joint, and the fore-end 22.8 cm ahead of
  it: the port is at the receiver, the pump well ahead. The old "pump to port 24.2 cm" matches that (22.8 + 1.3).
- On the W870 the old measure was "pump to port 16.7 cm" with the SAME kind of zone on `ShotgunCartridge_FK_0`. If the
  shell joint is 27 cm ahead of the origin, the pump's zone centre was about 27 +/- 16.7 cm from the origin: 43.7 cm
  if the port is behind the pump (a plausible fore-end place on a gun whose origin is at the rear of the receiver or
  the grip), 10.3 cm if the port were AHEAD of the pump (not plausible on a pump gun). So the old numbers fit "the
  shell joint rests behind the pump, at the receiver", i.e. where a real 870's loading port is `[hypothesis]`: it
  hangs on where the W870's origin is, which no file says.
- So the recorded numbers do NOT show that `ShotgunCartridge_FK_0` rests in the wrong place. They are as consistent
  with "right place, 5 cm reach too tight for the robot" as with "wrong place". The session's own wording is "not
  reached or is not where the shells go in".

## 3. Was the old W870 port ever worn?

- The zone spheres for "W870 pump, shell port" were drawn and checked by picture on the simulator
  (`modding-notes/2026-11-01b-the-spheres-only-the-first-ball-drew.md:21-22`) `[reported]`.
- Tefa on the shells: "too small for the M1897, right for the W870 TAC" (`2026-10-25a-...md:71`); "shells go in one tap
  after another (Tefa 2026-11-15)" (`2026-11-19-ideas-and-board-check.md:44`) `[reported]`. Neither line says which gun
  was in hand for the port itself, and no note says "the W870's port is in the wrong place". I found no worn report of
  the W870's port being off `[inferred-static: absence, searched modding-notes for "shell port" / "port"]`.

## 4. Do this first: one probe line, then the reach (no source change for the first)

1. **`tools/sim/q_gunjoints.lua`** (through `probe.py`, the W870 in hand) prints every joint of the gun in the GUN's own
   frame in mm, with its turn and parent. One run gives `LoadingGate_FK_0` and `ShotgunCartridge_FK_0` side by side:
   which of the two sits under the receiver just ahead of the trigger guard, and which way each one's +z points
   (`shells.cpp:218` slides the shell along the port joint's own +z). Run it on the M1897 too: its `Bullet` line is
   the known-good pattern to compare with (the M1897's shell slid in on b274-b278). Write the two lines into
   modding-notes: they are the missing rows of the table above.
2. **The reach.** `shells.txt` line 2, first number: 5 -> 8 (the old W870 port's size) and run `shelltest.py` again.
   `shelltest.py` steers by `shells.port_d` and prints it; the smallest `port_d` it reached on b301 says at once
   whether the port was 6 cm away (reach) or 30 cm away (place). If that number is in today's log, no run is needed.

## 5. The change that tries LoadingGate_FK_0 (not applied)

What has to stay true: the SHELL COPY still rides the shell joint (`pool.cpp:623`, `gun::SHELL_JOINTS`: the pool's copy
has the shell's mesh on `ShotgunCartridge_FK_0`, part 50). Only the PORT, i.e. where the hand's shell must come to and
where it slides in, moves to the other joint. So `shells.cpp` needs a second joint, not a different first one.

```diff
 // gun.h, beside SHELL_JOINTS
+// 2026-12-22 (RE8-207): where a shell goes IN, when it is not the shell joint's own rest: the W870's loading gate
+// (gun survey 2026-10-24: "LoadingGate_FK_0 < Body"). A gun without it (the M1897) keeps its shell joint as the port.
+inline const wchar_t* const PORT_JOINTS[] = {L"LoadingGate_FK_0"};

 // shells.cpp, the statics (line 56)
 MO* g_bullet = nullptr;                  // the gun's own shell joint, at rest at the loading port
+MO* g_port = nullptr;                    // the joint the shell goes in at: the loading gate if the gun has one, else g_bullet
+bool g_port_told = false;

 // shells.cpp, find_joints() (line 127)
-    if (g.generation != g_gun_gen) { g_gun_gen = g.generation; g_bullet = nullptr; if (g.transform) for (const wchar_t* n : gun::SHELL_JOINTS) if ((g_bullet = jointwriter::joint_by_name(g.transform, n)) != nullptr) break; }
+    if (g.generation != g_gun_gen) {
+        g_gun_gen = g.generation;
+        g_bullet = g_port = nullptr;
+        g_port_told = false;
+        if (g.transform) for (const wchar_t* n : gun::SHELL_JOINTS) if ((g_bullet = jointwriter::joint_by_name(g.transform, n)) != nullptr) break;
+        if (g.transform && !switches::off("shellgate")) for (const wchar_t* n : gun::PORT_JOINTS) if ((g_port = jointwriter::joint_by_name(g.transform, n)) != nullptr) break;
+        if (g_port == nullptr) g_port = g_bullet;
+    }

 // shells.cpp, pose() (lines 181-184)
     Vec3 bp{};
     Quat bq{};
-    const bool port_ok = joint_at(g_bullet, bp, bq);
+    Vec3 sp{};                                   // the shell joint's own place and turn (the way in, its +z)
+    Quat sq{};
+    const bool shell_ok = joint_at(g_bullet, sp, sq);
+    bool port_ok = joint_at(g_port, bp, bq);
+    if (port_ok && shell_ok) bq = sq;            // the gate gives the PLACE; the turn stays the shell's own (see below)
+    else if (!port_ok && shell_ok) { bp = sp; bq = sq; port_ok = true; }
+    if (port_ok && shell_ok && !g_port_told) {   // once per gun: both joints in the gun's own frame, for the notes
+        g_port_told = true;
+        Vec3 gp{};
+        Quat gq{};
+        if (transform_at(gun::now().transform, gp, gq)) {      // the gun transform's world place and turn (base.h's own reader)
+            const Vec3 a = rotate(conjugate(gq), bp - gp), b = rotate(conjugate(gq), sp - gp);
+            LOGI("%s shells: the %s: port joint at %.1f %.1f %.1f cm, shell joint at %.1f %.1f %.1f cm (the gun's own axes), %.1f cm apart; the port is the %s",
+                 TAG, gun::now().kind->name, a.x * 100, a.y * 100, a.z * 100, b.x * 100, b.y * 100, b.z * 100, length(bp - sp) * 100.0f, g_port != g_bullet ? "loading gate" : "shell joint");
+        }
+    }
     if (port_ok) g_port_p = bp;
```

Notes on it:
- `transform_at` stands for whatever `base.h` already has for a transform's world place and turn (the joints here are
  read with `via.Joint.get_Position` / `get_Rotation`, `shells.cpp:117-121`; the gun's `via.Transform` has the same two
  getters). I did not look the helper's name up: use the one `gunshapes.cpp` or `leftgrip.cpp` uses.
- **Why the turn stays the shell joint's:** the slide (`shells.cpp:215-219`) turns the shell onto `bq` and pushes it
  `DEPTH` along `bq`'s +z. That works on the M1897 because `Bullet`'s own axes are a shell's axes. A GATE is a flap: its
  +z is its hinge's business, not the tube's `[hypothesis]`. Taking only its PLACE and keeping the shell joint's turn is
  the safer first try. If `q_gunjoints.lua` shows the two joints' turns are the same anyway, nothing is lost.
- **A gate's joint sits at its HINGE, not in the middle of the opening** `[hypothesis]`: expect the shell to arrive a
  centimetre or two off the opening's middle. That is what the `well` offset in `zones.json` `"3021"` was for in the
  old build; rebuild 2's `shells.cpp` does not read it. If the place is close but not right, a tenth to twelfth number
  in `shells.txt` (a port shift, cm, the gun's own axes) is the smallest way to tune it by eye.
- **The gate moves.** `shells.cpp` reads the joint every frame (`joint_at`), so if the game's own motion swings
  `LoadingGate_FK_0` (after a shot, or with the pump), the port swings with it `[inferred-static]`. With the pump kept
  shut (b302's `keep_shut`, today's pump change) the body's motion still runs, so watch `port_w` in `evp_state.json`
  during a shot. If it jumps, read the joint's place once per gun at rest and keep it relative to the gun (the old
  build's `capture_port()` idea, `reload.cpp:143-148`).
- The switch name `shellgate` in off.txt is my suggestion: with it in off.txt the port is the shell joint again, so
  both can be compared on one build with no rebuild (rule 10's way).
- Nothing else in rebuild 2 reads `g_bullet` or the port (`leftgrip.cpp` has no shell-port zone; the Grip Zones
  window's `well` row comes from `reload::well()`, the magazine's) `[inferred-static]`.

## 6. What rebuild 2 lacks next to the old build here (for the row's later steps, not for this test)

- No port ZONE: nothing is drawn at the port and the Grip Zones window cannot move or size it (the old `well` zone on
  a shell-port gun; `zones.json` `"3021"` / `"3036"` still carry Tefa's sizes for it, unread).
- No dock and no LT: the old flow was dock with LG, LT per shell; rebuild 2 is "bring it within reach and it slides
  in". That is Tefa's newer wish (2026-12-19), so not a lack, but it is why 5 cm matters so much more now.
- Two shells per grab (old `SHELLS_PER_GRAB` 2, `visceral_re8_shell2.lua`): rebuild 2 takes one.
- The M1897 - Mercenaries / Shadows of Rose and the W870 - Mercenaries are in rebuild 2's table as pump guns, so the
  same code runs for them; none was ever run in either build `[inferred-static]`.
