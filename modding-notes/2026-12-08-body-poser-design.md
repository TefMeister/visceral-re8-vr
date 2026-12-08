# Body Poser: resize the player's body parts, per joint (design, 2026-12-08)

Status: APPROVED by Tefa 2026-12-08 ("8 ok 9 public"). Nothing built yet.

## Intent and the why

Tefa, 2026-12-08, right after Weapon Poser got its SIZE slider: *"what about arms and hands separately? to complement
different weapon sizes ... the whole arm from wrist to shoulders to be tunable"*, then *"what about resizable body and
body parts individually?"*, *"can bone be made wider and just bigger or smaller in all dimentions?"*, and *"please build a
separate Body Poser for this"*. Asked whether the body should change with the weapon: *"body has to stay same"*. Asked
where the game half lives: *"viscerl re8 first"* (inside the Visceral RE8 plugin, not a separate REFramework script).

So: one body, set once, that suits the weapons (now resizable in Weapon Poser). Tuned at the monitor or in the headset
through Window View, like the other poser apps.

## Goals

- A new helper window, **Body Poser**, a sister of Hand Poser / Weapon Poser / Grip Zones (same look, same controller
  scheme through Window View, same kit copied by hand-poser-vr's `tools/sync_kit.py`).
- Pick a body part (a joint) and set three numbers, each a change in percent (0 = as the game made it):
  - **length**: the part gets longer or shorter along its bone; nothing below it changes size;
  - **width**: the part gets thicker or thinner across its bone; its length stays;
  - **size**: the part gets bigger or smaller in every direction (length and width together).
- One body for everything: the same numbers whatever weapon is in hand, in every scene.
- In VR the hands stay on the controllers whatever the arm lengths are.

## Non-goals (for this first version)

- Per-weapon bodies (Tefa: the body stays the same).
- Other games (RE2, RE3): later, each with its own game half.
- Legs, spine, neck and head **length and size** (they lift or sink the body, move the eyes, and touch the walking and
  crouching): first version gives every joint **width**, and the arms and hands all three. The rest after Tefa has worn
  the arms. (Claude's proposal; Tefa: "ok".)
- Cutscene-only bodies, NPC bodies.

## Anti-goals (a failure even if it works)

- A hand that leaves the controller when an arm is longer or shorter.
- A weapon that changes size when the hand does (the weapon's size is Weapon Poser's).
- Any glitch from a second writer on the same joints (RE8-078 was exactly that: joints written in two render phases).
- A part that keeps a changed size after its slider is back at 0.

## Constraints (what the mod does today)

- Joints are written in the plugin's frame phases (`plugin.cpp`): `LateUpdateBehavior` (after), `PrepareRendering`
  (after; the hand, finger, forearm, reload and rack writers, then `armstretch` LAST), and since b177 **no joint writes
  at `BeginRendering`** (the lift glitch).
- The hands are placed by the game's own two-bone IK, `app.AnimIK2Bone.calc`; the plugin hooks its pre-call
  (`ik.cpp`: walls, recoil, reload, rack, smoothing, gate, Dock Poser, sleeping hands adjust the TARGET there).
- The rubber arm (`armstretch.cpp`, RE8-109) reads each left-arm joint's local position every frame as the "rest", unless
  it is what armstretch itself wrote, and scales the chain from there.
- Village's arm: `L_Shoulder` > `L_UpperArm` > `L_Forearm` (+ twist joints) > `L_Hand` > fingers; the same on the right.
  The weapon is held in the right hand; whether it hangs under `R_Hand` is to be checked (it decides the hand-size rule).
- Settings files live in `reframework/data/visceral_re8/` and are re-read live (zones.json pattern, `json_mini`).

## Approaches considered

1. **Inside the Visceral RE8 plugin (native C++), the window writes `body.json`** (CHOSEN by Tefa). Can cooperate with
   the IK, the rubber arm and the other joint writers in one place; follows the native-first rule; Village only.
2. A separate REFramework script like Hand Poser: works in every RE Engine game at once, but would be a second writer on
   the arm joints the mod already moves (RE8-078 risk) and would fight the hand-following when lengths change.
3. Folding it into Hand Poser: dropped, Tefa asked for a separate app.

## How it works

### The settings file
`reframework/data/visceral_re8/body.json`:
```json
{ "joints": { "L_UpperArm": { "length": 0, "width": 0, "size": 0 }, "R_Hand": { "size": 10 } },
  "mirror": true }
```
Numbers are percent changes, clamped to -50 .. +50. A missing joint or number is 0. `mirror` is the window's
**BOTH SIDES** tick (default on): the window writes the matching `L_` / `R_` joint too; the plugin only reads the file.

### The plugin's new part (`bodyposer.cpp`)
- **Joint list for the window:** about once a second, writes `body_state.json`: `{ t, joints: [ {name, parent, axis} ] }`
  for the player's skeleton (`axis` = the joint's own axis along its bone, found from where its child sits; the window
  needs only names and parents).
- **Length** (arm joints: shoulder, upper arm, forearm): the child joint's local position on this bone is multiplied by
  `(1 + length%) * (1 + size%)`, **in the IK hook before `app.AnimIK2Bone.calc` runs**, so the game's own two-bone IK
  solves with the new bone lengths and the hand still lands on the controller. Written again at `PrepareRendering`
  (before armstretch), as the other writers do, if the game put the animation's value back in between.
  *This is the first thing to prove live (step 1 of the plan): that AnimIK2Bone reads the bone lengths at calc time. If
  it does not, the fallback is to solve the two-bone arm ourselves at PrepareRendering (known maths), which is more work.*
- **Width and size across:** the joint's own local scale on the two axes across its bone becomes
  `(1 + width%) * (1 + size%)`, and its child gets the opposite scale so nothing below changes; at `PrepareRendering`
  only (never at BeginRendering). Size along the bone is done by the length rule above, never by scale (scale along the
  bone would also move the child and the hand off the controller).
- **Hands:** `L_Hand` / `R_Hand` size = an even scale of the hand (the fingers come with it). If the weapon hangs under
  `R_Hand`, the weapon's own attachment gets the opposite scale so the weapon keeps Weapon Poser's size.
- **Back to the game's own:** a joint set to 0 (or removed) is written back once to its own value and then left alone;
  a joint never touched is never written. Script reset / plugin unload puts every touched joint back.
- **The rubber arm:** armstretch keeps reading the left arm's "rest" from the joints; with Body Poser's lengths already
  in, it stretches the tuned arm, which is what is wanted. To check live: no growth from frame to frame.
- An `off.txt` switch `bodyposer` like every other part, and log lines `[visceral-re8] bodyposer: ...`.

### The window (`body-poser-vr`, a new repo)
- Built like Weapon Poser: C# WinForms, the shared kit, `--game` / `--data` test switches, installer, desktop icon
  **Body Poser**, an icon of its own.
- Top: connected / not, **BOTH SIDES** tick, CLEAR ALL TICKS, the one undo / redo pair.
- Body parts in sections, each a box with LENGTH, WIDTH, SIZE rows (the slider ends: shorter / longer, thinner /
  thicker, smaller / bigger; -50 .. +50 %): **ARMS** (shoulder, upper arm, forearm), **HANDS**, then **MORE** (any other
  joint from the game's list, width only in the first version, found with a search box like Hand Poser's).
- Every slider: per-row undo / redo and reset like the others; the controller: LT section, LS slider, RS tune, A tick,
  B untick, X undo, Y redo.
- A text sketch:
```
 connected · Village                        [x] BOTH SIDES   CLEAR ALL TICKS  ↶ ↷
 ARMS
  [ ] upper arm   length  shorter ----o---- longer   +0 %
                  width   thinner ----o---- thicker  +0 %
                  size    smaller ----o---- bigger   +0 %
  [ ] forearm     ...
 HANDS
  [ ] hand        size    smaller ----o---- bigger   +0 %
 MORE   [search joints...]
```

## Testing (what proves each part)

- Window: a pretend-controller test like Weapon Poser's `nav_test.py` (test folder only, posted clicks only).
- Plugin: the robot hands on the OpenXR simulator (as for RE8-107): arm longer / shorter, the hand's distance to the IK
  target logged before and after (must stay as it was), no growth over 60 s, every slider back at 0 restores the joints'
  values exactly; a screenshot each.
- Then Tefa at the monitor (Enhanced VR Presence's fly camera) and in the headset: a feature ID on the Village board.

## Left to the builder

- Twist joints: they follow their parent's length rule (they sit on the same bone); checked against the skeleton list.
- The exact phase order inside PrepareRendering (Body Poser before righthand / forearm / armstretch), and whether the
  forearm writer's joint positions need the new lengths.
- The repo `TefMeister/body-poser-vr` is PUBLIC (Tefa: "public"), like Hand Poser and Weapon Poser.
