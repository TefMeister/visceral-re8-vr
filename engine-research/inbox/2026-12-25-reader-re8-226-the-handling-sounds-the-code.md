# 2026-12-25 reader: RE8-226, handling sounds and the empty click: the code, and what differs from the 2026-12-22 note

By the background reader of the 2026-12-25 live session. No game was run, nothing installed, nothing committed.
Adds to `2026-12-22-reader-re8-226-handling-sounds-and-the-empty-click.md` (what the old build did stands there, sections 1 to 5).
Code: `staging/visceral-re8-vr/reader-2026-12-25/sounds/` (new files + `sounds.diff` against `08d35fe`), put in by
`staging/visceral-re8-vr/reader-2026-12-25/apply.py`.

State: `[compile-verified]` a scratch copy of the whole plugin builds and links with this part and the magazine part (RE8-225) in, on
`08d35fe` and on the project's uncommitted source of 20:23. `[verified-numerically]` `gunsoundstest`: 141 checks, 0 failed; seven
deliberate breaks of the rules each fail it. **Never run in the game; nothing has been heard.**

## 1. The three parts

| part | what it does | off.txt |
| --- | --- | --- |
| `gunsounds` | plays the gun's own sound for a moment; watches slide, pump, bolt and magazine | `gunsounds` |
| `gunfoley` | the game's own pump / bolt sounds after a shot go quiet (rule 8 hook) | `gunfoley` |
| `dryclick` | the empty click | `dryclick` |

The rules and the table are in `gunsoundsmath.h`, with no game in them.

## 2. What differs from the 2026-12-22 note

1. **No search for the sound box is needed.** `[measured, the old build's kept logs]` Every time a sound was asked for, the gun it is
   written down for knew it: 44 of the table's 108 lines were ever asked, all 44 yes, never a no. So the new part asks the gun in
   hand's own `app.WwiseContainerApp`, afresh for each sound, and keeps nothing. Of the other 64 lines, 20 are sounds that gun's own
   reload or shot was recorded playing (gun survey 2026-10-24); 44 are the Mercenaries / Shadows of Rose copies: nothing on file.
2. **The table is written by NAME.** A sound's number is murmur3-32 of its UTF-16LE name, seed 0xFFFFFFFF: true for all 40 names in the
   table (the old file said "checked on three") `[verified-numerically]`. `gunsounds.txt` in the data folder wins over it and is read
   every 2 s in play: `3046 slide-back RI3046_SE_RELOAD_C RI3046_SE_RELOAD_D`, `@220` = cut at 220 ms, `none` = silent, `3021 = 3036`.
3. **The silencer needs no sound id, so it keeps rule 8.** On a pump or bolt gun everything the game plays through those calls in the
   after-shot motion (24xx) is the action's own: the M1897 only its pump, the F2 only bolt and hand sounds `[measured 2026-10-24, gun
   survey, n=1 each; the W870's shot is not on file]`. The frame step reads the motion's number; the hook compares one address and
   reads one yes / no. The gunshot is not among those sounds `[reported]`. The same hook keeps the old rule for the Wolfsbane in the
   left hand.
4. **"The game answers first" is kept (0.12 s), but only where the game can answer.** With the trigger held back (a pump due, the gun
   open) it clicks at once. The old wait listened to every weapon sound but footsteps; this one counts only sounds in a 24xx motion.
   That the game's own empty sound comes in such a motion is `[hypothesis]`.
5. **A round in the chamber with the magazine out fires in rebuild 2,** so it does not click (b178 clicked).
6. **A trap avoided:** `reload::state_code()` says 0 ("seated") while a cutscene or a grab has the hands, whatever is in them. The watch
   stands still then, or it would play "in" and later "out" `[inferred-static]`.
7. **New since that note, wired:** the guns that open (RE8-224): opens, shuts, round in, case out, drum turned.
8. **Left out on purpose:** the pump's push 10 % louder than its pull (Tefa 2026-10-24): it needs an object made per sound (rule 4), and
   10 % is 0.8 dB. The block's clack (Tefa 2026-11-09): told only by its name, which a hook may not read. Learning sounds by listening.

**No sound known, so silent (one log line each):** the Wolfsbane's cover, the Handcannon's drum opening and shutting. The GM 79's latch is
not wired. The GM 79's case-out sound is a guess by order (`RI3023_SE_RELOAD_A`); if it and round-in sound swapped, swap them in the file.

## 3. Plug-in points (all in `sounds.diff`)

| file | what |
| --- | --- |
| `plugin.cpp` | `gunsounds::frame(); gunfoley::frame(); dryclick::frame();` last in `on_update()`, after `gateload::frame()`: they read this frame's word on firing |
| `gate.h`, `gate.cpp` | a new kind, `GunSound` / "gun-sound" |
| `shells.cpp` | 1 line: round in |
| `breech.cpp` | 8 calls: round in, opens (2), shuts (3), case out (2) |
| `gateload.cpp` | 5 lines: drum turned, opens, shuts, round in, case out |
| `files.txt` | `data/sfx/dry_hammer.wav` (`apply.py` copies it from `dev-archive/native/sfx/`) |
| `CMakeLists.txt`, `build.sh` | the sources and the test |

`rack.cpp`, `partmove.cpp` and `reload.cpp` need no line: they are watched from outside. `python apply.py sounds <rebuild2 folder>` looks only,
`--write` does it.

## 4. What the first run must look at

1. "gunsounds: 46 gun moments have a sound (built in, no gunsounds.txt); 0 line(s) ... make no sense"; "gunfoley: 4 of the game's
   weapon-sound calls are watched"; "its motion found, its weapon sounds found". At
   the first empty click: "sfx/dry_hammer.wav: read".
2. LEMI: magazine out, in, slide back, slide home. Four moments, each "played" in the log. **"played" only means the gun knew the sound:
   record what the PC plays (`dev-archive/native/tools/sim/hear.py`) to prove it is heard.** No slide-back click when the hand takes a slide
   the game already holds back.
3. M1897: a shot, then nothing until the pump is worked ("kept quiet in motion 24xx"); then one "chhk" back, one forward. A quick pump
   must not cut the second one short. If the game's pump sound still slips through, its first sound comes before the motion's number is
   seen (it is read once a frame).
4. F2: after the shot quiet; up, back, forward, down by hand.
5. The gunshot itself is still there on both. If not: `gunfoley` in off.txt.
6. Empty click: LEMI at 0; with a rack due; M1897 with its pump due; none on the last round's own press; none with a round chambered
   and the magazine out. Any "the game played a sound of its own for this press" line answers point 4 of section 2.
7. Handcannon, GM 79, Wolfsbane: one round each.
8. Which sound fits which move is for Tefa's ears; a wrong one is swapped in `gunsounds.txt` with the game running.

## 5. One thing to decide

`dry_hammer.wav` is a RECORDING of the game's own hammer sound (`modding-notes/2026-11-01d-the-empty-click.md`). It has been in the repo since
November. Before a public build: keep it, or replace it with a sound of our own. The Wolfsbane does not need it (it plays the real one).
