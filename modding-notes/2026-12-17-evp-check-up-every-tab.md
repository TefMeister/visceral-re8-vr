# 2026-12-17: Enhanced VR Presence check-up, every tab, on the simulator (b249 -> b251), and the gun picker (RE8-174)

/lm by hand-on, Build PC, Opus. Tefa asked (in the Condemned 2 window): *"is evp now fully functional as far as you can
tell, to do all the resident evil posing, collision and timings, rotate my hands freely and so on?"* ... *"for resident
evil 8 alone for now"*. Mid-session: *"let's focus on actually finishing the whole app, please let me know when you need
Fable"*, then *"ok a huge ask, you can summon weapons in these games, but can this be baked in to the evp app for re8, so
under weapons tab i can choose what weapon to have in my hand?"* (RE8-174).

Run: Village on the OpenXR Simulator, VR Bench on, robot hands (`puppet.py run`, `puppet.py hold village`), save "Village -
Church" (Load Game slot 1, the LEMI in hand, typewriter house) loaded by `robot_boot_slot.sh 1`. The app's buttons pressed
by posted messages (`evpdrive.py`), its wordless sliders by a posted click at a share of their width; the mod's answers read
from `evp_state.json`, `wall.txt`, `reload.txt`, `body.json`, `aim_live.json`, `tracks.json` and the REFramework log. The
player's health had no log line: `routes/resident-evil-village/player.json` written (the "in play" line only); the run
stayed in the typewriter house (no enemies).

## The table (b249, then b251 for the fixes) [verified-live 2026-12-17, simulator, n=1 each unless said]

| Tab | Works? | Proven by | What was seen |
| --- | --- | --- | --- |
| Game | works (one fault, fixed) | robot | 12 bridge values in 4 groups; a set reaches wall.txt and the log. FAULT: a `[switch]` stored as a float went 0 -> 0.1 on +, read as off (fixed in the app: a switch is 0 / 1, a ranged value stays in its range; b251-era app, proven: + -> 1, - -> 0) |
| Freeze | works | robot | after the 3 s count, the right hand stayed put while the controller moved 12 cm; LET GO: back on the controller at once |
| Grip zones | works | robot; Tefa "1 works!" (RE8-139) | HAND ON on the magazine: dock 4, spot "magazine", the blue zone ball shows; the hand sits beside the grip, not visibly on the magazine (a look for Tefa) |
| Moves (magazine insert) | works | robot; Tefa 2a/2b "it's all good!" | 20 steps: magazine and hand move along; a band slider on key 20 moved both 10 cm and wrote the key; UNDO put tracks.json back exactly |
| Hand band: tilt / turn / roll | works | robot only (RE8-154 untried by Tefa) | each of the three sliders turns the held hand (its rotation changes, place unchanged); ⟲ puts it back exactly |
| Hand poses | works (one fault, fixed) | robot; Tefa "much snappier" (RE8-126) | 45 sliders (5 fingers x 3 joints x rotate / separate / curl); index knuckle curl -32 -> -142 deg in the game. FAULT: a slider moved on a key frame with no pose file, then UNDO, left a file holding the blend (pins that frame). Fixed: undone back to the loaded state, the file goes to `removed` (proven) |
| Weapon (aim) | works | robot; Tefa (RE8-127, RE8-149) | 2 deg up turned the gun; RESET ALL back exactly |
| Holsters | the pouch works; weapon holsters NOT BUILT | robot; Tefa (RE8-128) | 1 cm forward reached reload.txt; the app says "1 body spot" (RE8-160 still to build) |
| Body | works | robot only (RE8-112 untried worn) | forearm +2 % logged by the mod; the hands stay on the controllers (the arm solve) |
| Collision | hand wall works; finger shapes NOT BUILT | robot; finger bend worn by Tefa ("no twitching") | SHOW THE SHAPES draws the hand ball (grey sphere); no finger shapes or finger sliders (RE8-164 stage 2) |
| Timings: FIRE | works | robot; Tefa (RE8-129, kick panel) | held at frame 0, body layers caught |
| Timings: PLAY SLOW | works now (one fault, fixed) | robot; F-443 untried by Tefa | 16 %: 42 frames in 4.2 s; 5 %: 13.4 s; the kick ends with the clip. FAULT: the shot's frame flickered 2 / 14 / 2 / 20 (overwritten every tick by the app's slider frame) and the kick read frame 2 (its peak) on those ticks: a likely cause of Tefa's "jitter at the start" (RE8-162). Fixed b250, proven: 3 -> 8 -> 10.7 -> ... -> 40.7, no step back |

Still odd, not fixed: at 16 % the mod's read-back of the scene time scale says 2.00 (at 5 %: 0.05 as wanted); the clip
measurably runs at 16 %, so it is the reading, not the slowing [measured, n=2 at 16 %].

## Fixes this session

- App (enhanced-vr-presence): the Game tab's switch / range (TabGame.cs); F-440 GAME MENUS keeps the flying view (MainWindow.cs,
  Shell.cs; proven: cam_w unchanged 4.5 s with fly ON, MOVE AROUND still brings it home); the well row makes no hold key
  (HandBand.cs; proven: no `hold-well`, the band says nothing to move); the pose undo (TabPoses.cs).
- Mod: b250 PLAY SLOW's frame from the clip only (fireclip.cpp); b251 F-373 the bridge keeps numbers as the file had them
  (gamevalues.cpp; proven: wall.txt stays `1 6.0 6.5 7.0 0` with LF after sets through the Game tab).
