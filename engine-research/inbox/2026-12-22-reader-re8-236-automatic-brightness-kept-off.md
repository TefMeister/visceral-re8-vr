# 2026-12-22 reader: RE8-236, the game's automatic brightness kept off, as the old build (b178) had it

Written by the background reader of the 2026-12-22 live session. Read only: nothing was run, nothing else was changed.
Old build = `dev-archive/native/src/exposure.cpp` (135 lines), `exposure.h`;
`dev-archive/native/lua/visceral_re8_whitepoint.lua` (178); its settings `dev-archive/native/data/visceral_re8/whitepoint.json`
and the older `data/archive/whitepoint-2026-10-30-0330.json`. Notes:
`modding-notes/2026-10-29-the-automatic-brightness-off.md`, `2026-10-29-the-adaptive-light-held-and-the-one-eye-veil.md`,
`2026-10-31-clean-rebuild-plan.md:126-142`. Rebuild 2 = `dev-archive/rebuild2/`.
Tags: `[inferred-static]` = read in code by me today; `[reported]` = a comment or a note says it was measured, worn or
run; `[hypothesis]` = my guess. Line numbers are the files' as they stand today.

## 0. The short version

Two files, and **only the SCRIPT is the feature**:
- `exposure.cpp` is the port of Visceral RE2's native switch. In Village it does NOT work and hurts: its own header says
  so (`:19-24`), and it "STARTS OFF (nothing is written)". It is dead weight in b178, kept for an experiment key.
- `visceral_re8_whitepoint.lua` ("the name is from the first try; it is the steady-light script") is what Tefa
  approved in the headset on 2026-10-29 23:12: "it works! whatever you did it works!" `[reported, verified-live, n=1]`.

Tefa's ask, 2026-10-29: "remove the adaptive lighting from RE8 and 3".

## 1. What Village has (measured live 2026-10-29, headset session, n=1) `[reported]`

On the main camera's GameObject (`sdk.get_primary_camera()` -> `get_GameObject`; natively `via.SceneManager` ->
`get_MainView` -> `get_PrimaryCamera`):

