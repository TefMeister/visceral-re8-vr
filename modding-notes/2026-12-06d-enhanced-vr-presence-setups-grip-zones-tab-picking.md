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