- partapp.py presses the band's six sliders (was pressing words removed in 498645c).
- Skip list: fingertrace.csv, aim_live.json (both written while the game runs).
- F-358 (the app takes the front while flying) left on hold: removing it risks Tefa's 2026-12-06 mouse complaint.

## Left to build to finish the app (the reader's list, checked against the code)

Waiting on Tefa's four design questions (note 2026-12-16b): C (RE8-151/152 MAGAZINE IN HAND / SPARE in the band), D (RE8-150
the spot list with SHOW / GO), E (RE8-153 HAND APPROACH). A build plan for all three is ready (assumes yes to the note's own
proposals). Then: RE8-164 stage 2 (finger shapes + sliders on Collision), RE8-160 weapon holsters, RE8-166 the camera row,
RE8-174 the gun picker (this session). FABLE: RE8-170 fingers spreading sideways, RE8-164 stage 4 (the push between body and
gun tubes); RE8-164 stage 5 (the world) is big.

## Later the same evening: the gun picker, the weapon holsters (b252-b257)

- **RE8-174, GUN IN HAND (b252 + the app's Weapon tab)** [verified-live 2026-12-17, simulator, n=3 guns]: twelve buttons; the
  command `gun:<item id>`; gunpick.cpp puts the gun in the case if missing (createItemCore + addItem) and asks the weapon
  change for it (set_RequestedItem + equipWeapon with the item core): M1911, W870 and LEMI in hand in about 1.5 s each.
  Given guns come with 0 rounds (AMMO fills them).
- **RE8-160 step A, the four weapon holster spots (b253)** [verified-live, simulator]: right / left shoulder, right / left
  hip at b178's numbers as `holster.<spot>_*` bridge values (holsters.txt, on the skip list); the Holsters tab lists them
  beside the pouch with no app change; right hand in / out registers; the open row's yellow ball shows at the hip.
- **RE8-160 step B, RG in a spot draws its quick-slot gun (b254-b257): NOT WORKING** [measured]: the RG press in a spot
  reaches the request gate every time. `app.QuickSlotName`'s Up / Down / Right / Left read as addresses 32 bytes apart
  (875256512 ... / -1003791616 ..., not literal fields, no small number one pointer in), and `getItemFromQuickSlot(n,
  false)` FAILED (not "empty": the call itself) for every n in 0..7: its first argument is not a plain number. Next: read
  its signature and the slot type live (`engine-mcp.py game re` puts the REFramework connector's game half in; not in
  rebuild 2 yet), or Andyalpa's `getQuickSlotItem` / `itemSlotNo2QuickSlotNo` route (re8_vr_holster.lua lines 2490-2590).
  Step B only logs; nothing else changed. Step C (putting away) is Fable work (b178 used Andyalpa's stow-to-bare-hands).

## Tefa's answers to the hand-tuning questions (2026-12-17, late), verbatim

*"7 yes 8 yes 9 glide 10 no 11 yes, i need everything to be a zone that saves the pose, so hand in no activation zone is also a
tunable zone 12 no, just one pose per just a free hand is enough 13 that makes sense. is there a way for me to actually see the
collision area, like a colour that sits on top of the skin and clothing, and guns, like grip zone spheres, but like an area that i
can precicely place on hands and weapons, and maybe also the game world's walls and objects, to make the collision really
precise?"*

- 7 (the band's six sliders, two rows of three): yes, keep.
- 8 (the hand across a zone: frame 0 at the edge, the last frame in the middle): yes.
- 9 (LG takes hold): GLIDE in, about a tenth of a second, not snap (a small mod change, RE8-153's step E).
- 10 (magazine in hand and spare tuned per gun with COPY TO EVERY GUN): NO. Not yet clear which part: one setting for every
  gun, or per gun without the copy button. ASKED AGAIN before step C is built.
- 11 (a spot click shows its fingers): yes, and EVERY place the hand can be is a zone that saves its pose: a hand in no
  activation zone (the free hand) is a tunable zone too.
- 12 (extra poses for a free hand and empty hands): no extra: ONE pose for the free hand is enough.
- 13 (proximity): "that makes sense" to two offered meanings (the gap a bent finger keeps, 2 mm, or how far the hands
  start being checked, 60 cm): ASKED AGAIN.
- New idea RE8-178 (see the collision): coloured see-through shapes over hands, fingers, clothing and guns, each placed
  precisely like a grip zone sphere, and the game world's walls and objects shown too.
- Asked again, answered (verbatim): *"3 no to copy to every gun option, i just do the guns separately and if i need to copy a
  similar thing, i'll screenshot the other guns sliders. 4 the area where the "touch" actually happens. so i could mark the area
  that collides and also set the proximity of the area, the one that is 2mm right now, some areas might need more and some less
  of a gap. proximity where things start being checked, i think it needs to be increased to 1m, becuase it might happen that a
  stretched hand out in front needs to collide with the tip of the weapon"*
  - 10: magazine in hand and spare tuned PER GUN, NO copy button.
  - 13: each collision area (shape) is marked and placed by Tefa AND has its OWN gap ("air", 2 mm now; more on some, less on
    others): a per-shape gap slider, not one number. And the check reach (REACH_M, 0.60 m) goes up to 1.0 m (a hand stretched
    out in front must still meet the gun's muzzle). Both fold into RE8-178 / RE8-164 stage 2.