| component | what | values read |
| --- | --- | --- |
| `via.render.ToneMapping` | `get_EV` / `set_EV` | **3 everywhere** (the authored base) |
| | `getAutoExposure` / `setAutoExposure(int)` | 0 = Enable (the game's), 1 = FixedEnable, 2 = Disable |
| | `calcRealEV()` then `get_SnappedRealEV` | 3.00 before `calcRealEV`, **6.17-6.46 after, outdoors**: "THIS number is the adaptive lighting" (worked out on the graphics card; the CPU getter only shows it after the call) |
| | `get_/set_MinWhitePoint`, `MaxWhitePoint` | 11 / 25 indoors, 5.6 / 15 or 7 / 15 outdoors, 2 / 5 in a dark spot: the level's per-area tone-curve range, NOT the adaptation's limits (pinning both did not stop the light changing) |
| | `get_/set_BrightAdaptationRate`, `DarkAdaptationRate` | 0.035 / 0.05: the adaptation's speeds, rewritten by the controller every late update |
| | `set_Contrast` | the game has 1.0 |
| | `get_UseAutoExposure`, `AutoExposureMinEV` / `MaxEV` (RE2's levers) | **do not exist on Village's ToneMapping** (the native port read -99 / a made-up answer) |
| `app.ToneMapController` | `lateUpdate()` | copies its blended values onto the ToneMapping every frame: "every one-off write is undone within a second" |
| `app.ColorCorrectController` | `get_Enabled` / `set_Enabled` | the per-area colour grading's controller |
| `via.render.LDRPostProcess` | `get_ColorCorrect` -> `get_Enabled` / `set_Enabled` | the grading component itself |

Two findings that shape everything:
- **`setAutoExposure(2)` alone leaves the fixed EV 3, far too bright outdoors**: Tefa's "golden veil" (22:27).
- **Under Single Frame Multipass the RIGHT eye's pass is drawn WITHOUT the adapted exposure and the left eye's with
  it**: "one eye is darker - left one, and right is brighter. in the main menu, left eye open was the correct picture,
  right eye open had the golden veil" (Tefa 23:05). Two Frame Sequential has equal eyes "but is slow and broke the
  scope's picture and gave lamp reflections in the eyes"; Village went back to Single Frame Multipass. So in Village
  "automatic brightness off" is also the FIX FOR UNEQUAL EYES: with one held exposure both eyes match by construction.

## 2. What the script did, step by step

Settings `reframework/data/visceral_re8/whitepoint.json`, re-read every 120 frames; defaults in the script
(`:38`): `{ mode = "off", value = 8.0, adapt = "hold", grading = "off", ev = 6.4, contrast = 1.2 }`.

1. **A POST-hook on `app.ToneMapController.lateUpdate`** (`:112-120`; "the moment the game has written its own values
   and before anything downstream reads them"; a BeginRendering write of the white-point pin "seemed not to" reach
   the renderer). In it, `apply(t)` on the main camera's ToneMapping, every frame:
   - `adapt = "hold"` (the approved one): **`setAutoExposure(2)` and `set_EV(cfg.ev)`**, `ev` = **6.4** ("the adapted
     value read outdoors tonight (indoors may want another number)").
   - other modes kept as knobs: "game" (nothing), "freeze" (both rates 0), "instant" (both rates 1), "fixed"
     (`setAutoExposure(1)`).
   - `set_Contrast(cfg.contrast)` when above 0 (Tefa 23:15: "contrast needs to go up by 0.2": 1.2).
   - the white-point pin (`mode` off / mean / min / max / value): `set_MinWhitePoint` and `set_MaxWhitePoint` to one
     number. Default off; it did not do what was hoped.
2. **At `re.on_pre_application_entry("BeginRendering")`** (`:122-142`): the colour grading. `grading = "off"`: when the
   `app.ColorCorrectController` or the `LDRColorCorrect` reads enabled, it is disabled, every frame ("as RE2's b192
   does"; the fog stays, "it is in the world"); put back once when the mode returns to "game". And the log line every
   5 s: `calcRealEV`, RealEV, EV, the area's pair, the rates, what was written.
3. A REFramework menu node "Visceral RE8: steady light" (combos and sliders for all of the above).

**The approved state** ("the 01:10 light", `2026-10-31-clean-rebuild-plan.md:135`): pin off, grading off, EV 6.4
held, contrast 1.2, **never touches ScopeCam2** `[reported]`.

## 3. Traps written down in the old files

- **Two versions of the script and its json existed.** The repo once held the 2026-10-30 03:30 experiment (pin "mean",
  grading "trim", and the SCOPE camera's ToneMapping written every frame from the same hook): installed by mistake as
  b002 it gave "the scope FLICKERS; the world too bright outside, a little too bright inside" (Tefa 2026-10-31). The
  archived json (`data/archive/whitepoint-2026-10-30-0330.json`: mode "mean", grading "trim", contrast 1.0, `trim`,
  `wcontrast`) is that experiment's, NOT the approved one. The script in `dev-archive/native/lua/` today has no "trim"
  mode and no scope-camera write, and its live json is `{"mode": "off", "value": 9.0, "adapt": "hold", "ev": 6.4,
  "grading": "off", "contrast": 1.2}`: the approved recipe `[inferred-static]`.
- **The scope mod depends on the held number.** Its colour matching was fitted against "the WORLD's held EV 6.4"
  (`modding-notes/2026-11-04-scope-matching-by-measuring-first-night.md:50`, `2026-11-06b-...md:12`) and a later note
  says of `whitepoint.json`'s contrast: "the world ignores it; the scope copies it"
  (`2026-11-06-the-scope-went-through-two-curves.md:41`) `[reported]`. Changing 6.4 or the contrast moves the scope's
  match. Whether `set_Contrast` on the main camera does anything visible is therefore doubtful.
- **Indoors at EV 6.4 was never judged room by room** ("one evening, one route"); the note's fallback idea: "a per-area
  EV table keyed by the level's white-point pair" `[reported, not built]`.
- Tefa, 2026-11-04, about a menu switch for it: "adaptive lighting if we can make that toggleable without breaking the
  scope colours" (`modding-notes/2026-11-04-the-dukes-shop-by-name.md:139`).

## 4. What `exposure.cpp` did (for completeness; do not port its logic)

At BeginRendering pre, every frame, only while its own switch is on (it starts off; NUM7 toggles; bridge slot
`S_AUTO_EXPOSURE_ON` from the Lua menu overrides): pins `set_AutoExposureMinEV` / `MaxEV` to `get_EV` (methods that do
not exist in Village: silently nothing), tries `setAutoExposure` 2 then 1 looking for `get_UseAutoExposure` false
(never true in Village), then writes the value every frame and logs every 10 s. When switched off after writing it
puts `setAutoExposure(0)` and the limits -8 / +16 back once. What IS reusable from it: the native way to the main
camera (`main_camera_go()`, `:53-62`), `setAutoExposure` / `getAutoExposure` as cached methods, and the "put back once
when switched off" shape.

## 5. What rebuild 2 has today

- **Nothing of this is installed.** `rebuild2/lua/` has no whitepoint script, `tools/files.txt` lists none, and no
  `native/src` file names `ToneMapping` `[inferred-static]`. So rebuild 2 runs with the game's own adaptation, and,
  if it is on Single Frame Multipass, with the unequal eyes of section 1. No rebuild-2 note mentions the veil or a
  darker eye; whether Tefa has it today is not written (the rendering mode rebuild 2 runs in is not in the files I
  read) `[inferred-static: absence]`.
- The main camera natively: `ready::camera_transform()` (`ready.cpp:64-70`: `via.SceneManager.get_MainView` ->
  `get_PrimaryCamera`).
- Hooks in the house style, and a switch per part in off.txt.
- The design note's item 12: "KEEP `exposure` + `visceral_re8_whitepoint.lua` -> one native part: automatic
  brightness off, steady light, both eyes the same".

## 6. Shape of the port, and what collides with the rules

One native part (e.g. `steadylight.cpp`, switch `steadylight`) with a tuning file (`ev` 6.4, `contrast`, `grading`
on / off), doing exactly the approved three writes: `setAutoExposure(2)` + `set_EV(ev)` on the main camera's
ToneMapping, and the two grading components disabled.

**Where the writes go is the design question** `[my reading of the rules]`:
- The old script wrote from INSIDE a post-hook on `app.ToneMapController.lateUpdate` and at BeginRendering pre. Rebuild
  2 says: nothing of ours at BeginRendering (rule 1), and a hook "only reads its own argument ... and counts" (rule
  8): both old write points are out as written.
- The only frame points rebuild 2 uses are UpdateBehavior pre, PrepareRendering post and LockScene post
  (`plugin.cpp:41-44`, "WHERE THINGS RUN"). The controller's `lateUpdate` runs in the late-update phase, i.e. after UpdateBehavior and
  before PrepareRendering `[hypothesis: the engine's phase order as its names say; not measured for this controller]`.
  So **a write at PrepareRendering post lands after the controller's and before the frame is drawn**, which is the
  same place in the frame as the old BeginRendering write, where the AutoExposure write is on record as having
  reached the renderer ("the AutoExposure write there did", `whitepoint.lua:92-93`). That is the first thing to try:
  no hook at all.
- If one frame of the game's own value still shows (a flicker at area borders, or RealEV moving in the 5 s line), the
  fallback is the hook, as a rule-8 exception to be named in the part's header: these are plain setters on a render
  component, not requests the game queues, and they must run at that exact moment; rebuild 2 already has one hook that
  changes something (`bodyturn.cpp`, "all but the first only read", `plugin.cpp:45-48`).
- These writes are not joints (not the joint writer's) and not requests (not the gate's by the letter): say so in the
  header, as `gamearms`' draw flags at LockScene do.

**Measure first, with the old log line** (`calcRealEV` + `get_SnappedRealEV`, EV, the pair, the rates, every 5 s), on
a walk from indoors to outdoors: with the part off the RealEV must move (the fault shown), with it on it must stay
at 6.4 and the two eyes' pictures must have the same mean brightness (the simulator gives both eyes; compare them).

To settle with Tefa before building:
- **Is the scope mod part of rebuild 2?** If yes, the held EV 6.4 and contrast must stay exactly as the scope was
  fitted, and the main camera only (never `ScopeCam2`). If no, the numbers are free to re-judge.
- **Colour grading off** was approved together with the hold ("grading = off") but is a different thing from the
  board row's words ("automatic brightness"): keep it as its own line in the tuning file, on by default as approved.
- **Contrast 1.2**: approved by ear on 2026-10-29, later described as ignored by the world. Port it as a number, but
  check by picture whether it changes anything.
- **Indoors:** one EV for the whole game was never judged past one route. The first long wear decides whether a
  per-area number is needed; do not build the table before that.
- This row also falls under the standing "gameplay only in VR" rule's neighbours (screen effects off): a part that
  already owns the main camera's post-process components is the natural home for those switches later, but they are
  not this row.
