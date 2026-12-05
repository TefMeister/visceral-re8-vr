# 2026-12-06: Enhanced VR Presence, Tefa's first try at the monitor

Board row RE8-107, the [USER] row. `/lm` claim, Fable. Village b206 on the OpenXR Simulator, VR Bench's robot right hand
holding the LEMI (slot 1, "Village - Church"), the app from its own repo `enhanced-vr-presence` (commits `2b1ef1e`,
`c91d4a2`). Tefa at the monitor, pressing the app's buttons; the session read the log and fixed the app between tries.
**The game was never rebuilt or restarted for a fix: every change is in the app.** Session of 2026-12-05 23:40 to
2026-12-06 00:5x.

## What Tefa said, in order

| Asked | Tefa's words | State |
|---|---|---|
| First frame of "Magazine insert" at the mouth of the well? | "because the robot is holding the gun i can't really tell but yes hand is at the gun"; later, flying: "it is, and showing the fault of going in through the handle at first" | the frame is right; the PATH is not (see below) |
| 60 steps fine enough? | "60 steps should be more than enough" | settled |
| FIRST / LAST | first try "i see no hand movement"; after the fix "yes!" | works `[reported by Tefa 2026-12-06, n=1]` |
| step back / step on | first try "same thing no movement"; after the fix "yep perfect" | works `[reported, n=1]` |
| the slider | first "no movement, i only got like a little flicker out of the left hand"; then "stuttery"; then "way better, need to test it in my own run to know for sure if needs more smoothness" | open until his own run |
| LET GO | "yes" | works `[reported, n=1]` |
| "Look at the gun" | "yes" | works `[reported, n=1]` |
| the pad | "it does but i could really use the right mouse button to mouse-look, scroll wheel to zoom in and out, left mouse button to select parts that light up on the app" | right button + wheel built, unanswered; picking parts not built |
| W A S D Q E | "way too fast, shift speeds up instead of slowing down" | slowed, unanswered |
| "round" | "yes, nice addition!" | works `[reported, n=1]` |
| close enough to look? | "i can, what is missing i wrote down in 2" | yes |
| which picture he watches | not answered yet (his screenshot has both in view: the game's window large on the left, the preview under the app) | open |

## The fault of the first two tries: the mod took the app for gone

- `[measured 2026-12-05 23:51 to 23:59, the game's log, n=7 lines]` "puppet: off ... (the app is gone)" while Tefa dragged
  the slider; each time the magazine was seated, puppet came back 65 ms later, and the app never sent "take" again, so
  FIRST, LAST, the steps and the slider moved a seated magazine: nothing.
- The app rewrote `evp.json` (a whole-file swap) from the window's own thread at every slider step, and its "still
  here" rewrite rode on the window's timer. A first fix (the beat on its own thread, the swap kept) did NOT cure it:
  three more "gone" lines at 23:59. `[inferred]` the swaps themselves failed or stalled under the drag; which of the two
  was not measured.
- The cure that held `[verified-live 2026-12-06, simulator, n=1 run of 40 posted FIRST / LAST clicks + Tefa's own
  drag: no "gone" line]`: the window's thread only marks "changed"; one beat thread writes `evp.json` IN PLACE every
  30 ms when changed and every 400 ms regardless (the mod already treats a half-written file as "not yet"). And if the
  mod has the magazine seated for 0.6 s while a move is on, the app takes it again. The status line names a stalled link.
- Idle, the old timer beat was 0.62 s apart `[measured, n=12]`; the new one 0.40 to 0.42 s `[measured, n=14]`.

## Built on his word during the try (app only; none of it answered by Tefa yet)

- Right mouse button held over the game's window or the simulator's preview = look; the wheel = nearer / further
  (2 cm a notch, Ctrl 5 mm). A low-level mouse hook, only while FLY is on; those clicks and wheel turns are kept from
  the game. `[compile-verified]`: it answers only to a real mouse, the session could not try it.
- W A S D Q E 0.10 m/s (was 0.6), Shift = faster 0.40, Ctrl = finest 0.03. The code had Shift as "slow"; what Tefa saw
  ("shift speeds up") was not explained.
- TUNE: on FIRST or LAST six buttons move that frame 1 mm (Shift 5 mm) in `tracks.json`. `[verified-live, n=1 click up
  and back]` the magazine moved and the file changed. **The names on the buttons (side, down / up, back / front) are a
  guess at the gun's axes, unchecked.**

## Asked for, NOT built: needs a plan and Tefa's yes (a design the rest builds on)

1. **All the Window View apps baked into this one**, verbatim: "the app does need all the window view apps baked into
   it ... there is a little bit less than half the screen of room to make it wider, make enhanced vr presence buttons
   smaller and placed more tightly, and then have all the apps selectable by a tab - all tabs going from left to right
   right under the enhanced vr presence app in a row". (The design of 2026-12-05 left the five poser apps untouched;
   this changes that.)
