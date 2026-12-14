# 2026-12-14: RE8-140, every moving part gets a MOVE with the hand keyed along it: the design

Build PC, `/lm` claim, Fable, the OpenXR Simulator with the robot's hands. Tefa's words and the agreed points:
`2026-12-13d-test-round-evp-tools-from-tefas-answers.md`, section "RE8-140". This note is the design; what was built and
measured against it is in the note of the same day that follows it (`2026-12-14b`).

## What rebuild 2 had before this `[inferred-static 2026-12-14, the source read]`

- The left hand DOCKS on a part (leftgrip.cpp: the kept hold, in the gun hand's frame) but no part MOVES: rebuild 2 has
  no rack. The old build's rack (dev-archive/native rack.cpp) wrote the part's joint along the gun's own z
  (slide 4.5 cm back, pump 8 cm back) and is the source of each gun's joint name (gun survey 2026-10-24).
- One move exists: the LEMI's "mag-insert" in tracks.json (key frames of the MAGAZINE's place, 60 steps), played by the
  app's slider (puppet.cpp) and followed in play (reload.cpp's guided way in).
- One finger pose per spot: Hand Poser's file `<gun> @ <spot>.json` (handpose.cpp), the same for the whole pull.

## The design

### 1. One number per part: HOW FAR IT IS PULLED (0 = at rest, 1 = fully pulled)

A new part of the mod, `partmove.cpp`, owns that number for the gun in hand and is the ONLY thing that moves the part.
Two sources, the same code after them:

- **the app's slider** (HAND ON on a Grip zones row whose part has a move): evp.json says `"zone": "<row>"`,
  `"move": "rack"` (or `"rack-left"`), `"step": n`; pulled = n / steps.
- **the hand in play**: the left hand docked on that part (LG), LT held = the pull is live (the rule of every Visceral
  game, memory "hand rides along with moving parts"): pulled follows the left controller along the part's own travel
  line, measured IN THE GUN'S FRAME (moving the whole gun pulls nothing), one to one with the part's travel. LT or LG
  let go: the part runs home in SLAM_S.

The part: its joint's local place = its rest + travel x pulled, asked of the joint writer at PrepareRendering (a new
owner, PartMove). Nothing is written while pulled is 0 and nobody holds it: the game's own slide (the shot, an empty
gun's lock) is untouched then. The rest is the joint's bind place when the engine gives it, else its place at the first
look. Per gun: joint names tried in order, travel line and length (table in partmove.cpp, from the old build:
`Slide` / `Handle` / `Lever` 4.5 cm back; pumps `Reload_Slider` / `Slide` 8 cm back; the M1897's `Bolt` follows its pump);
a move may carry its own `"travel"` (metres) in tracks.json.

Out of this step, on purpose: what a rack DOES (a round chambered, an empty gun needing it: RE8-105 step 5), sounds,
rumble, a bolt's lift before its pull.

### 2. Where the keys live: tracks.json, one move per part, per gun (the file the magazine's move already uses)

```
"3046": { "mag-insert": { ...as before... },
          "rack":      { "steps": 60, "keys": [ {"at": 0, "pos": [0,0,0]}, {"at": 36, "pos": [x,y,z], "rot": [rx,ry,rz]}, {"at": 60, "pos": [0,0,0]} ] },
          "rack-left": { ... } }
```

- `at` is on HOW FAR THE PART IS PULLED: at / steps. Not time. The slider and a real pull read the same keys.
- For a part move, `pos` (metres, the gun's own axes) and `rot` (degrees about the gun's x, y, z) are THE HAND'S PLACE
  ON THE PART: where the hand sits relative to its kept hold riding the part. All zero = the hand rides the part
  rigidly. Straight between neighbouring keys (the turn: the shortest way). For "mag-insert" `pos` stays the magazine's
  place, as before.
- Which row has which move: the slide's rows "part" -> "rack", "slide-left" -> "rack-left"; on a pump gun the front
  grip IS the pump: "grip" -> "rack". The band's title by the gun's kind: Slide rack (pistols), Pump action (pumps),
  Bolt rack (the other long guns). The mod says this in evp_state.json ("partmoves"), the app does not guess.
- The app's setups already save a gun's whole tracks.json entry: the new moves are in every save with no change.

### 3. The fingers per key: Hand Poser's files, one more name

- The key at frame 0 IS the spot's pose as it is today: `<gun> @ <spot>.json` (slide, slide from the left, front grip,
  magazine in hand). A key at frame N has `<gun> @ <spot> @ N.json`, the same format. A key with no file keys the
  hand's place only.
- handpose.cpp: when a move is live for the hand's spot, the fingers are the blend of the nearest pose file below and
  above the frame (slerp per joint); one file only = that pose. No ease inside a move (the frame is the ease).
- The Hand poses tab writes the file of the key the slider stands on (frame 0: the spot's own file); between keys
  its sliders are off and say KEY HERE first. A new key's first change starts from the fingers as drawn (the blend), so
  nothing jumps. REMOVE KEY moves the key's pose file into `removed`.
- The magazine's move gets the same: spot "magazine in hand", the frame from the slider, or in play from the guided
  way in (reload.cpp's step on the path).

### 4. The hand on a moving part

The docked hand's target (leftgrip.cpp, and the puppet's own target for a part with no kept hold) is shifted by
`travel x pulled + the keys' pos` in the gun's axes and turned by the keys' `rot`: the hand rides the part and its place
on it changes along the pull. One place computes it (partmove::hand_shift), both ask it.

### 5. The app (Enhanced VR Presence)

- Tracks.cs works on "the move in use" (gun number + move name) instead of the LEMI's magazine only; keys carry `rot`.
- The Moves band: its first button's words follow the open Grip zones row (Slide rack / Pump action / Bolt rack; no
  part row open: Magazine insert). HAND ON on a part row starts its move at frame 0; the slider, FIRST / LAST, the
  steps, KEY HERE, REMOVE KEY, the six move buttons (the hand's place on the part, 1 mm) and six new turn buttons
  (1 degree) work on it. The finish flag stays the magazine's.

## To measure on the simulator before the other guns are built

1. Does a joint write at PrepareRendering move each gun's part in the picture (the old build wrote the F2's bolt at
   three points of the frame and needed the third)? Per gun: the joint found, its rest, the part drawn pulled.
2. Does the game put the part's joint back every frame (so a write that stops leaves the game's own)?
3. The travel line: is "back" the joint's local -z on every gun?
