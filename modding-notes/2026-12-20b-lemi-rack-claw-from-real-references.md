# 2026-12-20 (b): the LEMI rack hold rebuilt from real reference photos: the overhand claw, the grip that tightens (b281)

Build PC, Opus, Tefa at work. Tefa's ask (answer 7 of the afternoon): *"have another run at this ... check images online for
reference on how humans hold guns, maybe use comfyui to generate these holds at different angles ... the goal is to have a
hand naturally sitting on the gun, how the grip tightens at the pull"*. Board rows RE8-200 / RE8-201 / RE8-199.
Robot on the OpenXR Simulator, Load Game slot 1 "Village - Church" (LEMI). No DLL change: data only.

## 1. What real hands do (the references)

Real photos (kept locally only, not on GitHub: other people's pictures; sources: shootingillustrated.com "Handgun Slide
Manipulation", corneredcat.com "Rack the Slide" via gungoddess.com, Personal Defense Network "Racking the Slide"):
- **Overhand rack: the hand is a CLAW over the slide's REAR**, just in front of the rear sight, behind the ejection port.
- The **back of the hand faces the shooter's left**, steep (the side photo shows it almost upright); the **knuckles sit
  above the slide's top-left edge**, the fingers go ACROSS the top and **hook down the far (right) side**, the finger
  pads on the rear serrations. The heel / meat of the palm is on the near (left) side.
- The **thumb is NOT wrapped round**: it lies along the near side (PDN: "all four fingers on one side and the meat of the
  palm on the other side and not cup it or wrap the thumb around the slide").
- Fingers stay off the ejection port.
- The pull: the strong hand pushes the gun forward while the claw clamps; the grip visibly closes (knuckles roll over)
  as it takes the slide.

Local FLUX (ComfyUI) for the missing angles: 12 pictures (first person, from the left, from the right), 3 kept
(`pictures-2026-12-20/re8-200-flux-references-kept-3-of-12.jpg`); the rest had broken hands, as expected of schnell.
The three agree with the photos: knuckles well above the slide, fingertips down the far side.

## 2. The hold, in numbers (gun frame, mm: +x the gun's left, +y up, +z to the muzzle)

The slide: x -11..11, top at y 64.4 (round top edges), bottom ~35, rear end z -22, rear sight z -7.
Ethan's left hand: index proximal bone 43 mm, middle 46 mm (ring and little lost).

| | Old hold (2026-12-19) | New hold (b281) |
| --- | --- | --- |
| Index knuckle (MCP) | (10, 81, -59 at full pull) | (18, 79, -16) |
| Middle knuckle | (14, 84, -35 at full pull) | (20, 76, 8) |
| Index middle joint (PIP) | (-22, 53): the knuckle bone cut through the slide's top-right corner | (-25, 73): over the top, 8-9 mm above it |
| Wrist | (103, 110): high above, the hand coming down from the top | (66, -5): low on the left, the hand rising up the slide's side |
| Thumb | tip up at y 105, over the top | lying forward along the left side, tip (22, 57, 66), touching |
| Every bone's gap to the slide | index -8.7, middle -8.4 mm (inside) | -0.8 .. +0.9 mm on every frame |

Placed with `placer.py place -0.49,0.87,0 0,0,1 20,76,8` (the wrist->knuckles way, the knuckle line, the middle knuckle),
then turned into a hold by maths instead of the learn trick: the right hand IK target's place in the gun frame comes from
the old hold and the docked target (`R_gun = L * H^-1`, frame 0), and the new hold = `R_gun^-1 * placed pose`. Finger pose
(`LEMI @ slide from the left.json`, DEGREES): index and middle F1 -50 (knuckle), F2 -80, F3 -25; the wrap (RE8-199)
closes the outer two bones onto the metal. Thumb1 (0, 50, 18), Thumb2 (0, 0, 0).

**The old `slide` zone ("part" row, b178's floating hold) is switched OFF on the LEMI** (`zones.json` "3046" slide
`"on": false`, backup kept). Why: real shooters rack the slide one way (the overhand claw); two overlapping zones gave a
random hold per grab (Tefa's run: 2 of 7 grabs took the floating one, "way off to the left"); slide-left's own zone
(r 0.07, Tefa's tuning, untouched) holds the old zone's centre inside it, so a hand reaching for the slide still catches.
Turning it back on is one tick in the Grip zones tab.

## 3. The grip tightens at the pull

Keys on `rack-left` (game `tracks.json` "3046"): 0 / 18 / 42 / 60. Pose files `LEMI @ slide from the left @ 18/42/60.json`:
the knuckles close (index F1 -50 -> -62, middle -50 -> -56) over the first 30 % of the pull and stay closed; the hand
lifts 1.5 mm (room for the closing knuckles) and tips back 2 degrees from frame 42. Measured at the hold, closing the
knuckles makes the wrap open the outer joints less: the finger ends curl harder onto the slide (index bend -18 -> -17,
middle -14 -> -11.5 at the squeeze). Let-go (RE8-201) unchanged: fingers ease open over 0.25 s.

Why only -56 on the middle: a FAST real pull (robot, 0.5 s) showed the hand trailing the slide a frame or two while the
finger pose changes at once; with the middle at -66 its knuckle bone pressed 3.8-4.8 mm into the top for an instant. At
-56 the worst sample in six fast pulls was 2.2 mm (one sample), the rest within 1 mm. Without any squeeze the same lag
shows as AIR (2-3.6 mm) instead, so the lag itself is old: the hand target follows the slide a frame late.

## 4. Proofs [verified-live 2026-12-20, simulator, robot, n=1 each]

- `rackcheck.py slide-left rack-left 0 60 3` (forced zone, every 3rd frame, whole finger): index -0.5 .. +0.9 mm, middle
  -0.0 .. +0.9 mm, thumb 0.8-0.9 mm; no frame INSIDE.
- A REAL grab (`rb.py seek slide-left 3`, then LG; puppet off): took slide-left ("the kept hold"), whole 0.9 / 0.8 / 0.9 mm.
- Six real fast pulls (LT + the controller back 7 cm in 0.5-0.6 s): above.
- Pictures (`pictures-2026-12-20/`): frame 0 from six sides and four close-ups; grab / squeeze / full pull from the left
  and the right (taken with the first, stronger squeeze, -66: the shape is the same, the middle closes a little less now).
  From the left it matches the side photo: the back of the hand over the slide's rear, the thumb lying forward.

## 5. One Wan 2.2 clip (Tefa's added idea, relayed at ~16:4x: "with wan 2.2 you could also generate a short clip of reloading")

One 3-second clip (local Wan 2.2 14B, Lightning 4 steps, 49 frames, seed 21; free RAM ~2 GB throughout):
`pictures-2026-12-20/re8-201-wan-clip-rack-and-let-go-every-4th-frame.jpg`. **[disproved 2026-12-20, Tefa: "completely
wrong"] USELESS AS A REFERENCE:** the left hand lies flat on the FRONT of the slide by the muzzle (not over its rear), the
slide is never racked, and mid-clip the gun turns round while the hand waves off. My first reading ("usable for the
let-go") came from small tiles and was wrong; nothing of the hold was taken from it (the hold was built before it, from
the photos). A Wan prompt for this would need a start picture (picture-to-video from a good FLUX still), not words alone.

## 6. Hand LoRAs for the FLUX pictures (installed by another window the same evening)

Same prompt (the side view of the overhand rack), seeds 13 and 14, no LoRA / `flux_hand_holding_objects` 0.8 (with the
trigger word "hand") / `flux_perfect_hand_v2` 0.8: `pictures-2026-12-20/flux-hand-lora-comparison-same-seeds.jpg`.
Seed 14 decides it: **holding_objects 0.8 gave the clean claw over the slide** (knuckles above, fingers hooked over,
thumb along the side, the slide whole); without a LoRA and with perfect_hand the slide melted into a lump under the
fingers. Seed 13 came out alike in all three. Use holding_objects 0.8 for the next hold's pictures (the M1897 pump, RE8-206).

## Things learned

- `placer.py` leaves `pose` in evp_cmd.json and `partproof.py free` does not clear it: the app's slider then does
  nothing (`part_step` refuses while a pose is set). Clear it with `python evp.py set pose=`.
- `rackcheck.py` leaves the app's slider holding the slide (puppet=1, step 60): a later real pull reads `by app` at 1.00.
  Clear with `python evp.py set puppet=0 lg=0 zone= move= step=0`.
- The mod's state file is written ~4 times a second: fast pulls can only be sampled, not stepped.
- Thumb pose axes on Ethan's left thumb (Thumb1, degrees): Y swings it toward the muzzle (+) / the rear (-), Z swings it
  away from the gun (+), X barely matters.

## Not established

- Anything worn. Tefa's eyes decide (VR USER row RE8-200).
- The one-frame trail of the hand behind a fast-moving slide (old; seen as air without the squeeze).
