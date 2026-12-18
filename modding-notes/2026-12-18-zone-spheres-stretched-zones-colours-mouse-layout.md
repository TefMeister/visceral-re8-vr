# 2026-12-18 (past 02:00): zone spheres built: as many as needed, stretched activation zones, colours, one mouse layout (b266)

/lm, Opus, simulator, the robot's hands at the Church save (LEMI). Tefa asked for this round after the Silent Hill 2 window
finished (*"can you please build all that, when the other session working on SH2 has finished"*). Their four asks of the
night, in their words, are in note 2026-12-17b (last section). The name is **zone spheres**, "zones" for short.

## What was built

| ID | What | Where |
| --- | --- | --- |
| RE8-179 | ZONE SPHERES ADDED ON THE HANDS. `handzones.json` (the app writes it): each one rides one of the 17 hand shapes (a finger bone, the palm, the forearm), placed in that bone's first joint's own axes, with a size, a length along the bone (0 = a ball) and an optional own colour. Each is a SHAPE OF ITS ARM: the other hand's fingers are measured against it as against the 17 (`fingermath.h` `Arm::extra`, `shapes_of`, `shape_at`); an arm's own fingers never are, so they may overlap inside one hand. Up to 128 a hand. Drawn over everything; the picked one WHITE. The pool's slot list now grows past the fixed 80 the first time a slot is asked for (`pool.h` `EXTRA_FIRST` 80, `BALLS_MAX` 336). | native `fingerwall.cpp`, `fingermath.h`, `pool.*`; app `HandZones.cs` (Collision tab panel: ADD ON LEFT / RIGHT HAND, ◀ ▶, REMOVE, NONE PICKED, SHOW THEM, the bone it rides, OWN / GROUP COLOUR, sliders size, length, bone x / y / z) |
| RE8-180 | STRETCHED ACTIVATION ZONES. `zones.json` takes `"len"` (metres) and `"axis"` (`"z"` along the barrel, the default, `"y"` up-down, `"x"` left-right). The zone is then a tube with round ends: the hand is inside within its size of the line, and the nearest-centre rule measures to the line. Drawn with `pool::tube`. The well and the holster spots are still balls. | native `leftgrip.cpp`; app `Zones.cs`, `TabZones.cs` (a fifth row LENGTH with its own undo / redo / reset, ALONG THE BARREL / UP / DOWN / LEFT / RIGHT) |
| RE8-181 | COLOURS. `colours.txt` (one `r g b` line a group, 0..1, `#` notes allowed), read again within half a second; every zone sphere of a group repaints. App: GROUP COLOURS row (8 buttons, Windows' colour picker) on Collision, COLOUR on an open zone (its group), OWN COLOUR on a picked added zone sphere. | native `pool.cpp` (`read_colours`, `ball_rgb`); app `Colours.cs` |
| RE8-182 | ONE MOUSE LAYOUT. On the game's picture, always: MIDDLE button = turn the camera, the wheel = zoom, W A S D Z X fly. LEFT button = across and in depth (level), RIGHT button = up / down / left / right (no depth), on THE LIT THING: the hand (LEFT / RIGHT HAND), the open zone (Grip zones tab), the picked zone sphere (Collision tab); with FLY AROUND lit, the camera. Alt + middle turns the hand. Picking a hand, zone or zone sphere switches flying on (so the mouse is the app's). A drag is turned from the camera's view into the zone's / bone's own axes with the game's own turns (`cam_w`, `gun_w`, the picked zone sphere's joint) and written 20 times a second. | app `Input.cs`, `MouseTarget.cs`, `MainWindow.cs` |
| also | The see-through twin's inside-out turn now applies to the twins' own 8 slots only. Before, every slot from 24 on (the holster spots, the finger shapes) was drawn inside out. The Collision tab's "hand ball" / "forearm balls" are now "hand sphere" / "forearm spheres" (bridge names unchanged, kept values stay). | `pool.cpp`, `gamevalues.cpp` |

Builds: the native build's scans are clean; math, wall, finger and ease tests pass (fingertest: 5 new checks on added shapes). The app's self-test has 142 checks, PASS (14 new: length, axis, colours, added zone spheres, the drag maths).

## Proofs [verified-live 2026-12-18, simulator, robot, n=1 each]

| What | Result |
| --- | --- |
| Three zone spheres by file (right palm 5 cm, right index 3 cm stretched and green, left forearm) | read ("3 added zone spheres"), made in slots 80, 208, 209, placed; the state file said `n 3, sel_ok`; picture `pictures-2026-12-18/re8-179-zone-spheres-on-the-hands.jpg` (green on the finger, the picked one white) |
| The other hand measures them | the left fingers' nearest shape became 17 (the right palm's added sphere), the right fingers' 17 (the left forearm's) |
| The drag's maths, live: the world move a 100-pixel drag asks for, turned into the bone's axes and written | LEFT right: wanted (10.0, 0, 49.0) mm, moved (10.0, 0.0, 49.0); LEFT up (ahead): off by 0.1 mm; RIGHT up: (0, 50, 0) wanted, off by 0.1 mm. A 15 cm "left" drag moved it left in the picture (`re8-182-drag-moved-left-15cm.jpg`) |
| The slide zone stretched 12 cm along the barrel | one long tube on the gun (`re8-180-stretched-slide-zone.jpg`); the hand's distance measured to the line: 1 m along the barrel 84.8 -> 84.0 cm, along left-right 46.0 cm, up-down 76.6 cm (the hand hangs beside the gun) |
| `colours.txt`: the slide group purple | repainted within half a second, read back the same (`re8-181-slide-group-purple.jpg`) |
| 200 added zone spheres (100 a hand) | frame p50 14.1 ms, GPU p50 10.4 ms; with 4: 15.1 / 11.1. No cost seen (inside the noise). They are made one step at a time (~0.3 s each), so 200 take about a minute to appear (`re8-179-200-zone-spheres.jpg`) |
| The app by posted clicks | Collision: the panel builds (`evp-collision-zone-spheres-panel.png`); ADD ON LEFT HAND wrote the 4th, picked; ▶ picked the 1st and switched flying ON. Grip zones: the LENGTH row, ALONG, COLOUR (`evp-zones-length-along-colour.png`); + five times wrote `len 0.005`, ALONG wrote `axis y`; the top row lights FLY AROUND with nothing picked |

## NOT established

- **The real mouse was never used** (the rule: app tests never touch the real mouse). The hooks' new button roles (middle turns, left / right move) and Alt + middle turning the hand are NOT driven; the maths under them is proven live and by the self-test.
- Anything worn. The look of 128 zone spheres on one hand in the headset. A finger actually BENDING against an added zone sphere (only the measuring was seen).
- The stretched zone taking hold with LG (only the distance was seen), and the HAND APPROACH on a stretched zone (it still walks edge to middle of the ball).
- The holster spots and finger shapes now drawn the right way out (the inside-out fix): not looked at.
- The relabelled Collision rows (b266 was installed after the game closed).

Left as found: your `zones.json` back from its copy (same hash), no `handzones.json` and no `colours.txt` in the game folder (the test files kept aside), b266 installed and stamped, game, app, robot hands and VR Bench closed.
