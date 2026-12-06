# 2026-12-06d: Enhanced VR Presence: SAVE / LOAD SETUP, the Grip zones tab (2c), picking in the picture (2d), b209

Board row RE8-107. Ordinary session, Build PC, Opus. Plan: `2026-12-06b-enhanced-vr-presence-step-2-plan.md`.
Tefa, after trying 2a + 2b at the monitor: *"4 the key thing is brilliant! ... 5 can you please make a save button next to
HELP & INFO, so i can actually save this setup as a file that the app recognizes 7 flying around looks great. it's all
good! i can finally start hand tuning things to a fine detail. please close the game and build the rest of the app if you
can do it on opus"*. Before that: the greyed-out buttons' words were unreadable; now a slightly darker green.

## Built

- **SAVE SETUP / LOAD SETUP** (app `Setup.cs`, `Handoff.cs`): one `.evpsetup` file holds a copy of every tuning file
  the tabs work on (tracks.json, zones.json, gripdata.txt, reload.txt, wall.txt). Saved under Documents, Enhanced VR
  Presence, setups, by default. A load first copies the files as they are into `setups\before-load\<time>\`. The app
  opens a setup by LOAD SETUP, by a file dropped on the window, or by a double click (the app registers the file type
  for this user at start). **One copy of the app at a time**: a second start hands its file to the open window and ends
  (two copies were found running earlier the same day, both writing evp.json).
- **Mod b209** (`leftgrip.cpp/h`, `puppet.cpp/h`): evp.json `"zone"` puts the held left hand on a grip zone (the hand's
  controller point at the zone's middle, the hand turned as it was); with a kept hold for that part the dock takes it, so
  the hand sits as in play. **A held grip is only given where a kept hold exists**: otherwise the dock would learn the
  puppet's hand as the part's hold. evp_state.json lists every zone of the gun in hand with its middle and size.
- **The Grip zones tab** (app `Zones.cs`, `TabZones.cs`): one button per zone the gun has; picking one = the hand onto
  it and its row open in zones_open.json (its sphere); 1 mm steps (Shift 5 mm) right / up / forward and size into
  zones.json for THIS gun, written the Grip Zones app's way (all three of x y z; right = -x); RESET; LET GO OF IT.
- **Picking in the picture** (app `Pick.cs`, `MouseFly.cs`): while flying, a left click on Village's own window picks
  the zone, gun, hand or magazine under it (nearest middle in its own size, as the mod picks a zone). A zone picked this
  way is the same as its button.
- `Selection.cs`: one picked thing for all tabs (D3).

## Proof

- App self-test: 42 checks PASS (setups: save, load, kept aside, refused; zones: the Grip Zones app's numbers both ways,
  RESET, the open row; picking: the line through a point of the window passes through the thing, a gun picked though a
  zone's ball is near, nothing picked far away). `[verified-numerically 2026-12-06]`
- Live, simulator, robot hands, b209 `[verified-live 2026-12-06, n=1 each]`: evp.json zone = mag, part, slide-left, mag:
  each took its kept hold ("LG took the ... (the kept hold)"), the well put the hand at its middle with no grip, nothing
  was written to gripdata-learned.txt. The app's Grip zones tab, pressed by posted clicks: the hand took the magazine,
  "right" and "up" moved the LEMI's magazine zone 0.066 -> 0.065 (x) and -0.088 -> -0.087 (y) in zones.json. Tefa's
  zones.json was put back as it was after the run.
- **The window's rule** (the plan's one unknown, D4) `[verified-live 2026-12-06, by eye, n=3 camera spots]`: Village's
  own window (1920 x 1421) shows the WHOLE LEFT EYE (the simulator's 1280 x 1400 eye, its lens angles from
  projection_log.json) stretched to the window, the eye 31.5 mm left of the game camera. Marks drawn by that rule
  (`tools/sim/pickmark.py`) sat on the gun's grip, both wrists and the top of the slide from three camera spots. A
  centred crop (the first guess) put every mark about 140 px too high. Not measured in pixels: no exact marker could be
  found in the picture (below), so the 15 px pass is judged by eye, not by number.
- The click itself was NOT tried: it needs a real mouse (the session never moves Tefa's mouse).

## Found

- **The grip-zone spheres do not show in Village's desktop picture** (pool "sphere 0 / 2 is ready", the row open in the
  log, nothing seen in the window's picture with the sphere's row open and shut). Whether they show in the headset was
  not checked. FAULTS.md row.
- `tools/sim/pickcal.py` (the sphere on / off route to the rule) is kept but did not work for that reason.
- **Hand poses (step 2e) are not in rebuild 2 at all**: nothing gives a held hand its finger pose on a spot, puppet or
  real controller; `fingers.cpp` only keeps an EMPTY hand's fingers still. So the Hand poses tab first needs the hand
  poses themselves in the mod (b178 had them through Hand Poser's script): a design (where the poses live, how the joint
  writer applies them, which spots) before any tab. `MODEL: FABLE` for that design.
- Holsters and timings (step 4) have nothing in rebuild 2 to drive yet (the holsters come back with the ammo pouch);
  Collision (step 3) starts with the hand wall on a puppet hand, already a `MODEL: FABLE` row.

## Not established

- Picking by a real click, the Grip zones tab and SAVE / LOAD SETUP: untried by Tefa.
- Whether a zone tuned on the puppet hand is the same when worn (the plan's "worn check").

## Later: the robot still and closer; rubber arms back (b210)

- Tefa, trying it: *"right now the gun is held pointing down and the hands are shaking from side to side, i need them to be
  still and just point normally"*, then *"needs to hold the weapon closer to the player, not completely stretched out right
  hand ... hands have to stretch as far as a player can push their controllers ahead of them ... hands were stretching in
  the build before we started rebuilding this mod from scratch"*.
- `tools/sim/puppet.py`: `wobble=0` takes the robot's 2 mm shake away (the hands stayed the player's with it off); the
  monitor pose `right=0.08,1.42,-0.27,21,69` with the head level holds the LEMI close, lower right, its aim near the
  window's middle (kept in puppet_cmd.json).
- **b210, `armstretch.cpp`**: b178's rubber arms (2026-11-08) ported, for BOTH arms: when a hand's target (the one a part
  asked this frame, else the IK's own) is further from the shoulder than the arm is long, the joints from the elbow to the
  hand move out along their bones by the same factor (up to x1.8), eased in and out; not in cutscenes, the game's own arms
  or a sleeping controller; a target over 3 arm lengths away is ignored (at a save's load the target was 29 m away for a
  frame). The joint writer has a place-only ask for it (the joints' turns stay whoever's). `[verified-live 2026-12-06,
  simulator, n=1]`: the gun pushed 62 cm out, the left hand held on the slide's left side: left arm x1.36, right x1.24,
  both hands on the gun in the picture. Not worn.

## Later still: the window downward, the finish mark (b211), saves per gun

- **The window** (Tefa: "i want the EVP controls to always be visible and the others ... to extend out downwards"; "or
  introduce sliders at the bottom and right hand side, like normal windows do"): the status, the fly strip, the tab row
  and the timeline stay on top; the open tab's page hangs below and the window's height follows it to the screen's
  bottom; smaller than its content it scrolls. The Grip zones tab is a dropdown list: open a zone, its four sliders with
  - / + and values drop down under it. `[verified-live 2026-12-06, a picture of the window; the shrink by code]`
- **The finish mark, b211** (Tefa: "after that 40% mark the game takes over and the mag gets pushed in all the way
  automatically"; his answers: let go before it = it drops; the hand held on the magazine, also when LG is let go during
  the game's push, then it "moves swiftly but smoothly to the real controller position"; "yes for all movable parts"):
  the app's FINISH FROM HERE puts "finish" on the move in tracks.json (a red flag over the slider). In play
  (`reload.cpp`), with a finish mark a magazine at the well rides its tuned path as far as the CONTROLLER has travelled
  since it reached the well (the drawn hand is held on it, so the drawn hand cannot be the measure: found and fixed in the
  first runs), past the mark the game takes it home along the rest of the path (about a third of a second), then the hand
  glides back to the controller in 0.25 s. Without a mark: the quick way in as before. `[verified-live 2026-12-06,
  simulator, guideproof.py, n=2 runs]`: in the hand -> on its path -> finished by the game -> seated; let go before the
  mark -> falling. The racking slide is not in rebuild 2 yet: it gets the same mark when it is built. `reload.cpp` is
  794 lines (the build's limit is 800): the next change to it splits it first.
- **Saves per gun** (Tefa: "every gun gets a separate save file ... it only affects Lemi and doesn't load in any other
  weapons tuning"): a save holds the gun in hand's part of tracks.json, zones.json and gripdata.txt only, in
  Documents\Enhanced VR Presence\setups\<gun> (<number>)\; a load changes only that gun (what it had kept in its
  before-load folder); every change made in the app writes that gun's autosave.evpsetup a moment later. Tefa's two saves
  of the morning (one file for everything) were turned into LEMI-only saves; the originals are in "old saves for
  everything". 51 self-test checks. `[verified-numerically 2026-12-06]`
- **The robot's hands follow the simulator's head** (Tefa: "when i move around in the game, like walk around and just look
  around with mouse, the robot right hand ... stretches out again"). Measured (`tools/sim/reachcheck.py`): his keys and
  mouse in the simulator's window had moved the SIMULATOR'S head 2.7 m in the room; the body follows the head, the robot's
  controllers stayed where they were in the room, and the new rubber arms (b210) stretched to x1.8 to reach them. Not a
  fault of the mod. `puppet.py`: the hands' places are now against a head at the room's middle and walk and turn with the
  head (yaw only), except while the app's fly camera is on (then they keep where they were); `follow=0` = the old way.
  After: the right hand 0.39 m from the neck with the head moved 1.5 m and turned 60 degrees, no stretch line in the log.
  `[verified-live 2026-12-06, simulator, n=1]`
- **Playing with FLY off** (Tefa: "when fly is off, i can just move Ethan, like playing the flat game ... use WASD keys and
  mouse normally"): the app (`Play.cs`), while FLY is off and the game (or the simulator's preview) is the window in front,
  turns W A S D into the robot's left stick (measured: one second of it walks Ethan 1.4 m) and mouse moves into the
  simulator's head turning (yaw and pitch; the body and the robot's hands follow the head); those keys and moves are kept
  from the game and the simulator. Alt+Tab gives the mouse back. Tefa tried it: "works perfectly" `[reported by Tefa 2026-12-06, n=1]`.
- **Hotkeys** (Tefa: "f - fly on/off ... number hotkeys from 1 to 0 ... put 1 on the Lemi to be slide left side and 1 on
  shotgun to be shell insert well ... i really don't need any in game gameplay input other than WASD movement and mouse
  look"): F toggles FLY `[verified-live 2026-12-06, posted keys]`; the numbers are per gun (Documents\Enhanced VR
  Presence\hotkeys.json), Ctrl + a number on the open zone sets it, the number alone opens it; with the game in front F
  and the numbers go to the app, never the game.
- **Asked, not built: FIRE on the timeline** (Tefa: "a FIRE animation button and slider for the shooting animation with all
  guns, from the start of trigger pull to the end of the muzzle flash dissapearing - and the slide movement in between
  where it applies, same for recoil kick, to make sure that hands ride the gun all the way through the recoil
  animation"). This is the Timings tab: the game's own firing clip (and the muzzle flash, and the kick) frozen and stepped.
  b178 froze and stepped clips through Animation & Timing's script; rebuild 2 has nothing of it yet. Board row RE8-110.
- **Tefa's answers, late afternoon** `[reported by Tefa 2026-12-06, n=1 each]`: per-gun SAVE ("yes"), a load of a LEMI
  save taking the frame-20 key away again ("yep"), a double click opening a save in the open app, one copy only; F from
  the game: FLY on and the mouse only moves the pointer (after the take-front fix); Ctrl + 1 on a zone and 1 opening it
  ("works!" both); Z / X in FLY ("works"), Q / E on the ticked frame slider and zone sliders ("yes", "works"), 20 steps
  a second "feels good". FIRE on the timeline (RE8-110): "Fable, i'm in no hurry". His two morning saves deleted on his
  word (the originals stay in "old saves for everything").
- Added in between: Z / X fly lower / higher, Q / E step every ticked slider (the frame slider and the zone sliders have
  tick boxes), held = repeated at once; the app's own icon and a Desktop shortcut; the two one-click starts with icons.
- **Evening fixes**: the keys-and-mouse watcher moved to a thread of its own (`Input.cs`, replacing MouseFly.cs and
  Play.cs; it had first hung on a window event and most likely never started: F with the help box, the game reading
  the mouse, dead fly buttons); the help box click-through and following the pointer every frame; the left-click picking
  taken off on Tefa's word ("it's making things worse ... changes things when i don't want them to"; `Pick.cs` kept, not
  wired). FLY mouse: left = ahead / back and left / right (level), middle = the picture slides left / right and up / down,
  right = turn. Tefa: the mouse buttons "all good!", the help box smooth and F with it "yes", the keys and how to set them
  in HELP & INFO "works" `[reported by Tefa 2026-12-06, n=1 each]`.
- **Colour themes and the flag**: the THEME button (Terminal green, Fallout amber, Nord, Dracula, Gruvbox, Catppuccin, Village,
  from well-known dark palettes; Solarized left out for its contrast), REMOVE FLAG (was NO FINISH), the flag clickable like
  the key marks. Tefa: "very cool choices"; the flag jump and REMOVE FLAG, and the themes: "work" `[reported by Tefa
  2026-12-06, n=1]`. The robot ran the finish mark on Tefa's own path (keys 0 14 20 24 30 60, mark 22): PASS.
- **Last round of the day**: Esc frees the mouse while playing, and playing takes the mouse only over the game's picture
  (the game's title bar drags the window: "works!"); the zone rows: the hand onto magazine, slides and the well, the
  sliders' way round on the well (the docked parts follow their kept hold, not the zone), "yes" each; the zone lag cut by
  reading zones.json and tracks.json every 0.05 s (b213: "very good"); undo, redo and reset at the end of each row (↶ ↷ ⟲),
  one step a click, that row only ("works", and HELP & INFO says what they are: "yes"); the simulator's window may be
  minimised (the game ran at the same rate). The window's scrollbars and growing downward: "yep", "yes".
  `[reported by Tefa 2026-12-06, n=1 each]`
- **Left**: the zone spheres (FAULTS, `MODEL: FABLE`); FIRE on the timeline (RE8-110, Fable); hand poses (2e, Fable design);
  headset tests: the finish mark's feel (RE8-105), rubber arms (RE8-109), and b205's list (RE8-106).