2. **Picking parts in the picture**: "left mouse button to select parts that light up on the app".
3. **Every moving part tunable**: "i really need to be able to tune all the moving parts if at all possible, so the mag
   will only slide straight in and out inside the chamber". The straight line between two tunable frames is tonight's
   stand-in; a path with more than two frames and other parts (slide, hand) are not built.

## Tools and lessons

- `robot_boot_slot.sh` loaded the autosave (the snow walk, empty hands) on the first start: its stick push was 0.05 s;
  KNOWN.md says 30 ms. Now 0.03. The second start was driven step by step with a full-width simulator picture after
  each step: the lit menu row is readable there by the description line under the menu ("Load a saved game.").
- A copy of the app from the last session was still running (started 23:40 from the folder that has since moved); two
  copies would both write `evp.json`. Closed by its own close before the try.
- `builds.py which` says the game folder matches no build because of `evp.json`, a file the app writes while it runs:
  it belongs on the project's skip list (not done this session).

## Not established

- Whether the right-button look, the wheel, the new speeds and the tune buttons do what Tefa wants.
- Which picture Tefa watches.
- Whether the slider is smooth enough in his own run.
- Nothing here was worn.

## Later the same night (Opus): his last answers, step 2a built and reshaped

- Tefa's answers to the second round: right-button look "really good!", the wheel "lovely", the speeds "really good", the
  tune buttons "wow that is great!! and yes it does apart from - and + plus has to go right, minus left" (fixed: the
  buttons say "left" / "right" now), the straight slide "yes", the picture he watches: "game's own".
  `[reported by Tefa 2026-12-06, n=1 each]`
- "i think that when a game is in focus, mouse buttons also still reach the game not just the app": fixed in the app
  (commit `38e2864`): while FLY is on, left clicks on the game's picture are kept from it too, and the app takes the
  front back if the game gets it. Untried by him. His "ethan moves with me when i fly around with wasd, but not always"
  is likely the same fault (the game in front takes W A S D); the log shows the fly switch on for every flight.
- Step 2a (commits `53de9ff`, `8c2df68`): the wide window with the tab row; then on his look at it ("it can be compacted
  even more ... PUPPET to be changed to HOLD and no description ... a button that says HELP & INFO ... dark yellow bold
  font ... on the left side of the mouse ... matrix and fallout 3 terminals themed"): 1504 x 339 px (was 469 tall), the
  tab's name and the gun on the tab row, HOLD, HELP & INFO, green on black in Consolas, nothing moving. The pointer
  text is untried: it needs a real mouse.
- RE8-108, his "ethan's stomach area moves with the camera, in VR as well": the still stomach is off since b193 (the gun
  wobble); "leave the stomach job for Fable later".
- His tuned first frame is saved as build **b207** (tracks.json; `evp.json` is on the builds skip list now).
- The session's log is kept: `~/visceral-kept-logs/re8-2026-12-06-0150-b206-evp-tefa-first-try.txt`.
