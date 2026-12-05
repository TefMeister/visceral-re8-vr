# 2026-12-06b: Enhanced VR Presence, step 2: the plan (the decisions; the building is Opus work)

Board row RE8-107. Written on Fable at Tefa's word ("do the fable part of the step 2 plan ... only the necessary
parts"), after his first try at the monitor (`2026-12-06-enhanced-vr-presence-tefas-first-try-at-the-monitor.md`).
Design: `2026-12-05-enhanced-vr-presence-design.md`. **Not yet said yes to by Tefa**: the three questions at the end.

Step 2 was "grip zones and hand poses in the app". His try added three wishes that change its shape: all the Window
View apps as tabs in this one window, picking a part by clicking it in the picture, and every moving part tunable.
The seven decisions below are what everything after builds on. Everything not listed is the builder's.

## D1. "Baked in" means a TAB per app on the SAME files; the five apps stay as they are

A tab is that app's file code lifted into this window (design section 5 already said so), reading and writing the
very same files (zones.json, the pose files, `.edit.json`, timings.json ...). The mod does not learn a new file for a
tab. The five separate apps are not changed and not removed: they are what Window View shows in the headset. One
source of truth stays true: a value changed in either place is the value. `[design decision]`

## D2. The window: three bands, only the middle one changes with the tab

