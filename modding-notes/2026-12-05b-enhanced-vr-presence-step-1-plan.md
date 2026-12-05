# 2026-12-05b: Enhanced VR Presence, step 1 (the proof): the plan

Board row RE8-107. Design: `2026-12-05-enhanced-vr-presence-design.md` (approved by Tefa in talk, 2026-12-05).
Written on Fable before anything was built. What came of each step is in the results note of the same day
(`2026-12-05c-...`).

## What step 1 has to show

1. A camera that flies around on the monitor while the hands and the gun stay exactly where they are.
2. A hand that is placed by a move's pose instead of a controller, and that the rest of the mod cannot tell from a real hand.
3. One move on a slider, the LEMI's magazine insert, from a bare desktop window.

## The steps, in order

**A. The fly camera, the cheap way first (no mod change).**
1. Start Village in VR mode on the OpenXR Simulator, robot hands holding the LEMI still.
2. Fly the simulator's head 50 cm to the side and back, and up, and read where the hands, the gun and Ethan's body are
   before and after (a new small state file the mod writes four times a second: the two hands, the gun, the body, in
   the game world).
3. Expected: the hands stay (they live in the room), the body follows (the room-scale step, the body's lean and
   crouch toward the head, the body's turn). If so:

**B. The mod switch "the head does not move the body".** On only while the app says so. While it is on: no room step,
no slide, and the body's lean, crouch and turn are fed the head as it was when the switch went on. Then the test of the
pass line: the camera circles the still left hand on the gun at 20 cm, twelve stops, and at each stop the hand and the
gun are read: target 0.0 cm moved.

**C. Only if B fails: our own camera override in the mod.** Not built unless needed.

**D. Puppet mode in the mod** (a new part, `puppet`, with its own switch in off.txt):
- The app says so through a file it rewrites twice a second (`evp.json`); when the file is older than 2 seconds the
  mod lets go by itself (the app closed or crashed: the hand is the controller's again).
- While on, the LEFT hand comes from the move's pose at the slider's place. It enters at ONE place: a small "where is
  the left hand" part that the grip zones, the dock, the magazine code and the pouch all ask, instead of each reading
  the controller itself. With puppet off that part hands back the controller, as today.
- The left grip button comes from the app too while puppet is on (held / not held).

**E. The move "Magazine insert" for the LEMI** (a track, 60 even steps):
- first frame: the magazine at the mouth of the well (straight below its seat along the well, one magazine length);
  last frame: seated. The hand rides along, holding the magazine by the hold it already has.
- the track file sits beside zones.json (`tracks.json`, per gun), written by the app, read by the mod.
- pressing the move's button puts the magazine into the puppet hand (the same state lines as a real pull-out);
  LET GO seats it again and gives the hand back.

**F. The bare window** (C#, the family's look, nothing moving in it): game on the left of the wide screen, the app on
the right. Buttons: PUPPET on / off, "Magazine insert", FIRST, LAST, step back, step on, the slider (0 to 60), LET GO.
A fly pad: hold the mouse on it and drag to look, W A S D and Q E to move, a slow key, "Look at the gun", "Circle the
hand". The pad lives in the app for step 1, so no key ever reaches the game.

**G. The proof that puppet = real.** One pose, twice:
1. the robot's left hand goes into the magazine's zone and presses LG; the log's zone and dock lines and the zone
   distances are kept, and the hand's pose on the gun is written down by the mod;
2. the robot's left hand is parked far away, puppet mode puts the hand on that same pose and holds LG;
3. pass: the same dock line ("LG took the mag of the LEMI"), the same zone, the zone distances within 0.2 cm.

**H. Save.** Build number b206, the note of what happened, the board row, the files in the builds store.

## Asked before it is done

- The app's own private repo on GitHub (name and yes from Tefa). Until then its source lives in this repo's
  `dev-archive/enhanced-vr-presence/`.

## Not touched

- The five poser apps and Window View. The app only reads their kit files (the look, the JSON reader) as copies.
