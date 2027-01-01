# 2027-01-01b, /pd (Fable), the robot on the pretend headset: the rifle scope's black picture is two faults of ours, not REFramework's (RE8-345)

[ID RE8-345]. Church save (`church-lemi`), the F2 in hand, three starts of the game, nobody in the headset. The scope release v1.1.5's own files stood beside
the build for the runs (`tools/sim/scope_try.py in`, without its four `re8_vrz_*` scripts) and are out again. Builds: b328, then b329. **b326 is back in the
game folder** (`builds.py which`). Follows note `2026-12-29b`. Pictures: `pictures-2027-01-01/`.

## 1. What was measured

The scope plugin can read its own source picture back (its test key numpad +, sent through its key file `reframework/data/re_scope_vr_keys.txt`, a line
`107`: no keyboard, no focus). The numbers are the raw brightness of the picture the rifle camera draws into (`scope_1920_1080_hdr.rtex`, 1920 x 1088, float).

| what | result |
| --- | --- |
| the source as b326 / b328 has it | brightest point 0.00, a faint 0.001 pattern that never moves `[measured, n=4 reads, 2 starts]` |
| the camera's picture target taken away for 3 s (`set_RenderTarget(nil)`) | its view comes up on the game's own screen: real geometry, nearly black (6 of 255 above black). **So the camera draws. The 2026-12-29 guess "never drawn into" is wrong** `[verified-live, n=1]` |
| the held brightness value (steady light, `steadylight.txt`) stepped: 6.4, 3.0, 0.0 | the scope camera's own value follows it plus 3 (9.4, 6.0, 3.0) and its picture's brightest point goes 0.00, 0.02, 0.17; block averages 0.001, 0.011, 0.083: **a factor of two for every step of one**, exactly `[measured, n=1 sweep, clean start]` |
| the same picture, brightened | **the inside of the scope's own tube**: a lit tube wall, a round opening, the wall of the room beyond (`scope-camera-inside-its-tube.png`) |
| both cameras' lens read from the game | the scope camera asks for a near cut of 0.05 m (or 0.60 m when told), but its lens had the MAIN camera's depth numbers, -1.000003 / -0.010000: a near cut of 1 cm `[measured]` |

## 2. The two causes

**A. Too dark, by about a hundred times: the brightness value is counted twice, and ours is higher than the scope was tuned for.** The scope's script sets
its camera's brightness value to the main camera's plus 3 (`re8_scope_cam_fix.lua`, `VR_CLONE_EV_OFFSET`), and the game darkens that camera's picture by two
to the power of minus that value BEFORE it is written (measured above: the float target is not "raw"). Then the scope plugin darkens it again by
0.4 x 2^-(the main camera's value) (`present.cpp`, its "photographic" exposure). Rebuild 2's steady light (RE8-236) holds the main value at 6.4, and it writes
it where the scope reads it (`get_EV`). The scope's own notes say the value it saw when it was tuned was 3.0 "indoors and out". 3.4 steps too dark, twice:
about 110 times `[the first half measured, the second half inferred-static from present.cpp]`.
Cure, checked live for the first half: the scope camera's own value PINNED (`clonetm ev 3` in `re_scope_cmd.txt`): its picture is back at 0.17 with steady
light still holding 6.4 `[verified-live, n=2 starts]`. The plugin's half is its own mode "EV frozen at 3" (its numpad 5, key file line `101`).

**B. The camera sees its own tube: our lens fix of 2026-12-29 kept the headset's near cut.** `scopelens.cpp` put the camera's own 20 degrees back into the lens
REFramework hands out, and left the depth numbers as REFramework wrote them: the main camera's, 1 cm. The scope relies on its near cut to hide the rifle.
**Fixed in b329:** the lens carries the camera's own near and far cut too (`scopelens.h own_lens`, two numbers; the form read off the main camera's own lens:
far / (near - far) and near x far / (near - far)). Read back on b329: the scope camera's numbers are -1.000050 / -0.050003 at 5 cm and follow 0.60 when told; the
main camera's are untouched `[verified-live 2027-01-01, n=1 start]`. With the cut at 0.60 m **the scope camera's picture shows the world, magnified**: the log
wall, the blue window frame, the tip of the barrel (`scope-camera-sees-the-world.png`) `[verified-live, n=1]`.

## 3. Not established, and what is left (in this order)

1. **The glass itself still reads dark in the robot's hold** (brightest point 0.65 to 0.72, which is the cross-hair; 99.6 % of it below 0.5) in all three of the
   plugin's brightness modes, with a good camera picture behind it. Not explained. First suspect `[hypothesis]`: the scope dims its glass by how far the right
   controller is from the headset (`re_scope_dim.txt`, Tefa's wish of 2026-10-09), and the robot holds the rifle low with its "head" somewhere else. Test: the
   robot's head at the eyepiece (`evp.py head`), or the dim file's number read; then the glass's own brightness against the plugin's three modes.
2. **Why 5 cm was enough on the old build and is not here.** The scope's script pins the near cut at 0.05 m since 2026-10-03 (Tefa then: "it just works, first
   try!", the barrel not in the way). Here 5 cm shows the tube and 0.60 m clears it. So the eye sits further back in the tube than it did, by up to half a
   metre along the barrel `[inferred from the two pictures]`. Most likely the camera is placed from the game's own rifle joint while rebuild 2 DRAWS the rifle
   somewhere else (the two-hand steering, the carry): the plan's step 4 of 2026-12-29 ("the camera must follow the rifle as drawn") `[hypothesis]`. Test: the
   scope camera's place against the drawn rifle's Body joint after the joint writer's flush, one number.
3. The pin of the brightness value belongs in the scope's own part of rebuild 2 (step 5), tied to steady light's held value, not typed by hand:
   scope value = 3.0 + (what the scope needs), never "main + 3".
4. The cost of the second camera (step 3 of the plan): not measured in this session. The game ran at about 52 frames a second with it on the pretend headset.
5. My own key presses of numpad . (the scope plugin's "take the next picture") made it latch a wrong, 8-bit picture for the rest of that run: never send
   `110` in a test; a clean start and the rifle drawn is the way to a right latch.

## 4. Tools of this session (kept in the scratch folder only; the two lines worth keeping are in KNOWN.md)

- A line `107` in `re_scope_vr_keys.txt` = the read-back (log lines `HDR probe`), also dumps the picture as `flicker-spike-N-src.ppm` (six a run).
- A line in `re_scope_cmd.txt` = a harness word (`clonetm ev 3`, `clonenear 0.6`, `cloneaim fwd 0.4`).
- `REFramework's source could not be read in this session`: the download check refused the clone with nobody there to say yes. It was not needed in the end.