1. **Top band, always:** the status line and the fly camera as ONE compact strip (FLY, Look at gun / hand, round,
   Back into the head; the pad is gone: the mouse on the game's picture replaced it on 2026-12-06).
2. **The tab row**, one row, left to right, right under that: `Moves | Grip zones | Hand poses | Holsters | Timings |
   Collision`. A tab not built yet is there, greyed, saying which step brings it.
3. **Bottom band, always: the timeline** (move buttons, FIRST / LAST, step back / on, the slider, LET GO).

Width: everything right of the game window (about 1,490 px on Tefa's screen), buttons smaller and tighter. Height as
now, never taller (the family rule: wider, not taller). "Game left, app right" also sets this width.

Source shape (800-line rule): `Shell.cs` (the three bands, the tabs), one `Tab<Name>.cs` per tab, `Selection.cs`
(D3), `Link.cs` as now. No tab reaches into another; they meet only through the selection and the link.

## D3. ONE picked thing, shared by every tab

At any moment at most one thing is picked: a grip zone, a hand-pose spot, a key frame of a track, later a collision
shape or a holster. `Selection` holds `{kind, gun, id}`. Picking it anywhere (a row in a tab, a click in the game's
picture) does the same three things: the row lights in the app, the thing lights in the game, and the tab that owns
that kind comes to the front with its sliders. This is what makes "click a part and it lights up in the app" one
mechanism instead of one per tab.

Lighting it in the game uses what exists: the pool's spheres and the `.edit.json` "open row" that the Grip Zones app
already writes ("open a row = its sphere"). The app writes that same file. Nothing new in the mod for zones.

## D4. Picking in the picture is worked out IN THE APP, not in the game

The mod adds one list to `evp_state.json`: `"things": [{"kind", "id", "w": [x, y, z], "r": metres}]` (every zone of
the gun in hand, both hands, the magazine, the gun; four times a second is enough, they ride the gun). The app knows
where the camera is (it flies it) and how it looks out (the simulator's own numbers for the eye). A left click on the
game's picture becomes a line from the camera; the nearest thing whose ball that line passes through is picked. No
game-side ray, no engine physics, no build needed to change the rule.

**The one unknown, and its proof before anything is built on it:** the game's own window (the picture Tefa watches)
is REFramework's desktop copy of one eye, possibly cropped; the pixel-to-line rule for it is not known.
Proof: the app works out where the gun's ball SHOULD be in the window and prints the pixel; Tefa (or a posted click)
clicks the gun; pass = within 15 px at three camera places. If it cannot be made to pass, picking works on the
simulator's preview window (its rule is known exactly) and the game's window gets it later.

## D5. A track is KEY FRAMES, not a start and an end

Tefa: the magazine "going in through the handle at first"; "tune all the moving parts ... so the mag will only slide
straight in and out inside the chamber". A straight line between two frames cannot be both "comes up from the hand's
side" and "straight inside the well". So:

    "3046": { "mag-insert": { "steps": 60, "part": "mag", "hand": "left",
        "keys": [ {"at": 0, "pos": [x,y,z]}, {"at": 20, "pos": [...]}, {"at": 60, "pos": [0,0,0]} ] } }

- Straight between neighbouring keys. `rot` (a turn, optional) per key the same way. Old files (`start` / `end`) are
  read as keys at 0 and `steps`; Tefa's tuned first frame of 2026-12-06 (-0.016, -0.108, -0.032) carries over.
- In the app: the timeline shows a mark per key; "KEY HERE" makes the slider's frame a key (at the place it has now,
  so nothing jumps); "REMOVE KEY"; the six TUNE buttons work on the key the slider stands on. Marking a key picks it (D3).
- `part` names what moves: `mag` now; `slide` (the rack: along the slide's own axis, the hand riding it, Tefa's
  standing rule "the hand rides along with moving parts") is the second move. Other parts as guns need them.
- This needs the mod (the next build number): `puppet.cpp` goes from one line to keys. Small, but a game build.

## D6. The puppet hand in step 2: left hand only, and it must close its fingers

- Grip zones tab: pick a zone -> the puppet left hand goes onto it (the `"pose"` route of step 1, the pose taken from
  the zone's own dock), LG held, so the dock, the sphere and the sliders are seen together on a still hand.
- Hand poses tab needs fingers on the puppet hand; step 1 left them open ("not built"). FIRST job of that tab, before
  any window work: find out in the code whether a docked puppet hand already gets the spot's finger pose (the dock
  runs on it) and only the "taken magazine" case is open, or whether nothing does. `[not checked]`
- The RIGHT hand stays the robot's (it holds the gun): its grip pose on the gun can be tuned live as it is. A puppet
  right hand is not in step 2.

## D7. Build order (each part usable alone; app-only parts first so the game keeps running)

| | What | Needs a game build | Proof it is done |
|---|---|---|---|
| 2a | The shell: wide, three bands, the tab row; Moves tab = today's buttons, tighter | no | self-test + Tefa's look |
| 2b | Key frames (D5): mod reads keys; KEY HERE / REMOVE / tune any key | yes | the magazine goes round the grip and straight up the well; log line per key read |
| 2c | Grip zones tab (D1, D3, D6): rows, pick -> hand on it + sphere lit, the sliders | no (uses "pose" and `.edit.json`) | a slider moved here = the same number in zones.json and in the Grip Zones app |
| 2d | Picking in the picture (D4), after its proof | yes (the "things" list; ride on 2b's build if ready) | the 15 px proof, then pick each LEMI zone by click |
| 2e | Hand poses tab (D6: the finger check first) | maybe | a finger slider moves the puppet hand's finger |

Holsters and Timings tabs stay step 4, Collision step 3, as designed; their tabs are in the row, greyed.
Each part ends with its "worn check" row on the board (a monitor value must be the same when worn).

## Risks said plainly

- D4's pixel rule for the game's own window is unknown; the fallback is the preview window.
- Lifting five apps' file code is the bulk of the work (they are about 18,000 lines with their windows); only the file
  code comes over, tab by tab, never all at once.
- Two writers on one file (a tab here and its app in Window View open at once): both already swap whole files in and
  re-read on change; the last writer wins a row. Accepted; the app shows "changed elsewhere" when a file's time moves
  under an open row. `[design decision, not tested]`

## For Tefa's yes

1. The five separate apps stay as they are for the headset, and the tabs here work on the same files (D1): yes?
2. Tab order `Moves | Grip zones | Hand poses | Holsters | Timings | Collision`, and the pad removed now that the
   mouse works on the picture (D2): yes?
3. Key frames first (2b, right after the shell), because it is the thing you hit tonight: yes, or grip zones first?

## Tefa's answers (2026-12-06 01:3x)

1. "yes" (the five apps stay; the tabs use the same files). 2. "yes" (the tab order; the pad removed). 3. "yes" (key
frames first). **The plan is approved.**

Also from him: "ethan moves with me when i fly around with wasd, but not always, I'm pretty sure i had the FLY camera
ticked. will let you know when it happens again." The log has the fly switch ON for every flight after 00:04 and no
"app is gone" line after 00:00, so the switch did not drop. `[inferred]` The likeliest cause: a click on the game's
picture brought the game to the front, the game then took W A S D itself and walked Ethan (the camera follows him),
while the app stopped reading the keys because it was no longer in front. "Not always" = only after such a click. The
focus fix (commit `38e2864`, about 01:00) keeps the game from coming to the front while flying; Tefa has not flown
since it. Not proven: if it happens with the app in front, it is something else.
