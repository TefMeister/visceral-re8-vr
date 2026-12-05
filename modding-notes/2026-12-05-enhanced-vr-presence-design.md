# 2026-12-05: Enhanced VR Presence: the design (one desktop app for the fine work, with Player Collision inside)

Status: **design, approved in talk by Tefa 2026-12-05; nothing built.** Written on Fable. No game was run for this note.

## Why (Tefa's words, 2026-12-05)

- The next thing after the hand wall: *"gun ammo to collide with the gun itself, so a pistol mag cannot go through the
  gun"*, done together: *"this sort of stuff does work best if we work together on the fine details"*.
- *"an app like grip zones and other window view family apps - called... Player Collision"*.
- *"using my motion controllers in VR is cool but very cumbersome, i need to be able to fly around the game world and
  look closely at things and animations in fine detail on the monitor, and i just can't do it well in vr"*.
- *"button press puts the player hands on the very first frame of the animation - for example the very bottom of the mag
  insert where every next frame pushes it further into the chamber. and the slider ends with the animation's last frame
  and i can move through the animation frame by frame or by moving the slider - so combining the Grip zones, hand poser
  all the zones that are listed there, animation and timing and hand freeze. can you take all these standalone apps and
  make a monster app out of those, designed to be used on the desktop."*
- On the five separate apps: they stay, *"to make sure that all the zones and grips and all that actually works in vr
  first, get the rough tuning done, and then the desktop app to do the fine detail work that is just not really doable
  in VR, having all the buttons that take hands automatically to the first frame of an animation like mag insert or
  slide rack from right side"*.
- The name: **Enhanced VR Presence** (Tefa). Player Collision is one part inside it.

## Goals

1. One desktop app, mouse and keyboard, no headset worn and no controllers held, for the FINE tuning of everything the
   poser family tunes: hand poses, grip zones, holster zones, clips and timings, and (new) collision shapes.
2. A **fly camera** on the monitor: fly around the running game, close up on hands and gun, slow, pause, one frame at a time.
3. **Moves with a slider**: a button per move ("magazine insert", "slide rack from the right side" ...) puts the hands on
   the move's first frame; the slider's far end is its last frame; step by frame or drag.
4. **Player Collision**: invisible shapes on the gun and the magazine (and, later, the body shapes of the hand wall),
   drawn as see-through outlines, picked and tuned by mouse, so a magazine cannot pass through the gun, and goes into
   the well through a mouth that guides it.

## Non-goals

- Not a replacement of Hand Poser, Gun Poser, Grip Zones, Holster Zones, Animation & Timing, Hand Freeze or Window View:
  those stay, unchanged, for rough tuning in the headset.
- Not a second set of files: the app reads and writes the SAME files as the five (zones.json, the pose files,
  `.edit.json`, timings.json, ...). One source of truth; a value changed in either place is the value.
