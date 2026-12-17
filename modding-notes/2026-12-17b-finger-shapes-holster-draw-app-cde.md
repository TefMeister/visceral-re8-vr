# 2026-12-17b: finger shapes shown and tunable (RE8-164 stage 2), the holster draw (RE8-160 B), the app's C / D / E, and the plan for RE8-178

/lm, Build PC, Opus, the OpenXR Simulator with the robot's hands (`puppet.py`), the Church save. Tefa's goal: "let's focus
on actually finishing the whole app". The session's reader (one background helper) read the game's type list for the
quick slot and drafted the app side of steps C, D and E as patches in scratch; each was applied, built and self-tested
here. Builds b258 to b262 (builds store: RE8-164 / RE8-153).

## Tefa's answers this session builds on (note 2026-12-17, last section)

7 yes (the band's six sliders), 8 yes (frame 0 at a zone's edge), 9 GLIDE, 10 magazine in hand and spare PER GUN with no
copy button, 11 yes and every place the hand can be is a zone that saves its pose (the free hand too), 12 one pose for
the free hand, 13 every collision shape has its own gap and the check reach goes to 1 m. New idea RE8-178 (see the
collision).

## What was built and what it does

| ID | What | Build | Proven |
| --- | --- | --- | --- |
| RE8-164 stage 2 | the finger shapes drawn: a pink ball on every finger joint and tip, the palm and the forearm, both hands (44), over the skin and the sleeve; switch `collide.show_fingers` | b258-b261 | [verified-live 2026-12-17, simulator, n=1] picture `pictures-2026-12-17/re8-164-finger-shapes-shown.jpg` |
| RE8-164 stage 2 | `fingerwall.txt` as 16 bridge values, so the Collision tab builds the sliders by itself: six radii (knuckle, middle, tip, thumb, palm, forearm), the two bend limits, each kind's own AIR (the gap kept; where two shapes meet the larger counts), the reach (1 m), the show switch | b258-b260 | a slider reached the file and the mod's log (tip 8 -> 15 -> 8 mm) [verified-live, n=1]; the per-kind air sums checked with no game (fingertest, 5 new checks) |
| RE8-164 | cost of the 44 shapes | b261 | shown 14.00 ms frame / 10.31 ms GPU (p50), hidden 13.91 / 10.25: about 0.1 ms or less, within the noise [measured, 8 s each, n=1] |
| RE8-160 step B | RG in a holster spot draws its quick-slot gun | b259, b260 | right hip (slot Right) drew the M1897 from the LEMI; right shoulder (slot Up) drew the LEMI back; Down empty; Left the knife, not a gun, nothing done; the same gun already in hand is caught by its item number [verified-live 2026-12-17, simulator, n=1 each, n=2 for the hip] |
| RE8-153 | LG GLIDES onto its hold over 0.10 s (smoothstep), switch `glide` | b261 | not yet driven |
| RE8-151/152 | the app: MAGAZINE IN HAND / SPARE on the band, pins AUTO / MAGAZINE IN HAND / SPARE, magtune.json per gun, no copy button; the mod's state names the gun for a spare, the turns, a read count | app 06638c8, b260 | the app's self-test only (117 checks) |
| RE8-150 | the app: the spot list on Hand poses (click = SHOW, FOLLOW THE HAND, GO); the mod's state: lspot_at / rspot_at / show | app 06638c8, b261 | the app's self-test only |
| RE8-153 | the app: HAND APPROACH on Grip zones; the mod: frame 0 a hair inside the edge (0.995), the app hand's shift / turn / side in the state | app 06638c8, b262 | the app's self-test only |

### Why the holster draw failed before, and the fix [inferred-static from re8.exe's type list, then verified-live]

