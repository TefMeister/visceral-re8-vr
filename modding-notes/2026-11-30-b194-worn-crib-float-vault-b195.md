# 2026-11-30: b194 worn (the slide's start clean), Rose in the crib, the float after the slide, the vault; b195 (/ms, Opus)

Tefa in the headset on b194, 00:00 to 00:10, the prologue to past the slide and three fence vaults. Board row RE8-098.
The game closed by its own window close (Claude, Tefa's standing word). The run's log is kept beside the walk files
(`walk-20261130-000015.csv`, `walk-20261130-000232.csv` in the game's `reframework/data/visceral_re8/walkrec/`).

## What Tefa saw (his words)

*"11 gone and clean 12 rose sunk through the crib and ethan seems to be above ground just a little when walking and
only very slightly when still 13 vault the fecne - coat still shows up for just a flicker"*

## 1. The slide's start: the body from behind is gone `[verified-live 2026-11-30, n=1]`

The log: every real scene's start says `asked N cm level, the solver holds N cm level` (the write of the leg
solver's centre offset stands). The camera glide fired as `type 2 (a scene's first moment)` at scene starts.
The slide (`c21e000_00`, 00:02:34): body's place 29.3 cm level held, glides 18.4 / 23.3 / 17.2 cm in its first
pictures. Tefa: "gone and clean".

## 2. Rose sank through the crib: most likely the b194 hold `[inferred-static 2026-11-30]`

The crib scene is `c10e050_00` (note 2026-11-26 step 1). The log at 00:01:22.632: `the body's place was 11.4 cm
level, -8.2 cm up; asked 11.4 cm level, the solver holds 11.4 cm level`. So for the scene's first 0.35 s (then
easing out over 0.5 s) the whole body, arms and Rose with them, sat 8.2 cm lower and 11.4 cm aside while Ethan
lowered her. The hold also carried the height, which the slide never needed (its jump is level, 13.2 cm).
Not seen before b194 on the same scene (b190 to b193 runs). Not proven: whether the scene places Rose from where
she is on its first pictures.

**b195:** the hold is level only (the height goes to the loader's at once, as before b194), and a scene that
starts while Rose is carried (`B.game_arms()`, read in the last play picture) is not held at all; log line
`event ease: a scene starts (...) with Rose carried: not held, the loader's zero stands`.

## 3. Ethan floats after the slide: the standing height helper, NOT b194 `[measured 2026-11-30, n=1 run]`

`visceral_re8_origin.lua`'s per-load set (moment 3: a new player object, 3 s of worn play) at 00:02:43.989:
`headset at -0.06 -0.16 0.04`, against `-0.01` at the set before it (00:00:26). The head was 16 cm low at that
moment (bent or crouched after the slide), and that became the standing height. The walk file afterwards, play
only: the lower foot in the player's own space 22 to 28 cm walking (11 to 15 before the set, and 12 to 17 on b193
the night before), the hip 107 to 116 cm (93 to 99 before); scene starts after it log the body's place 13 to 16 cm
UP (before: about 0). About 13 cm too high: what Tefa saw.

**b195:** a per-load set keeps the old height when the head is more than 5 cm below it (log line `... the head is
N cm below the standing height (a crouch?): the height is kept, only the place is set`); it may still raise it. The
first set and a system recenter take the height as it is.

## 4. The vault's coat flicker: recorded, not touched `[measured 2026-11-30, n=3 vaults]`

`General_220_ClimbOver_100cm` at 00:06:54.656, 00:06:58.197, 00:07:01.739 (walk file t about 262, 265.8, 269 s).
The vault runs as PLAY (flags 10: no cutscene flag). At the top: the hip in the player's own space drops from about
125 to 30 cm in three pictures (the player's spot jumps up onto the fence), then for about 5 pictures (70 ms) the
elbows in the camera's space jump 8 to 25 cm per picture and come back (second vault: the right elbow 47 -> 18 -> 42
cm sideways, 31 -> 13 cm below the eyes, i.e. the arms rise toward the eyes: the coat in view). The hip moves 15 to
25 cm per picture level in those pictures. Pointer, not a cause: the body's place following the jumped player spot
(our follow, 0.05 s) or the vault camera's glide (`type 5`, 8.3 then 19.6 cm). Script used:
the session's `vault.py` (per-picture elbows in camera space, hip own, deltas); worth making a tool of
(Tool idea: a `walkread.py vault` mode).

## 5. Open

- b195 installed, unworn: the crib (Rose on the mattress), the slide's start still clean, the feet on the ground
  after the slide.
- The vault's coat flicker (above): `MODEL: FABLE` (the camera hand-over has taken five designs).
- Not touched: the slide's end (16 -> 5.6 -> 13 cm), the vault's 10 degree turn, the landing.