- No free dragging of hands by mouse in the first steps (Tefa's "c"): hands are placed by moves and spots first.
- What a collision DOES when shapes touch (the push, the slide along a surface, the buzz) is not designed here; the hand
  wall's eased push is its own Fable design. This design delivers the shapes, the tools to see and tune them, and the
  numbers the push needs (which shapes touch, how deep, on which frame).

## Anti-goals (a failure even if it "works")

- Anything that needs the motion controllers or the headset for fine work.
- Animations or scan lines in the window (it may be shown through Window View some day; see the family rules).
- Shapes that lag the gun or the hand by a frame (Tefa's condition from the hand-wall idea: they ride exactly, every frame).
- A value tuned at the monitor that is different when worn. Every part has a "worn check" row on the board.

## Constraints and what exists

- The five apps are all C# desktop programs of the same family look (about 18,000 lines together), each talking to the
  game through small files in the mod's data folder that the mod re-reads within a fraction of a second. The new app
  uses the same route; no new connection type.
- Animation & Timing already freezes, steps and slows the game's own clips and holds a frame (`scrub.json`,
  `shellclip.cpp`). The slider for GAME clips is that, under one roof.
- Moves done BY HAND (magazine insert, the rack) have no frames: in VR the hand is the animation. They get a **track**.
- The game runs in VR mode on the OpenXR Simulator with nobody in the headset (as the robot runs of 2026-12-02 did);
  VR Bench's robot hands can already put a hand anywhere.
- REFramework's own free camera reports "Failed to update pointers" in this Village version: not usable as it stands.
- Tefa's screen: one wide one (3440 x 1440): game on the left, app on the right.
- Standing rules that apply: music muted, screen effects off, the collector fed, numpad keys for any hotkey, hand
  smoothing rules untouched, source files 800 lines soft, every claim tagged.

## Approaches considered

| | what | trade-off |
|---|---|---|
| A (picked) | A NEW desktop app sharing the five apps' files; reuses their code where it is plain (Json.cs, the file writers, the slider controls); the five stay for the headset | most work; one timeline and one fly camera for everything; desktop layout designed as desktop |
| B | A shell that shows the five existing windows as tabs | quick; no shared slider, five layouts made for a headset window, Player Collision still a sixth |
| C | Do the fine work in Blender on the gun model | exact, but not the running game: no real hands, no real well, no animations as they play |

Tefa picked A in talk (2026-12-05), with the five apps kept.

## The design

### 1. The parts on screen
- **Left: the game window** with the fly camera. **Right: the app.**
- App, top: the gun in hand (read from the game) and a gun picker. Left column: the parts as sections, **Moves**,
  **Hand poses**, **Grip zones**, **Holsters**, **Player Collision**, **Timings**. Middle: the list of the open section
  (the spots as Hand Poser numbers them, L1, L2 ... R1; the shapes; the clips). Right: the sliders of the picked thing.
- **Bottom, always: the timeline.** Move buttons ("Magazine insert", "Slide rack, right side", one per move of the gun
  in hand), FIRST / LAST, step back / step on, the slider, slow-motion percent, PLAY ONCE, LET GO.

### 2. The fly camera
- Wanted: W A S D and mouse-look while the right mouse button is held over the game window, a slow key, "look at the
  gun" and "look at the picked shape" buttons (the part centred and close, as the robot's 360 view), saved views.
- Two ways to get it; the builder tries them in this order and keeps the first that passes:
  1. **Move the simulator's head.** The hands live in the room's space, so the pretend head can fly off while the
     hands stay. Cheap (the simulator already takes head poses). Unknown: whether the mod's body and room-scale walk
     follow the flown head; if they do, a mod switch "the head does not move the body" while the app is in charge.
  2. **Our own camera override in the mod** (the place and turn of the main camera written after the VR pose, flat
     picture only). More work, engine risk; only if 1 fails.
- Pass: the camera circles a frozen hand on the gun at 20 cm with neither hand nor gun moving in the room
  (measured from the walk recorder, target 0.0 cm).

### 3. Moves and the slider
- A **move** is a named entry per gun: which hand, which spot or zone it starts on, and one of two kinds:
  - **track** (by-hand moves): a start pose and an end pose of hand and carried part (the magazine at the mouth of the
    well -> seated; the hand on the slide forward -> back at the stop), with the path between (a straight line along the
    well's or the slide's axis first; more points only where a move needs them). Frame count = a fixed number of even
    steps (60 to start), so "frame by frame" means the same everywhere.
  - **clip** (the game's own animations): the real frames, through Animation & Timing's scrub route.
- The mod gets a **puppet mode**, on only while the app says so (a file, like every app in the family): the hand named
  by the move is placed by the move's pose at slider position t instead of by a controller; everything downstream
  (dock, zones, the wall, collision) runs as if the player's hand were there. That is what makes monitor numbers match
  worn ones: the same code path, only the hand's source differs.
- Tracks are files beside the zones (one per gun), written by the app, readable by the mod; the start and end poses can
  be taken from a real recording ("use this frame as the start") once record-and-replay exists.

### 4. Player Collision
- A **shape** is a box, a ball or a tube, fixed to a joint of the gun or to the magazine (offset, turn, size in the
  part's own axes, as the grip zones are). Per gun, in its own file beside zones.json.
- First fit by Claude from the gun's own model (boxes hugging body, grip, slide, trigger guard; one on the magazine);
  Tefa tunes from there. The **well** is special: solid sides, an open mouth, and a short funnel below it; the funnel's
  angle and depth are sliders.
- Drawn as **see-through outlines** (owed since the hand wall: today's test shapes are solid balls). Click a shape in
  the list or in the game picture to pick it; sliders and mouse-wheel nudges; one undo / redo.
- With a move on the slider, the app shows per frame which shapes touch and how deep (a list and a mark on the
  timeline), so a magazine that clips the trigger guard on frame 23 is found by reading, not by eye.
- The hand wall's shapes (hand ball, forearm tube; wall.txt today) move into the same file and the same panel later.

### 5. The other parts
- Hand poses, grip zones, holsters, timings: the same sliders as the five apps, on the same files. Built by lifting each
  app's file code, not its window.
- Hand Freeze's job (hold the hands still) is covered by puppet mode at the monitor; the real Hand Freeze stays for VR.

### 6. Later: record and replay, live controllers (Tefa's "a" and "b"), then free mouse placement ("c")
- Record: the walk recorder already writes hands, head and gun every picture; replay = puppet mode fed from a recording,
  both hands, on the same slider. Live: the headset on the desk, controllers in hand, the fly camera on the monitor.
- Free dragging of a hand by mouse: after those.

## Build order (each step usable on its own; each ends with a worn check by Tefa)

1. **The proof:** the fly camera + puppet mode + the timeline on ONE move, the LEMI's magazine insert. A bare window.
2. Grip zones and hand poses in the app.
3. Player Collision: outlines, the first fit for the LEMI, the well, the touch list. Then gun by gun as Tefa reaches them.
4. Holsters and timings.
5. Record and replay; live controllers. 6. Mouse placement.

## Left to the builder

- Which fly-camera way passes (section 2). The pool's see-through material. The track file's exact layout.
- Where the app's source lives: a new private repo in the family (name on GitHub to be asked: new repos are private and
  Tefa is asked first), with the mod's side in this repo's `dev-archive`.
- Which pieces of the five apps are lifted as shared code and which are rewritten.

## Not established (said plainly)

- Nothing here has run. Whether the flown simulator head leaves the body alone: `[hypothesis]`.
- Whether puppet mode can feed the hand at the same point the controller pose enters (so dock and zones see no
  difference): `[inferred-static]` from the rebuild-2 hand path; to be proven in step 1 by a robot run compared with a
  puppet run of the same pose (target: the same zone and dock lines in the log).
- How the outlines cost in frame time with 20+ shapes: unknown; they are a tuning aid, off in play.
