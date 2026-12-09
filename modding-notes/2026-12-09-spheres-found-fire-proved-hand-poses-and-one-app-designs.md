# 2026-12-09: the zone spheres found and fixed (b215); FIRE proved steppable; designs: hand poses in rebuild 2, FIRE on the timeline, ONE app for desktop and VR

Board rows RE8-107 (spheres, hand poses), RE8-110 (FIRE), RE8-113 (one app, new). Build PC, Fable, `/lm` claim, the game
on the OpenXR Simulator with robot hands, nobody in the headset. Tefa, 2026-12-09: *"can you do the fable work on re8 and
the enhanced vr presence app, and combine all the features into one VR app as well, so it's the same on the desktop and VR,
just VR has all the window view controls and buttons that have already been set across all the apps separately"*.

## 1. The zone spheres: two causes, both fixed (b215)

**Cause A: a model set in the moment its file is first asked for never becomes ready.**
`[verified-live 2026-12-09, simulator, n=3: the pool's first sphere, a script sphere on a never-asked model, the same model on a later object]`
`via.render.Mesh.get_MeshReady` stayed false for good on the pool's first sphere (the pool asked for the file and set it in
the same step); setting the model again later did not help; the same model on an object made a few seconds later was ready
at once. A part that is not ready draws nothing. The pool's old test (`getMesh() != null`) passes either way.

**Cause B (the one that hid every sphere): the material.**
`[verified-live 2026-12-09, simulator: 13 ready spheres with the material drew nothing; 3 + 3 without it drew, three at once]`
The orange and white squares are the game's look for a mesh with NO material. With `systems/effect/vfx_default_axis.mdf2`
really applied (`get_MaterialNum` 1, `MaterialReady` true) a ready sphere draws nothing. b178's spheres only ever showed
because its `set_Material` never took (its own note of 2026-10-30: "get_MaterialNum 0 on a drawn sphere").
The b178 finding "only the first ball made ever drew" (2026-11-01) is most likely cause A seen from outside `[hypothesis]`.

Ruled out on the way `[verified-live, n=1 each]`: where in the frame the object is made (before UpdateBehavior,
UpdateMotion, PrepareRendering all work); making it in two steps; `.ctor` spelling; hidden at the making; the frustum,
occlusion and small-object culling switches, ignore-depth, static / dynamic mesh, LOD mode (none makes a sphere with the
material appear). `GameObject.setActive` does not exist in this game (the log said "was not found"): b212's change did nothing.

**The fix, `pool.cpp` (b215):** the model's file is asked for first and the object is made only 2 s later; after the model
goes on, the part must report ready within 3 s, else the object is destroyed and made again (3 tries, then the plain
sphere); no material is set, ever. `leftgrip.cpp`: an open row that is not said again for 3 s is closed (the windows
rewrite it once a second; a window that died left its sphere in the game).

**Proof:** rows mag, part (slide) and well opened one after the other on the simulator: each sphere in the picture, around
the gun, at the size zones.json says (LEMI: mag 10.9 cm, slide 12 cm, well 16 cm radius). `[verified-live 2026-12-09,
simulator, pictures, n=1 run of b215]`. Not seen in the headset; not seen by Tefa.

Seen on the way: in the save used ("Village - Church") the robot's monitor pose holds the gun a few cm over a table; a
sphere below the grip is partly inside the tabletop there (the world hides it; the gun itself draws over everything).

