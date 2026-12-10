# 2026-12-10: the zone spheres are solid now (RE8-114, b219)

Build PC, `/lm` claim, Village on the OpenXR Simulator with the robot hands; Tefa at the monitor.

- **Tefa's three checks of RE8-107 at the monitor, b217:** the sphere shows, it moves and grows with the app's numbers, it
  goes when the row closes ("7 it does 8 it does 9 dissapears straight away"). `[reported 2026-12-10, Tefa]` Row closed.
- **Tefa's wish (RE8-114):** the sphere must not be see-through; a hand or gun in front of it must clearly be in front.
- **Found:** the game's look for a mesh with NO material is a dim, see-through screen-door pattern.
  The test ball's OWN material, `environment/props/resource/sm0x/sm00_111_testball/sm00_111_testball_00.mdf2`, on the test
  ball's mesh draws a SOLID red and white ball, lit by the scene; the gun and hand in front hide it, the table it sinks
  into hides it. `[verified-live 2026-12-10, simulator, pictures, n=1 probe ball + n=1 pool sphere in b219]`
- The same material on `vfx/mesh/mesh_primitive/sphere_mediumpolygon.mesh` draws nothing `[verified-live, n=1]` (as
  `vfx_default_axis.mdf2` did on both models, 2026-12-09): only the test ball gets it.
- A material set in the step its file is first asked for does not take (`get_MaterialNum` 0) `[verified-live, n=3 balls]`;
  asked for earlier it takes at once. The pool asks for it together with the model's file, 2 s before the first sphere.
- The test ball's own radius is about 3 cm (the pool scales it 3.63x for a 10.9 cm zone): a probe ball at scale 0.12 is
  too small to see.
- **b219:** `pool.cpp` puts the material on each sphere once its mesh part is ready and logs "solid" or "see-through".
  The test console (`visceral_re8_probe.lua`) is still in the game folder (b218, b219): take it out with `probe.py out`.
- **Not known:** how it reads in the headset; whether a solid sphere hides too much of what is inside the zone (the
  magazine) for tuning; in a dark room the ball is dark red, lit only by the scene.

## Later the same morning: Tefa's look at b219, and why the solid ball still reads wrong

- **Tefa, b219 at the monitor (clip in his videos-to-edit folder):** the ball "moves around with my camera, but being in
  the same place at the same time"; "it would have to cover parts of the pistol and hand that are inside the sphere ...
  not something that is solidly riding the gun". `[reported 2026-12-10, Tefa]`
- **Measured:** the ball's world position and rotation do not change when the simulated head moves `[measured, n=3 head poses]`.
- **Cause (most likely) `[inferred-static + pictures]`:** only five meshes in the scene have `IgnoreDepth` true: `pl1000`,
  `pl1000HandR`, `pl1000HandL`, the gun (`ri3046_Inventory`) and nothing else `[verified-live, 6053 meshes listed]`. They
  paint over everything, so a world ball never covers the parts of gun and hand inside it.
- **Tried live, ball with `IgnoreDepth` true (the gun's own flags):** the ball paints over the table, but Tefa: the
  strangeness is "still there" `[reported, Tefa]`. Not the fix.
- **Tried live, `IgnoreDepth` false on all five (ball, gun, both hands, body):** the values held for 2 s (nothing sets them
  back) `[verified-live, n=1]`. NOT judged: Tefa stopped for the day before looking. My pictures cannot settle it.
- **Next:** with the test console in, show Tefa that state; if the ball then swallows what is inside it and rides the gun
  as one solid thing, build it into the mod: `IgnoreDepth` off on the gun, hands and body only while a zone ball shows,
  put back when the last ball goes (measure, act, re-measure, log both). Watch for: the gun or hands cut by walls or the
  table while it is on.
- **Installed: b220** = b219 with the test console out. b218 / b219 held the console.
