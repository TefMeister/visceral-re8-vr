# 2026-12-13 evening (into 12-14): the test round, Enhanced VR Presence grown from Tefa's answers (b228, b229)

Build PC, `/ms` claim, Opus. Tefa at the monitor, Village on the OpenXR Simulator with the robot's hands, the "Village EVP
test" icon. Test 1 of the Desktop list (RE8-126 Hand poses) was worked through; everything below came from his answers.
`n` counts Tefa's own tries.

## The start (evp_start.bat, robot_boot_slot.sh `you`)

- Tefa: *"for the evp test let me drive all the menus into gameplay. keyboard still is not responding, took me like 10 presses
  of enter"*; *"the only thing i really do need is the weapon held out in front of me and not completely stretched out and that
  is all, everything else i want to control myself"*. The robot no longer drives the menus (F-356 fix written); its hands
  start only once the mod logs a gun in hand; the app is his to open. `[verified-live 2026-12-13, Tefa, n=2]` ("1 yes").
- F-433: while puppet.py runs, the keyboard barely answers in the game's menus. GAME MENUS (RE8-145) is the way round it.

## The app (enhanced-vr-presence), what Tefa asked and what was built

| ID | What | Tefa's words |
|---|---|---|
| RE8-126 | Hand poses tab to his drawing (DESIGN 1.png): KNUCKLE / MIDDLE / TIP x ROTATE / SEPARATE / CURL (X twists, Y sideways, Z bends: note 2026-11-08), right hand's rotate and curl mirrored, THIS GUN only (EVERY GUN, FROM THE GAME, REMOVE THIS POSE, file and info lines gone), UNDO / REDO only over the last slider touched | CLOSED: *"hand poses looks good and is easier to navigate, and it is much snappier! ... 4 works!"* |
| F-434 | a zone row jumped to the Hand poses tab (old tab number in Selection.cs) | *"Grip zones stays as grip zones"* |
| (mod) | handpose.cpp: a pose file looked at 20x a second (was 5x), a retune of the same pose shown at once (no ease) | *"much snappier"* |
| RE8-137 / RE8-142 | LEFT HAND, RIGHT HAND: the mouse moves the robot's hand (puppet_cmd.json), the camera stays where it is; FLY AROUND, LEFT HAND, RIGHT HAND, MOVE AROUND as lit buttons; MOVE AROUND is the only way back into Ethan's head | *"2 yep"*, *"3 looks good"* |
| RE8-139 | Grip zones: opening a row lights the sphere only; HAND ON / HAND FREE / CLOSE | *"1 works!"* |
| RE8-141 | the robot's buttons on Hand poses: LG / LT / RG / RT HELD, B / LT / RT PRESS | *"2 looks good!"* |
| RE8-143 | AMMO: the robot's left hand to the pouch (reload.txt's numbers), LG, back in front | first try empty; after b229 *"4 worked now!"* |
| RE8-144 | (mod, reload.cpp, b229) the hand coming INTO the pouch with LG already held, nothing gripped, takes ammo; the pouch logs in / out, near misses, what blocked a press | *"5 works!"* |
| RE8-145 | GAME MENUS: the robot lets go of everything and puppet.py stops (the simulator's own input again), Playing off; any robot button starts puppet.py again | built 2026-12-14 00:3x, not tried |
| RE8-136 | the zone spheres see-through while the left hand is inside one, plus an opacity slider | NOT BUILT: needs the ball material's variables read live |
| RE8-140 | every moving part gets a move, poses keyed along it (below) | design for a Fable session |

The "any gun @ magazine" pose Tefa made by accident is in hand_poser/guns/removed (his "11 ... can be discarded").
The simulator is back on Quest 3 Balanced, 1440 x 1584 per eye (it had been left at 3840 x 3552 from his Dream Air test).

## RE8-140: what Tefa wants (his words) and the design points agreed

*"what i want is to be able to play every moving part of the weapon one frame at the time, with the hand on this part and each
frame for me to be able to fine tune the hand pose, so for example, racking the slider, right now there is only one way the
hand would sit on the slider for the whole pull from top to bottom, but what i want to be able to do is change how the hand is
positioned throughout the pull, giving it a much more natural feel and look."* His yes ("9 ok, after this session of tests")
to: every moving part (magazine, slide, pump, bolt, ...) gets a move; frame 0 = the part at rest, the last = fully pulled /
fully in; HAND ON puts the hand on the part and the big slider plays the move frame by frame with the hand riding; at any frame
the hand's place on the part and its finger pose are tuned and become a key; keys blend. Agreed point: the keys are on HOW FAR
THE PART IS PULLED, not on time, so the same keys serve the slider and real racking. The Moves band's title follows the open
Grip zones row (Slide rack / Pump action / Bolt rack by the gun's kind; *"8 for all moving parts 4 and 5 yes"*).
Not established: whether each gun's pump / bolt can be driven by the mod from a slider (the LEMI's slide can).