**Tools kept** (`dev-archive/rebuild2/tools/sim/`): `visceral_re8_probe.lua` + `probe.py` (a console into the running
game through one file, for a game with no connector: run any script text at UpdateMotion, dump any object's draw
settings; `probe.py in` / `out` puts it in and takes it out, it is never part of a build), `shotdiff.py` (did anything
appear in the game's window: a picture from outside against a kept one, pixels counted).

## 2. FIRE is steppable: what the running game showed

`[verified-live 2026-12-09, simulator, LEMI, n=1 shot recorded, n=1 shot held]`
- The robot's trigger starts, in the same frame: the gun's own clip (the gun object's one motion layer: id 5 idle ->
  **id 1, 42 frames**, about 0.7 s) and the body's clip on layers 1, 2, 9, 10 (**id 2422, 42 frames**) with layer 8 -> 3000.
  After it the body goes to 2100, the gun back to 5.
- Held by script (speed 0 and the frame written every UpdateMotion on the gun's layer and body layers 1, 2, 8, 9, 10):
  the game stayed in the clip for 15.7 s and never left it; frames 1, 2, 3, 4, 6, 9, 14, 22 were set and pictured; the
  slide stands at a different place on the early frames. Let go: the clip ran out normally.
- **The muzzle flash was on none of the held frames.** It is an effect on its own clock, not part of the clip.
- Not looked at: the kick. Rebuild 2 has no recoil kick of its own yet (b178's came from the Hands Off scripts), and in VR
  the arms follow the controllers, so the body clip's own kick does not move the gun.

## 3. Design: hand poses in rebuild 2 (step 2e) -- for Tefa's yes

1. **Where they live:** Hand Poser's own per-gun files, format unchanged (`hand_poser/guns/<gun>.json`, a pose per
   "<gun> @ <spot>", joints as angles), with the numbered spots (L1.., R1.., `spot_numbers.json`). Tefa's b178 poses come
   back from the 2026-11-25 backup. One set of files for Hand Poser in the headset and the Hand poses tab at the monitor.
2. **Who applies them:** a new native part `handpose.cpp` (C++, the default), nothing in Lua. Each frame, per hand: the
   spot the hand is at (from `leftgrip` / `reload` / `puppet`: ready at slide, slide, slide at the back, the same from the
   left, ready at magazine, magazine, magazine in hand, ready at well; right hand: the grip, trigger pulled) -> that
   spot's pose for this gun (else "any gun @ spot", else nothing: the hand stays as it is) -> asked of the joint writer as
   the finger joints' local turns (a new owner, between fingers-rest and the hand parts), eased 0.12 s from pose to pose.
   `fingers.cpp` keeps the EMPTY hand; `handpose` has a hand that is at a spot. One writer per joint as always.
3. **Tuning live:** the mod itself reads Hand Poser's `command.json` (the joints the window holds) and writes its
   `state.json`, so the window and the tab work with no script in the game and nothing fights over a joint.
4. **Order:** (a) the part reading the files, the LEMI's spots, proof on the simulator: a pose file changed = the finger
   moves in the picture, the log names gun, spot and pose; (b) the live route (command / state); (c) the Hand poses tab.
5. Not in it: wrist offsets per spot (the dock's kept hold already does that), new spots (they come with each gun).

## 4. Design: FIRE on the timeline (RE8-110) -- for Tefa's yes

1. **FIRE** (a move like the others, on every gun): the app asks one shot (the robot's trigger at the monitor); the mod
   (`fireclip.cpp`) holds the gun's clip and the body's on frame 0 the moment the gun's layer changes clip, and tells the
   app the clip's length. The slider, the step buttons and Q / E are then the clip's real frames (the LEMI: 42). LET GO
   lets it run out. Per gun the clip is found by itself (whatever starts on the gun's layer with the trigger), nothing typed in.
2. **The slide** is part of that clip: seen frame by frame as it is.
3. **The muzzle flash** cannot be frozen with the clip. **PLAY SLOW** beside FIRE: the shot played with the whole game
   slowed (5 to 100 %), so flash, slide and hands are seen together. First build step: prove the game's time scale slows
   the flash `[not tested]`; if it does not, the flash gets its own look-up later.
4. **The recoil kick** does not exist in rebuild 2. It is built here as the gun hand's target pushed back and up along
   keys on the SAME frames (the key frames of 2b: `tracks.json`, move "fire", part "gun"), so it is tuned on the slider
   like the magazine's path, and a docked left hand rides it because its hold is measured from the gun. Start numbers
   from b178's kick per gun where it had one.
5. **Order:** (a) the hold and the slider on the LEMI; (b) PLAY SLOW and the flash check; (c) the kick keys; (d) the other
   guns as Tefa reaches them. Worn check at the end: the kick's feel, hands riding the gun.

## 5. Design: ONE app for desktop and VR (RE8-113) -- for Tefa's yes

Replaces decision D1 of 2026-12-06 ("the five apps stay") step by step, on Tefa's word of 2026-12-09.

1. **One program, Enhanced VR Presence, with two faces.** The same tabs, the same files, the same numbers.
   - **Desktop face** (as now): mouse and keys, the fly camera strip, the timeline with the puppet hand.
   - **VR face**: the same window shown through Window View, worked with the controller buttons the separate apps already
     share (the kit: left trigger picks the section, left stick the slider, right stick tunes, A ticks, B unticks, X undo,
     Y redo, the right trigger clicks). Bigger rows, wider not taller, nothing moving in the window. The fly strip and the
     puppet timeline are hidden (in the headset the hands are the player's own); HOLD there is Hand Freeze.
   - Which face: by itself (Window View's controller mode running = VR), with a button to switch by hand.
2. **Tabs, each one of today's apps:** Moves | Grip zones | Hand poses (Hand Poser) | Holsters (Holster Zones) |
   Timings (Animation & Timing, FIRE) | Weapon (Weapon Poser: aim and SIZE) | Body (Body Poser, RE8-112) | Freeze (Hand
   Freeze) | Collision. Greyed until built, saying which step brings it.
3. **Same files, so nothing breaks on the way:** every tab reads and writes the file its app uses today. A separate app
   keeps working until its tab has been worn and passed by Tefa; then it is retired (repo kept with a pointer, nothing
   deleted). Window View itself stays its own program: it is the thing that shows windows in the headset.
4. **Source shape:** the kit's controller files (`Nudge.cs`, `NudgeNav.cs`, `SliderUndo.cs`) come into the app's `kit/`
   through the shared-kit sync; one `Tab<Name>.cs` per tab plus its file code lifted from the app; a `Face.cs` that every
   row asks "desktop or VR" (sizes, which strips show). No tab reaches into another (D2, D3 stay).
5. **Order (each step usable alone):** V1 the VR face on the Grip zones tab that exists (proves the controller scheme and
   the face switch in one tab; the spheres now show, so it can be checked in the headset); V2 Hand poses (after section
   3's mod part); V3 Weapon (the smallest app); V4 Holsters; V5 Timings with FIRE; V6 Freeze; V7 Body; Collision last.
6. **Open for Tefa:** (a) retire each separate app once its tab passes in the headset, or keep them all for good;
   (b) Body Poser (approved 2026-12-08 as its own public app) built straight as the Body tab instead; (c) the app's repo
   is private today while the poser apps are public: public once the VR face works, or stay private.

## 6. Tefa's answers (2026-12-09 18:4x, away from the PC: "pc all yours")

Verbatim: *"i cannot be at the pc at the moment - 12 yes 13 retire 14 yes 15 public 10 we'll do it all from scratch 11 yes
but you have to explain how to use it later in a MS session 9 if you can please test it. pc all yours"*

- **One app (section 5): yes.** (a) Each separate app is **retired** once its tab has passed in the headset (repo kept,
  a pointer, nothing deleted). (b) Body Poser is built **as the Body tab** (V7), not its own app. (c) The
  enhanced-vr-presence repo goes **public** once the VR face works.
- **Hand poses (section 3): yes, from scratch.** The b178 poses are not brought back; the files start empty and every
  pose is made fresh (through Hand Poser in the headset or the Hand poses tab). Everything else in section 3 stands.
- **FIRE (section 4): yes**, and a `/ms` session walks Tefa through using it once built.
- **The spheres at the monitor:** checked by me first (robot and app), then by him.

## Not established

- The spheres in the headset, and with Tefa's eyes at the monitor (b215 is installed).
- Whether a sphere made in the first seconds after a scene change needs the remake (the code has it; never seen to fire).
- FIRE on any gun but the LEMI; the flash under a slowed game; everything in sections 3 to 5 is design, nothing built.
