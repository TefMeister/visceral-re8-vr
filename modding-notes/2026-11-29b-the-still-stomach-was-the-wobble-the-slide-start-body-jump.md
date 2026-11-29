# 2026-11-29b: the still stomach was the weapon wobble; the slide's start: the body jumps under the eyes

Build PC, Opus, Tefa in the headset (23:22 to 23:29), b192 with `bodyplace.json` `"spine": 0`. Kept log and walk
file: `dev-archive/recon/2026-11-29-spine-off-run/` (the walk file stays local, 20 MB).

## 1. The weapon wobble (RE8-101): gone with the still stomach off

Tefa's suggestion: "that is exactly what happened in re2, when we messed around with spine correction! can you turn
that off any spine/back correction". The only parts of ours that turn back bones: the still stomach (script, `"spine"`
2, and the plugin's `spinestill`, `"spine"` 1); the shoulder hold was already off (`"shoulders": 0`). `"spine": 0`
switches both off (the log: "still stomach: off, the stomach turns with the head"; the plugin: "spine: stands down").

Tefa after the run: "this is the body take care of, it's great now, moves great and the shake is gone"
`[verified-live 2026-11-29, n=1]`. So the cause was the still stomach itself, in either place (b191's move before the
hand solve did not cure it, the wobble was there on b190 with it after). The bridge's default is now 0 (a missing key
means off); saved as b193 (RE8-101 / v0.1.0-b193).

Lesson for every game: a turn written into the spine while the hands are placed from the camera carries the arms;
RE2 had the same (Tefa). The stomach turning with the head is the price; Tefa did not mention it.

## 2. The slide down the hill (RE8-098): the body jumps 19 cm forward at its START

Tefa: "the 4-5 frame body seen from behind came back at the sliding part of the introduction, right when it throws
the view, instead of moving it smoothly like after a vault".

The log: the slide is `Event_Slide_Down`, run as an `InteractEvent` (23:23:00.0 to 23:23:05.5, camera type 0 -> 2
-> 0). An event running means the bridge calls it a real scene: the camera glide stands down (`event_name() ~= nil`)
and the body is left to the loader.

The walk file (neck behind the eyes, per picture) `[measured, n=1]`:
- before: 18.8 to 19.0 cm behind;
- the picture the flag comes up: 6.4 cm, the next: -0.6 cm (the neck IN FRONT of the eyes), and -0.4 to -2.2 cm for
  about 0.35 s: the view at or behind the neck, which is "the body seen from behind";
- then the event's own move takes it to 44 cm behind over half a second, steady through the slide.
- the end (23:23:05.5): 16 -> 5.6 -> 13 cm, one picture; small next to the start.

Why `[inferred-static]`: the same as the running stop (2026-11-26f): while the loader's cutscene flag is up it takes
the body's placing away (centre offset 0), so the body snaps to where the game has it, under the eyes. The blip fix
only keeps the placing when NO event runs; the slide has one.

Fix ideas, none built (row RE8-098, `MODEL: FABLE`): (a) ease the body's place from where it was to the loader's 0
over about 0.3 s when an event starts, instead of the snap; (b) count movement events (the player's own animation is
an `Event_Slide*` / vault / climb one, hands off, no story scene) as play for the body's place and the glide. (a) is
general and touches no event's camera.

## 3. The vault flickers

No vault in this run (the trees logged: a jump down, the slide, crouching, two story scenes). The row's state stands:
the coat frame mid-vault, the vault's end turning the view about 10 degrees in one picture.

## 4. Closing the game

`FindWindow("via")` found no window tonight; the process's own main window handle took the close message and the
game left in 13 s (KNOWN.md updated).
