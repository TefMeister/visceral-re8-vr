# 2026-12-29b: the rifle scope on the REFramework we run now (RE8-345): what was read, and the plan

/pd, Opus, no game for the reading. Tefa 2026-12-27: "also i think the scope still has to be remade for this version of reframework".

## 1. What the finished scope is

`re-village-scope-vr` v1.1.5 (Tefa 2026-10-10: "finally working as it should in game"): a second camera of ours rides on the rifle
(`re8_scope_cam_clone.lua`, praydog's CameraDuplicator recipe), draws into a picture of our own (`movie_2560_1440.rtex` and its sisters), and the
plugin `re_scope_vr.dll` puts that picture on the glass with its own reticle, zero, exposure and curve. Rifle: `ri3042` (the F2).

## 2. What changed under it

| | then (b178, the scope's last wear) | now (rebuild 2) |
| --- | --- | --- |
| REFramework | praydog's DLSS branch `pd-upscaler`, 76298bd, March 2026 | praydog's `master` nightly 22c713c, November 2026 |
| drawing | `VR_RenderingTechnique_V2=2`, multipass: both eyes in one frame | no multipass in this version: one eye a frame |
| a camera that is not an eye | **left alone** (`VR.cpp on_camera_get_projection_matrix`: "if using multipass and camera is neither eye: return") | **gets the headset's own lens like every other camera** (the same function, that test is not there) |
| plugin interface | 1.15 | 1.15, `API.h` and `API.hpp` the same byte for byte in both our repos |

`[inferred-static 2026-12-29, both versions' VR.cpp and Hooks.cpp read; credit praydog]`. The view matrix is not touched for our camera in either version
(it asks for the primary camera), so the rifle camera still LOOKS the right way; what it loses is its narrow lens: the zoom, and a centre that
does not jump from eye to eye.

## 3. What carries over, by reading

- The plugin DLL loads as it is (same interface); its hooks are on Direct3D, `app.WeaponGunCore` and present, none on REFramework's own insides.
- The camera recipe, the picture targets, the bind to the glass, the zero, the reticle, the brightness: nothing in them names the DLSS branch.
- NOT to carry over: `re8_vrz_begone_grip.lua`, `re8_vrz_reload_guard.lua`, `re8_vrz_rifle_steady.lua`, `re8_vrz_scope_sounds_menu.lua`. They move the left hand,
  the rifle and the menu button; rebuild 2 has its own hands, steering (RE8-346) and reloads, and two owners of one hand is the fault class of F-727.
- The scatter cancel (`spread_fix.cpp`) hooks `createBullet`, and so does rebuild 2's accuracy part: one of the two, ours.

## 4. The plan

1. **The robot looks through v1.1.5 as it is** (only the scope files, none of the four above): does the camera draw, does the picture reach the glass, what
   does the lens look like. Predicted: a picture on the glass, wide instead of magnified, its centre jumping left and right with the eyes.
2. **The rifle camera keeps its own lens.** REFramework writes the headset's lens in the native function behind `via.Camera.get_ProjectionMatrix`
   (it finds it by the call inside the wrapper: pattern `49 8B C8 E8` or `48 8B CB E8`). Our plugin hooks the same function AFTER REFramework did, so ours runs
   last: for the rifle camera, and only for it, the answer is made from the camera's own FOV, near and far. Every other camera: untouched, one pointer
   compare. Which step runs last, said out loud: ours, because it wraps theirs; the check is the matrix read back on the picture's own frame.
3. **The cost.** The rifle camera cost about 32 ms a frame flat on the DLSS branch until the light-weight settings; one eye a frame may be cheaper or dearer.
   Measure with and without, rifle in hand, before anything else is tuned.
4. **Aim.** With the steering in, the rifle's drawn pose comes from both hands: the camera must follow the rifle as DRAWN (jointwriter's result), not the
   game's own joint, or the picture lags the glass by a frame.
5. **Into the mod:** its own part of rebuild 2 (`scope*.cpp`), started when the F2 is drawn, gone when it is put away; the settings keep their numbers
   (zero 12.333 up, 7.886 right; exposure and curve of v1.1.5).
6. Robot: the glass seen close, a target at three distances, bullet against reticle. Then Tefa's eye.

## Added 06:30: two things the plan above did not have

- **A native hook without a hook in the plugin interface.** REFramework has already put its own jump at the start of the game's lens function. Our plugin can
  read that jump's target, and swap it (8 bytes, written in one go; the function starts on a 16-byte line) for a jump through a small stub near it to our
  function, which calls REFramework's first and then puts the rifle camera's own lens back for that one camera `[hypothesis, nothing written]`.
- **The scope release v1.1.5 with no settings file starts by itself** ("1 1920 clone") when the rifle `ri3042...` comes into the hand `[inferred-static]`.
- `scope_try.py in | out` (scratch, not committed) puts that release's files beside rebuild 2 without its four `re8_vrz_*` scripts and takes them out by list; NOT RUN.
