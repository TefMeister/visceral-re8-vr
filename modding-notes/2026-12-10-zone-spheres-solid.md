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