`app.Inventory.getItemFromQuickSlot(app.QuickSlotName.Value slot, bool isSafety)` takes a small CLASS object, not a
number. `app.QuickSlotName` keeps one in each static field Up / Down / Right / Left (the "addresses 32 bytes apart"
b255 read were those four objects). b259 hands it the object from the static field; its `get_value()` numbers are Up 1,
Down 2, Right 3, Left 0. The slot's item and the gun in hand's core are NOT one object [measured b259], so "already in
hand" compares the item number (`ItemCore.get_work().get_itemID()`). The game's gun-change log line does not repeat for
a gun seen before in the same scene, so a draw back to the LEMI showed only in the state file (`gun: 3046`) and the
picture. Reader's note: `engine-research/inbox/2026-12-17-reader-quickslot-draw.md`.

### Why the finger shapes did not show at first (two causes, both measured)

1. The shapes are as thick as the fingers or thinner, so a solid ball in the world sits INSIDE the skin and is never
   seen. They are now drawn over everything (`set_IgnoreDepth`, read back yes): "a colour that sits on top of the skin".
2. `fingerwall` asks for its balls AFTER the frame's flush (it measures the joints as drawn); the pool placed only balls
   asked in the same frame, so they were shown and never moved. The pool now places balls asked this frame or the one
   before (b261).

## RE8-178, "see the collision": the plan

Tefa: *"a colour that sits on top of the skin and clothing, and guns, like grip zone spheres, but like an area that i can
precicely place on hands and weapons, and maybe also the game world's walls and objects"*.

What the game allows: our balls cannot be see-through (its material has no opacity, measured 2026-12-14); drawn over
everything is the way to see them on top of skin, sleeve and gun. Each shape is a tube with round ends; it is shown as
balls along it.

1. **Hands and fingers (built tonight, stage 2):** the 17 shapes an arm shown in pink, sizes and gaps per shape kind on
   the Collision tab. NEXT (Opus): the tubes shown as rows of balls (now one ball a joint), and PLACING each shape: a list
   of shapes on the Collision tab like Grip zones' rows; pick one, the hand band's six sliders move and turn it on its
   bone, two sliders give its size and its gap. Saved in one file for the body (both hands mirrored, a tick to tune a
   side alone).
2. **Body and clothing (Opus):** tubes on the body's joints (chest, belly, upper arms, head, thighs), shown in their own
   colour, placed the same way. RE8-164 stage 4 needs them anyway (a hand laid on the chest stops).
3. **Guns (Opus):** per gun, tubes and boxes on the gun's own joints (barrel, slide, grip, magazine), placed and sized per
   gun on the Collision tab, saved per gun like grip zones. This is what a stretched hand meets at the muzzle (the 1 m
   reach is already in).
