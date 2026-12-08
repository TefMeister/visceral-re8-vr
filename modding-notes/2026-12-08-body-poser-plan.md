# Body Poser Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Let Tefa set the length, width and size of the player's body parts per joint in Village, from a new Body Poser window, with the hands staying on the controllers.

**Architecture:** A new plugin part `bodyposer.cpp` in Visceral RE8 reads `reframework/data/visceral_re8/body.json` live, writes arm lengths in the `app.AnimIK2Bone.calc` pre-hook (so the game's own two-bone IK solves with them) and widths / sizes as joint scales at PrepareRendering, and lists the skeleton to `body_state.json`. Its numbers come from small pure functions in `bodyposer_math.h`, tested standalone. The window is a new public repo `body-poser-vr`, built like Weapon Poser on the shared kit.

**Tech Stack:** C++20 (MSVC 2022, CMake, REFramework plugin API, the plugin's `joints.h` / `json_mini.h`); C# WinForms on .NET Framework 4 (`csc` that ships with Windows); Python test drivers.

**Spec:** `modding-notes/2026-12-08-body-poser-design.md` (approved 2026-12-08).

## Global Constraints

- Numbers are percent changes, clamped to -50 .. +50; a missing joint or number is 0.
- One body for every weapon and scene (no per-weapon data).
- First version: arm joints (`*_Shoulder`, `*_UpperArm`, `*_Forearm` and their twist joints) and hands (`*_Hand`) take length, width and size; every other joint takes width only.
- Length is never done by scale (the child joint's local position is moved instead); scale along the bone stays 1.
- No joint write at BeginRendering (b177, RE8-078); `set_any` already drops them there.
- A joint never set is never written; a joint set back to 0 is written back once to the game's own value, then left alone.
- The weapon keeps Weapon Poser's size whatever the hand's size.
- `off.txt` switch name: `bodyposer`. Log tag: `%s bodyposer:` with `TAG`.
- New repo `TefMeister/body-poser-vr` is PUBLIC (Tefa). Readme says it is untested where it is.
- Privacy guard on every commit; never `--no-verify`.

## Review Focus

- `body.json` caught half-written or malformed: the last good numbers stay in force (test in Task 1: `parse_body` returns false and leaves the map untouched).
- A slider back at 0 after use: the joint is exactly the game's own again, not "almost" (Task 3 live check: local position and scale equal the values read before the first write, to 1e-5).
- The player's transform replaced (a scene change, a cutscene body): joints are found again and the tuning reapplied, and nothing is written to a stale pointer (Task 3: `on_new_transform` clears every cached joint; live check over a scene load).
- BOTH SIDES when only one side's joint exists in the file: the window writes both names; the plugin applies whichever exists (Task 5 nav test writes `L_` and `R_` together).
- The rubber arm on a lengthened left arm: no growth from frame to frame (Task 2 live check: the hand-to-target distance logged once a second for 60 s stays within 1 mm).

---

### Task 1: The numbers, as pure functions with a standalone test

**Files:**
- Create: `dev-archive/native/src/bodyposer_math.h`
- Create: `dev-archive/native/tools/bodyposer_test/CMakeLists.txt`, `bodyposer_test.cpp`, `run.sh` (like `tools/recoil_test/`)

**Interfaces:**
- Produces (namespace `vn::bodyposer`, header-only, no REFramework include; its own `struct BV3 { float x, y, z; };`):
  - `struct Tune { float length = 0, width = 0, size = 0; };`
  - `enum Allowed { WIDTH_ONLY, ALL_THREE };` and `Allowed allowed(const std::string& joint_name)` — ALL_THREE for names whose part after `L_` / `R_` starts with `Shoulder`, `UpperArm`, `Forearm` or is `Hand`.
  - `float clamp_pct(float v)` → -50 .. 50.
  - `float along(const Tune& t, Allowed a)` → `(1 + length/100) * (1 + size/100)`; 1 when `a == WIDTH_ONLY`.
  - `float across(const Tune& t, Allowed a)` → `(1 + width/100) * (1 + size/100)`; `(1 + width/100)` when WIDTH_ONLY.
  - `int bone_axis(BV3 child_local)` → 0, 1 or 2, the component of largest magnitude (ties: the lower index).
  - `BV3 own_scale(int axis, float across)` → `across` on the two other axes, 1 on `axis`.
  - `BV3 counter_scale(int axis, float across)` → `1/across` on the two other axes, 1 on `axis`.
  - `bool parse_body(const std::string& text, std::map<std::string, Tune>& out)` → false (and `out` unchanged) on malformed text; reads `{"joints": {name: {length, width, size}}}`, clamping each.

- [ ] **Step 1: Write the failing test** `bodyposer_test.cpp` with these checks (a tiny CHECK macro, exit code = failures):
  - `allowed("L_UpperArm") == ALL_THREE`, `allowed("R_Forearm_Twist1") == ALL_THREE`, `allowed("R_Hand") == ALL_THREE`, `allowed("L_Thigh") == WIDTH_ONLY`, `allowed("Spine_1") == WIDTH_ONLY`
  - `clamp_pct(80) == 50`, `clamp_pct(-90) == -50`, `clamp_pct(12) == 12`
  - `along({10, 0, 0}, ALL_THREE)` ≈ 1.10; `along({10, 0, 20}, ALL_THREE)` ≈ 1.32; `along({10, 0, 20}, WIDTH_ONLY)` == 1
  - `across({0, -20, 0}, ALL_THREE)` ≈ 0.80; `across({0, 10, 10}, WIDTH_ONLY)` ≈ 1.10
  - `bone_axis({0.28f, 0.01f, -0.02f}) == 0`, `bone_axis({0, -0.3f, 0.1f}) == 1`
  - `own_scale(0, 1.2f)` == {1, 1.2, 1.2}; `counter_scale(0, 1.25f)` == {1, 0.8, 0.8}
  - `parse_body("{\"joints\":{\"L_Hand\":{\"size\":80}}}", m)` true, `m["L_Hand"].size == 50`; `parse_body("{\"joints\":{", m2)` false and `m2` still holds what it held before the call
- [ ] **Step 2: Run** `bash dev-archive/native/tools/bodyposer_test/run.sh` — expected: build error (header missing).
- [ ] **Step 3: Implement** `bodyposer_math.h` to the signatures above; `parse_body` uses `vn::json::parse` (link `src/json_mini.cpp` in the test's CMakeLists).
- [ ] **Step 4: Run** the same command — expected: `ALL PASS`, exit 0.
- [ ] **Step 5: Commit** `git add dev-archive/native/src/bodyposer_math.h dev-archive/native/tools/bodyposer_test` — "Body Poser: the numbers (bodyposer_math.h) and their standalone test".

### Task 2: Arm length through the game's IK — the proof first

**Files:**
- Create: `dev-archive/native/src/bodyposer.cpp`, `bodyposer.h`
- Modify: `dev-archive/native/src/ik.cpp` (call `bodyposer::on_ik(ik)` FIRST in `pre_calc`, before `walls::on_ik`)
- Modify: `dev-archive/native/src/plugin.cpp:159` (PrepareRendering: `if (!off("bodyposer")) bodyposer::render_point();` before `body::render_point()`), the CMake source list
- Test: a live run (Village, the OpenXR simulator, robot hands: `tools/sim/hands.py`)

**Interfaces:**
- Consumes: Task 1's functions; `player::now()` (`tf`, `ik_left`, `ik_right`), `joints::joint_by_name`, `get_v3`, `set_any`, `JOINT`, `call_ptr(j, "get_Parent")`, `json::load_file`.
- Produces: `namespace vn::bodyposer { void on_ik(MO* ik); void render_point(); void on_new_transform(); }`.

- [ ] **Step 1: Implement the length part only:** re-read `body.json` at most twice a second (keep the last good map on a failed read); for each tuned ALL_THREE arm joint, find its child on the arm chain and set the child's `LocalPosition` = the game's own (read each frame, as armstretch does: a value equal to what we wrote last is ours, not the game's) × `along(...)`. Write in `on_ik` (only for the IK of that arm's side) and again in `render_point`. Log once a second while any length is set: `bodyposer: <side> hand to IK target %.4f m, upper %.3f fore %.3f m`.
- [ ] **Step 2: Build and deploy** `bash dev-archive/native/tools/build.sh --deploy` — expected: `Build succeeded`, the two exports found, the deploy backup folder printed.
- [ ] **Step 3: Live proof (FLAT gate, /lm or Tefa's word):** Village on the simulator with robot hands; `body.json` `{"joints":{"L_UpperArm":{"length":30},"L_Forearm":{"length":30}}}`, then `-30`, then removed. Expected in the log: the hand-to-target distance the same (within 5 mm) at 0, +30 and -30, and steady over 60 s (Review Focus: rubber arm growth); a screenshot each.
- [ ] **Step 4: If the hand leaves the target,** STOP: the IK does not take the lengths at calc time. Record the numbers in the notes and come back to Tefa with the fallback (our own two-bone solve at PrepareRendering) before going on.
- [ ] **Step 5: Commit** the source and a dated notes line with the measured distances.

### Task 3: Width and size, the skeleton list, back to the game's own

**Files:**
- Modify: `dev-archive/native/src/bodyposer.cpp`, `bodyposer.h`
- Test: live run as Task 2

**Interfaces:**
- Produces: `body_state.json` in the data folder, about once a second: `{ "t": <unix seconds>, "joints": [ { "name": "L_UpperArm", "parent": "L_Shoulder", "allowed": "all" | "width" } ] }`.

- [ ] **Step 1: Implement:** for each tuned joint, `axis = bone_axis(child local position)` once per transform; at `render_point` set its `LocalScale = own_scale(axis, across(...))` and each child's `LocalScale = counter_scale(...)` (only when `across != 1`). Keep the game's own position / scale for every joint first written; a tune back at 0 writes those back once and forgets the joint. `on_new_transform()` (called when `player::now().tf` changes) clears every cached joint and value. Write `body_state.json` like `shellclip.cpp` writes `clips_state.json`. When `off("bodyposer")` turns on while joints are touched, write every touched joint back to the game's own once (the switch is the "put it all back").
- [ ] **Step 2: Build and deploy** (as Task 2 Step 2).
- [ ] **Step 3: Live checks:** `L_Forearm` width +30 (the forearm thicker, the hand unchanged: its world scale stays 1 within 1e-3), size +20 on `L_UpperArm`, then all back to 0: every touched joint's local position and scale equal to the values read before the first write, to 1e-5 (Review Focus); a scene load in between (Review Focus: new transform); `body_state.json` lists `L_UpperArm` with `"allowed": "all"` and a leg joint with `"width"`.
- [ ] **Step 4: Commit.**

### Task 4: The hands, and the weapon left alone

**Files:**
- Modify: `dev-archive/native/src/bodyposer.cpp`

- [ ] **Step 1: Find out (live, read only)** whether the weapon's transform hangs under `R_Hand` (walk `get_Parent` from the weapon object as `visceral_re8_zones.lua`'s `weapon_xform` finds it); note the answer in the notes.
- [ ] **Step 2: Implement** hand size: `*_Hand` gets an even scale `across(...)` on all three axes (fingers come with it); if the weapon hangs under the hand, give the weapon's attachment `1/that` so its world scale is Weapon Poser's alone.
- [ ] **Step 3: Live check:** `R_Hand` size +30 with a gun drawn and Weapon Poser SIZE at +10: the gun's world scale 1.10 (within 1e-3), the hand's 1.30.
- [ ] **Step 4: Commit.**

### Task 5: The window, a new public repo `body-poser-vr`

**Files (new repo, beside `weapon-poser-vr`):**
- Create: `app/BodyPoser.cs` (form + `BodyPoserProgram.Main` with `--game` / `--data` like Weapon Poser), `app/BodyFile.cs` (reads `body_state.json`, reads / writes `body.json` atomically: tmp + `File.Replace`, merging only the keys it owns), `app/body_poser.ico`, `kit/` (copied by hand-poser-vr's `tools/sync_kit.py`), `build.bat`, `install.ps1` (desktop icon **Body Poser**), `test/nav_test.py`, `README.md` (untested where it is; credits line; licence MIT), `LICENSE`
- Modify: `hand-poser-vr/tools/sync_kit.py` (HELPERS gets `"body-poser-vr"`)

**Interfaces:**
- Consumes: the shared kit (`Look`, `SkinPanel`, `ValueBox`-style rows, `Nudge`, `Ticks`, `SliderUndo`), Task 3's `body_state.json` and the `body.json` format.
- Produces: `body.json` exactly as the spec's example.

- [ ] **Step 1: Write the failing nav test** (`test/nav_test.py`, the same pretend Window View block and posted clicks as Weapon Poser's): with a fake `body_state.json` listing `L_UpperArm`, `R_UpperArm`, `L_Thigh`: the window shows sections ARMS, HANDS, MORE; LT on ARMS + RS right steps `L_UpperArm.length` to 1 **and** `R_UpperArm.length` to 1 (BOTH SIDES on); BOTH SIDES off: only `L_`; `L_Thigh` shows a width row only; X undoes; the controls reach SIZE and RESET.
- [ ] **Step 2: Run** `python test\nav_test.py` — expected: FAIL (no exe).
- [ ] **Step 3: Implement** the window (layout per the spec's sketch; slider ends shorter / longer, thinner / thicker, smaller / bigger; MORE has a search box filtering the listed joints and adds the picked one as a width row).
- [ ] **Step 4: Run** `build.bat` then the nav test — expected: `BUILD OK`, `ALL PASS`.
- [ ] **Step 5: Create the repo and push:** `gh repo create TefMeister/body-poser-vr --public --description "..."` (the readme's first sentence), commit, push; add `body-poser-vr` to sync_kit and commit hand-poser-vr; run `install.ps1`.

### Task 6: Into the family's records, and the first try

**Files:**
- Modify: `TefMeister/README.md` (front page row in the helper apps table), `claude-memory/status/hand-poser-vr.md` (log line), `claude-memory/status/visceral-re8-vr.md` (a FLAT test row with a new feature ID from `featureid.py new visceral-re8-vr "Body Poser: length, width, size per joint"`), `installed/PC1.json` via `installed.py record "Body Poser" <commit>`

- [ ] **Step 1:** Update the records above and push each repo (privacy guard on).
- [ ] **Step 2:** Tell Tefa what to try (the feature ID first), with what is proven and what is not.
