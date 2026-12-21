# The Collision Spheres tab: named spheres, one at a time, shaped by nodes (design, RE8-219)

2026-12-22, Build PC, Fable. Tefa's request word for word: board row RE8-219. His word on how to work: *"please design it
and we'll use it, then shape it together into a finished thing"*. So this is the design AND the build order; nothing here
waits for a yes, and every part is small enough to change after he has used it. Tags: `[decided]` = my choice, open to
change; `[read]` = read in our code today; `[hypothesis]` = not checked.

## 1. What is there today `[read]`

- Hand spheres: `handzones.json`, up to 128 a hand, each rides one of 17 hand shapes' bones (fingers, palm, forearm),
  place x y z, radius, length along the bone only. No name, no own angle. Collides: the OTHER hand's fingers.
- Gun shapes: `gunshapes.json`, up to 64 a gun, each rides a gun joint, has a name, yaw and pitch. Collides: both hands'
  fingers. Drawn with depth (only what stands out of the metal shows).
- Built-in finger shapes: 17 an arm, sizes by kind (`fingerwall.txt`), the general sliders Tefa calls "more like general".
- The hand wall (`wall.txt`): one ball a hand, tubes on the forearms. Tefa switched it off on 2026-12-22.
- Colours: `colours.txt` by group. The pool draws spheres and stretched spheres (tubes) only: no free mesh.
- Nothing rides the BODY (torso, thighs, upper arms) yet.

## 2. The decisions

1. **One file, one list** `[decided]`: `collision.json` replaces `handzones.json` and `gunshapes.json` (both are read once
   and carried over by the app, the old files kept beside as `.before-collision-tab`). Each entry:
   `{ "id": 17, "name": "index middle 1", "cat": "left index finger", "on": "<bone or gun joint>", "x","y","z" (m, the
   bone's own axes), "r" (m), "len" (m, 0 = a ball), "yaw","pitch","roll" (degrees, the shape's own turn on its bone),
   "nodes": [ { "x","y","z" (m, in the SHAPE's own axes), "r" (m) } ] }`. `"sel"` = the picked id, `"node"` = the picked
   node, `"show"`: all / the picked category / none.
2. **A shaped sphere is a sphere plus NODES, and a node is a small sphere of its own** `[decided]`. The pool cannot draw a
   free mesh, and a shape that collides differently from how it looks would be a lie. So: the base (ball or tube, any
   angle) plus every node's little sphere, joined, IS the shape: drawn exactly as it collides. A node pulled outward is a
   bump; to carve a shape in, make the base smaller and build the surface out with nodes. Each node shows a thin line to
   the nearest spot of its base. Up to 12 nodes a shape. For the collision sums a node is one more ball in the same list
   (`fingermath` already measures tube against tube).
3. **Categories** `[decided]`: the body by section, left and right: each finger (index, middle, ring, little, thumb), hand
   (palm), forearm, upper arm, shoulder; head, neck, torso (chest, stomach, hips); thigh, shin, foot. One category per
   gun (by the gun's name; the whole gun one colour). Each category maps to the bones a shape may ride; inside a finger
   the bone is picked with ◀ ▶ (knuckle / middle / tip) as today. Every category has its own colour (in `colours.txt`,
   changeable); the picked shape is WHITE; a picked node is white, its shape then pale.
4. **CREATE SPHERE** in the open category: a new ball on that section's first bone, its middle one radius out from the
   bone's line (so it sits ON the surface, half out), named "<category> N", picked at once.
5. **One shape's own sliders** `[decided]`: left / right, up / down, back / front, size, length, turn (yaw), tilt (pitch),
   roll; each with − +, undo / redo / reset like the Grip zones rows. Then the node rows: ADD NODE (on the surface, on
   the side facing the camera), ◀ ▶, REMOVE NODE, its own left / right, up / down, back / front, size.
6. **Who bumps into whom** `[decided]`: a shape belongs to a side: left arm, right arm, body, gun. Left arm against right
   arm and both arms against the gun exist today. New: both arms against the BODY shapes (the hand stops at the chest
   and thigh). A side never collides with itself.
7. **The built-in finger shapes stay** as the starting set, switchable off as a whole (one switch on the new tab), so
   Tefa can replace them by his own named ones finger by finger. The old general sliders move under a fold, "the
   automatic finger shapes".
8. **In the game**: shapes drawn WITH depth and Ethan's own meshes made to hide them (RE8-218, first build step), so a
   shape shows only where it comes through skin and cloth. SPHERES VISIBLE / HIDDEN stays; a third state "ONLY THIS
   CATEGORY".
9. **The 3D window in the app** `[decided]`: a small second window (wide, not tall), the picked shape with its nodes and
   lines drawn by our own code (shaded circles in depth order: no 3D library), turned with the mouse; a node dragged
   there moves it; redrawn on every change, from the same file the game reads.
10. **Tuning from inside the game**: picking stays in the app (Tefa: "selecting them in the game world is messy"). With a
    node picked, in the headset: the right stick moves it across / in depth, the left stick up / down and its size (the
    app's VR face, as the other tuners). At the monitor: the sliders, or the 3D window.
11. **Every step saved**: every change goes to the pose recorder's diary (it already logs handzones and gunshapes); the
    file is written on every change; undo / redo per row.

## 3. The build order (each step used by Tefa before the next is polished)

| Step | What | Proof |
| --- | --- | --- |
| A (RE8-218) | Ethan's meshes hide our spheres | finger shapes halved: nothing pink on top of the fingers |
| B | `collision.json`, carried over from the two old files; the mod reads it (hands + gun), names kept, own yaw / pitch / roll on hand shapes too | the same shapes as before, the same gaps in the state file |
| C | the new tab: categories, the list, CREATE / RENAME / REMOVE, one shape's sliders, colours, white when picked | robot: create, move, colour seen in a game picture |
| D | nodes: file, drawn with the thin line, counted in the collision, node rows in the tab | a node bump stops a finger where it shows |
| E | the 3D window | a node dragged there moves in the game picture |
| F | body categories: the body's bones listed live, shapes riding them, arms against body | a hand stops at a chest shape |
| G | node tuning in the headset (the VR face's sticks) | robot pad: a node moves |

Open, to find out while building `[hypothesis]`: whether the body's bones can be read at the same moment as the hands
(after the joint writer's flush); what 128 + nodes cost (2026-12-18: 200 spheres at no seen cost).
