# The slide's start is two jumps, not one; the hold-and-ease and the scene-start glide, built (2026-11-29, /pd)

RE8-098. No game was running and nothing here has been run in the game. Build b194, installed, UNWORN.

## 1. What the recording says, read again picture by picture

The walk file of the 23:22 run (b193, Tefa in the headset), cut out to
`dev-archive/recon/2026-11-29-slide-start/slide-start.csv` (540 pictures round the slide; the neck behind the eyes
and the hip in the player's own space). `[measured, n=1]`

| picture | neck behind the eyes | hip, player's space (z) | what it is |
| --- | --- | --- | --- |
| before | 18.8 cm | -12.4 cm | play |
| scene's 1st | 5.6 cm | +3.2 cm | the hip moves 16 cm in one picture: the body's place going (the loader zeroes the leg solver's centre offset under its cutscene flag `[read, RE8VR.cpp update_body_ik]`) |
| 2nd | 6.4 cm | +2.4 cm | |
| 3rd | -1.1 cm | +1.7 cm | another 7.6 cm, and the hip does NOT move: this one is the view |
| next 0.38 s | -0.3 to -2.2 cm | drifting | the view at or behind the neck: "the body seen from behind" |
| then | up to 44 cm in 0.35 s | | the event's own move |

So the note of 2026-11-29b section 2 was half right: "the body jumps 19 cm under the eyes" is two things, 13.2 cm of
body and 7.6 cm of view. The second matches the hand-over hop known from the vault and the running stop (the loader
adds the game's camera offset, 8.3 cm, only while the camera's type is 0; note 2026-11-26f section 8)
`[inferred-static]`: the camera's type was not logged per picture in this run, so the match is by size and timing only.

The end of the slide (5.54 s later): 16.0 -> 5.6 -> 13.2 cm, one picture. Not explained, not modelled.

## 2. Why a plain ease is not enough `[verified-numerically 2026-11-29, tools/easetest.lua]`

The row asked for "ease the body's place to the loader's 0 over about 0.3 s". Replayed on the recording (the neck
with an ease = the recorded neck + the share of the 13.2 cm still standing):

| what | the nearest the neck comes to the eyes |
| --- | --- |
| the snap (b193) | -2.2 cm (in front) |
| ease 0.3 s from the first picture | -2.1 cm: the same view, a third of a second later |
| ease 1.2 s from the first picture | 9.1 cm |
| hold 0.35 s, then ease 0.5 s (built) | 11.1 cm |

The body has to stay back until the event's own move starts (0.38 s in); an ease that starts at once is mostly gone
by then. The model is level only, one run, and takes the event's own motion as unchanged by where the body stands.

## 3. What was built

- `rebuild2/lua/visceral_re8_ease.lua` (new): the sum only, one number (how much of the body's place stands), no game
  call, so it runs outside the game.
- `visceral_re8_bridge.lua`, `event_ease`: in play, right after the body is placed, the leg solver's `CenterOffset` is
  read and kept. In a real scene (an event runs) the loader has just zeroed it; the kept offset times the share is
  written back (`set_CenterOffset`), right after the loader's camera fix, where our second placing call already stands
  `[verified-live 2026-11-26 for the call]`. Back in play the share grows again over 0.3 s.
- `B.camera_pre`: the camera glide no longer stands down for a scene's first 0.3 s, so it can take the 7.6 cm view hop;
  after that nothing new is taken and what is held fades out.
- `bodyplace.json`, read every few seconds while playing: `event_hold_s` 0.35, `event_ease_s` 0.5, `event_ease_back_s`
  0.3, `event_glide_s` 0.3. All four 0 = b193's behaviour.
- `tools/easetest.lua`: the shipped ease file against the recording; `build.sh` runs it (13 checks pass).
- The plugin is rebuilt from unchanged source (its hash differs, its code does not).

## 4. NOT established

- Everything in the headset. Not one line of this has run in the game.
- That `get_CenterOffset` / `set_CenterOffset` work from the script on this build `[compile-verified only: the script
  parses]`. The loader calls the setter with a 4-float vector; the script hands it a 3-float one. The log proves it on
  the first run: `event ease: the leg solver's offset reads ...` once in play, and at every scene start
  `event ease: a scene starts (...); ... asked N cm level, the solver holds M cm level`. N and M must agree. A line
  `event ease: failed, the snap stands` means the calls are wrong, not the numbers.
- That the glide catches the hop: the log must show `camera glide: type 2 (a scene's first moment), the camera jumped
  7 to 8 cm`. No such line at the slide = the hop is not what the glide measures (the camera against the player's
  spot), and the derivation in section 1 is wrong, not a number.
- That 0.35 s suits anything but this slide. EVERY real scene now starts with the body's place standing 0.35 s and
  gliding out over 0.5 s, the story scenes too: Ethan's own arms are part of that body, so in a scene's first second
  they sit up to 15 cm off where the scene has them and glide in. Watch the prologue's scene starts.
- The slide's end, and the way back (0.3 s is a first number).

## 5. The headset run (Tefa starts the game)

1. The prologue up to the slide: is the body still seen from behind at the slide's start? Smooth?
2. The scene starts on the way (the stairs, the bed): anything odd with Ethan's arms in the first second?
3. A vault with the walk recorder on (it is on by default): the coat frame, for the next session's reading.
Live numbers while playing, in `bodyplace.json`: `"event_hold_s"`, `"event_ease_s"`, `"event_glide_s"`; `0` switches
each off. The walk file's `neck_behind` at the slide's start is the measure: it should not go under about 10 cm.