4. **The game world:** the walls' and objects' own collision shapes cannot simply be drawn: they are engine physics data
   we have never read. What CAN be shown cheaply: a small dot on the nearest world surface to each fingertip and the palm
   (the engine's `closestSphere`, measured working 2026-12-16), so you see where the world is to the hand. Drawing the
   real collision shapes of walls and props: **needs Fable** (reading the engine's shape data, unknown ground).

Order: 1 next, then 2 and 3 with RE8-164 stage 4, then the dots of 4. Each a numbered build, tried by Tefa before the next.

## Not established

- Anything worn. Whether the pink balls read well in the headset, their size against the real fingers, the grey rim seen
  round each ball in the simulator picture.
- The glide (b261) not driven; the app's C, D and E not yet looked at with the game (only the self-test).
- The holster draw with the right controller really at the hip in play (the robot's hand was placed there), and
  putting a gun away (step C: Fable).
- The shoulder spots' numbers are b178's; Tefa tunes them on the Holsters tab.

## Tefa's answers after the write-up (2026-12-17, late), verbatim

*"7 that is fine i think as i can basically make a finger out of these balls and only have a little skin showing to see
the edge. 8 and 9 can it just be that the one that is closest to the center of any activation zone wins? 12 do the
collision markers have to be round spheres, or can it be something that covers the surface?"*

- 7: drawing the shapes over everything is fine (no see-through needed).
- 8 / 9 (two zones overlap): the zone whose CENTRE is nearest the hand wins. Today leftgrip.cpp `nearest()` picks the
  zone the hand is relatively deepest in (distance / radius); the change is plain distance to the centre. Not built.
- 12 (markers other than round balls): asked; answer in the reply (a ball can be stretched along its bone into a
  sausage, since the pool's place call takes a scale on each axis [inferred-static, jointwriter.h ask_transform]; a
  colour painted on the skin's own surface is another kind of work).

## Later the same night: Tefa's answers built, and the app tested by robot (b264, b265) [verified-live 2026-12-17, simulator, n=1 each]

Tefa: *"yes please that would be ideal! tonight i would like you to really test evp out yourself as much as possible"*;
*"i do need ammo as well though to tune the mag insert, is there a way to spawn one box of ammo with each gun that is
summoned?"*

| What | Build | Result |
| --- | --- | --- |
| Collision markers as STRETCHED balls: each of the 17 shapes an arm is one ball stretched along its bone (`pool::tube`) | b264 | every finger bone, both palms and both forearms covered in pink sausages; picture `pictures-2026-12-17/re8-178-stretched-markers.jpg` |
| Overlapping zones: inside a zone, the nearest CENTRE wins (leftgrip `nearest()`) | b264 | works as asked; found: HAND APPROACH into the LEMI's right-slide zone runs past the small left-slide zone's centre, which then won 5 frames of 6 |
| While the app's HAND APPROACH runs, the approached zone owns the hand (handpose) | b265 | "ready at slide" at frames 0, 10 ... 60; "free" again after HAND FREE |
| The spare on the band (SPARE case) | b264 | AMMO with the magazine in gave a spare (state code 10); the band picked SPARE by itself; 41 mm reached magtune.json and the game's read-back. The left / right sign against the eye: NOT checked |
| The camera row | b264 + app c7f7777 | GO: 0.400 and 0.800 m from the gun on the side asked (your left, above); ▲ stops short of the top; To Ethan's eyes back home |
| The LG glide (answer 9), now logged frame by frame | b265 | HAND ON the slide: 0.00, 0.07, 0.21, 0.40, 0.59, 0.77, 0.92, 1.00 of the way over 0.097 s (8 frames), from 137 mm away |
| A box of the gun's own ammo with each summoned gun (gunpick `give_ammo_box`: two magazines' worth, only while the case holds less) | b265 | W870: a box of 8 shells; M1911: 14 handgun rounds (the case went 10 -> 24); the W870 summoned again: "holds 8 already, no box" |
| Regression | b265 | the magazine zone's blue ball in place; the finger bend still answers (the left thumb to its 12-degree limit, gap 0-6 mm) |

Left as found: fingerwall.txt's show switch back to 0, no magtune.json (both test files moved out), b265 installed, game, app,
robot hands and VR Bench closed.

Not established: anything worn; the spare's sign by eye; the stretched markers' look in the headset; a full case refusing
a gun or a box.

## Tefa's answers after the robot round (2026-12-18, past midnight) [reported]

- The name: *"zone spheres, zones for short"*. Never "balls" from here on (pink collision markers and the activation
  zones alike).
- Stretched zone spheres may overlap inside one hand: they are drawings only. The finger check measures each finger
  against the OTHER arm's shapes, never its own hand, so overlap changes nothing.
- Four asks, each with its own ID: RE8-179 add/remove as many zone spheres as needed (the pool's slots grow at start;
  no engine limit was met at 80, the cost of 44 shown was about 0.1 ms); RE8-180 grip and activation zones as stretched
  zone spheres; RE8-181 a colour picker per zone; RE8-182 one mouse layout for the whole app, in Tefa's words:
  *"wasd, zx up and down and middle mouse button held is turning the camera, mouse wheel is zoom camera - then LMB moves
  the zone around horizontally and depth as well, as i can move the hand right now, right mouse button moves the zone up
  down left right without changing depth. that sort of button mapping could really do for the whole app, so i always
  have free flying around AND the functionality of the highlighted button."* Today the right button turns the fly
  camera; that moves to the middle button.
- Tefa asked for these four to be built after the Silent Hill 2 window finishes, the same night, and the PC shut down
  afterwards.
