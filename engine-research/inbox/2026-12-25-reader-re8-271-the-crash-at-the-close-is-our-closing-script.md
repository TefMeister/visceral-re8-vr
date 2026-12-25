# RE8-271 / F-661 (and RE8-214 / F-500): the crash at the close is our own closing script asking the wrong window (reader, 2026-12-25)

**Whose: ours, but not the mod's.** `tools/close-game.ps1` closes "the process's main window". With the pretend headset Windows gives that name
to the headset's PREVIEW window, not to the game. So the preview is closed, the VR session ends inside a running game, REFramework gives the game a window
of 0 x 0, and the game crashes on it. That crash is what ended the game each time. `visceral_re8.dll` has no part in it.

Cure: `staging/visceral-re8-vr/reader-2026-12-25/`, `python apply.py close <rebuild2 folder> --write`. Not yet tried on the game.

## The proof

1. Looked at in the running game (only looked): two visible windows, class `OpenXR Simulator` and class `via` ("Resident Evil Village").
   `MainWindowHandle` = the first `[measured, n=1]`; the route's KNOWN.md had it already ("the process's main window is the PREVIEW, not the game").
2. The pretend headset's log of five of today's crashing runs ends the same: `STOPPING`, `WndProc: WM_CLOSE received`, `IDLE`, `EXITING` `[measured, n=5]`.
3. REFramework's log, the run that ended 21:23: 09.264 session STOPPING; 09.266 the picture resized to 1152 x 1267; 09.343 resized to **0 x 0**; 09.354 crash.
4. The dump: access violation reading address 0 at `re8.exe+0x4BCD803`, on the game's own drawing thread. The call before it (from `+0x49ADD48`) hands over an
   object just made; it is null. Reading: a picture of 0 x 0 cannot be made, and the game does not check `[inferred-static]`.
   Return addresses: re8 `49ADD4D`, `4BEB0F9`, `49E8123`, `71C11B7`, dinput8 (REFramework) `B7855`, re8 `4155D34`, `4157DCC`, `4157F49`, `425DBC5`. Nothing of
   `visceral_re8.dll` anywhere on that stack `[measured]`. Our source has no thread of its own and nothing that runs at the unload (searched).
5. REFramework's source of this very version (22c713ce), `VR::on_view_get_size`: when the headset is no longer active it writes a remembered size back
   and forgets it; the next call uses it again without asking whether there is one. The newest version on GitHub has the same lines today. That this is
   where the 0 x 0 comes from is `[inferred-static]`.
6. A stand-in program with the same two windows: the old way of asking ends it with -1073741819, the new way with 0 `[measured]`.

## Crashed against clean, every close since 2026-12-05 (Steam's exit codes with the shelved logs)

| closes | headset | session stopped | last picture size | exit |
| --- | --- | --- | --- | --- |
| 118 | pretend | yes | 0 x 0 | crash |
| 79 | pretend | no | kept | 0 |
| 5 | Quest 3 | no | kept | 0 |
| 1 | no log | | | 0 |
| 2 | pretend | no | kept | 1 and 143 (ended from outside) |

No exception to it `[measured]`. The build and off.txt do not matter: the same day has both kinds. The clean ones on the pretend headset end like a
close of the game's own window (it stops drawing, leaves about 12 s later). All 118 shelved dumps since then have this one address. A 119th came at 21:28 today.
Correction to `2026-12-20-gd-every-close-crashes-at-the-same-spot.md`: not every close; every close by this script on the pretend headset.

It began on 2026-12-05 because that is when the script was first used with the pretend headset. With a real headset there is no preview, so it asks the right window.

## Can it cost anything

- **Saves:** Village writes them while playing. Only a close in the very moment of a save could cut one, as with any crash `[inferred-static]`. The save files were not looked into.
- **Settings:** the game's config.ini is written about half a minute after the start, not at the close `[measured, n=2]`. REFramework saves its settings on asks of its own, not only at the end `[inferred-static]`.
- **Our plugin** writes nothing at the end.
- **What it does cost:** every such run is filed as "crashed", so a real crash can hide behind it, and each writes a dump. That ends with the cure.
- **The one real risk:** if the VR session ends in mid-play on a real headset (the streamer stops, the link breaks for good), the same REFramework lines run and the game
  could crash with everything since the last save `[hypothesis]`. In 125 shelved Quest 3 runs the session never stopped, so it has not been seen.

Five older dumps (2026-11-14 to 26, four addresses: 4151C23 twice, 415879C, 4B8EBE6, 432560F) are other crashes, not this one.

## The cure

- `close-game.ps1` asks the window of the class `via`. If there is none (2026-11-29, headset in use) it asks the main window, but never the preview: then it says so and
  leaves the game alone (exit 1).
- It now says how the game ended: `closed: clean`, or `closed: CRASHED ... (exit code ...)`. `close-game.sh` stays as it is.
- `tools/closetest.sh` tries it on the stand-in: two windows, only the game's under another class, only the preview, nothing running. All four pass.

**First run must show:** pretend headset, in play, `close-game.sh` says `closed: clean`, Steam's log says exit code 0, no new `reframework_crash.dmp`. If it says CRASHED with
the game's own window asked, this explanation is not the whole of it.

## For others

- The same way of closing is in Silent Hill 2's `dev-archive/tools/repro045.py` and the archived `re_takes.py` of RE2 and RE3. On the pretend headset it can close the preview there too `[hypothesis]`.
- Telling praydog about the forgotten size (`g_previous_size`) would be a public issue: Tefa's decision.
- Seen in Steam's cloud log: Village's cloud saves are switched off, with a standing conflict on three save files (local against cloud). Which side is the newer was not looked at: do not answer such a question of Steam's without checking.
