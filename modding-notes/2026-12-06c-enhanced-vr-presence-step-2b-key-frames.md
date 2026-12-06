# 2026-12-06c: Enhanced VR Presence, step 2b: key frames (b208), proven on the simulator

Board row RE8-107. Plan: `2026-12-06b-enhanced-vr-presence-step-2-plan.md`, D5 (approved by Tefa 2026-12-06 01:3x).
Ordinary session, Build PC, Opus. Tefa: "go" (2026-12-06 morning). Village on the OpenXR Simulator with the robot hands
(slot 1, "Village - Church", the LEMI); nothing worn.

## What changed

- **The mod, b208** (`native/src/puppet.cpp`): a track is a list of key frames, `"keys": [{"at", "pos"}]`, straight
  between neighbours (before the first key and after the last it stays on that key). A file of step 1 (`start` / `end`)
  is read as keys at 0 and `steps`. Up to 64 keys, sorted by `at`, a bad key left out, fewer than two = no track. One log
  line per move every time tracks.json is read: `puppet: gun 3046 move "mag-insert": 3 keys of 60 steps: 0 (-16 -108
  -32 mm), 20 (-1 -77 -15 mm), 60 (0 0 0 mm)`. `rot` (a turn per key) is NOT built: nothing needs it yet.
- **The app** (repo `enhanced-vr-presence`, `app/Tracks.cs`, `app/KeyMarks.cs`): KEY HERE (the slider's frame becomes a
  key where the magazine already is, so nothing jumps), REMOVE KEY (never the first or the last), the six tune buttons on
  whichever key the slider stands on, a mark per key in a strip right above the slider (amber = the key the slider is
  on; click a mark = go to it), "◀ key" / "key ▶", "· KEY" after the frame number. The app writes `keys` AND keeps
  `start` / `end` equal to the ends, so a build before b208 still runs the move straight.
- Tefa's tuned first frame (-0.016, -0.108, -0.032, b207) is the first key; nothing was lost.

## Proof

- App self-test: 24 checks PASS, 12 of them new (old file read as keys, KEY HERE without a jump, a key not made twice, a
  middle key tuned, straight between keys on both sides, a non-key not tunable, start / end mirrored, other guns kept,
  REMOVE KEY, the ends kept). `[verified-numerically 2026-12-06]`
- Mod build: scans clean, maths, wall and ease tests pass. `[compile-verified 2026-12-06]`
- **Simulator run** (`tools/sim/keyproof.py`, new): a track with a key at frame 20 on the well's line (two thirds of the
  way down from the seat), the magazine taken into the puppet hand, frames 0, 5, 10, 15, 20, 25, 30, 40, 50, 60 read
  from the mod's state file (the magazine's place in the gun's own axes against the seated place): **every frame within
  0.0 mm of what the keys say**; 0..20 runs across to the well's line, 20..60 straight up it.
  `[verified-live 2026-12-06, simulator, n=1 run of 10 frames]` tracks.json was put back as it was after the run.
- The app opened against the running game and showed the two end marks over the slider (a picture of the window, not
  clicked). `[verified-live 2026-12-06, n=1 look]`

## Not established

- Nobody has clicked KEY HERE / REMOVE KEY / a mark in the real window against the game (the self-test drives the same
  code on a stand-in folder).
- Whether the key at 20 that Tefa will make is enough to keep the magazine out of the handle: his eye decides.
- The rest of step 2a's open questions (HELP & INFO at the pointer, the look, the game staying out of clicks while
  flying, the slider in his own run) are still untried by him.
- Nothing worn.
