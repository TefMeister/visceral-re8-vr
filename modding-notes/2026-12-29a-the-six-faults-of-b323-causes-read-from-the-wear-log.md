# 2026-12-29a: the six faults of b323, their causes read from the wear's own log

Build PC, night, /pd. Tefa asked at 02:58: "if you can do any work on the village, please do so after sh2 session finishes and
shut down the pc". The run read here: Tefa's b323 wear, 2026-12-27 22:59 to 23:38 (framework log, walkrec, the files as they lie in
the game folder). Tefa's words are in note 2026-12-27c.

## 1. Causes

| fault | cause | tag |
| --- | --- | --- |
| F-727 / RE8-350, wrong sub weapons at the holsters | the game folder still held the FIRST GUESS of `second_items.txt` (2026-12-25: left shoulder knife, right hip bomb, right shoulder mine). Tefa's answer (knife right hip, bomb right shoulder, mine left shoulder) went into the source copy on 2026-12-26, but the file is marked `keep` in files.txt, so `install.sh` never put it in. The log's start lines name the old three. The right hip gave nothing because it asked for a pipe bomb and the case held none | `[measured 2026-12-29, the installed file and the run's log]` |
| the same fault, three more files | `shells.txt` (no line for the two shells, RE8-296), `breech.txt` (no palm lines), `tablets.txt` (no eight-card layout) in the game folder are also untouched older defaults | `[measured 2026-12-29]` |
| F-724 / RE8-347, B and the last shot start the M1897's own reload | `reload.cpp` hands `reloadhook::block` a yes only for magazine guns and for the guns that open to load; the pump shotguns (rounds, pump) are never in it. Log: last shot 23:04:42, "the game's own reload plays" 23:04:46 | `[measured 2026-12-29, the code and the log]` |
| F-728 / RE8-351, the med drinks itself | the RG press at the right back spot presses the game's heal button at once (`heal::ask`); it is the press, not the letting go. Log 23:08:16.377 pressed, 23:08:21.392 "drunk: 1 before, 0 now" | `[measured 2026-12-29, the code and the log]` |
| F-729 / RE8-352, a long press with a gun in hand only puts it away | `holsters.cpp` `means_of()` answers "one meaning" when the spot's own gun is in hand, so the gun goes away at the press and the hold is never waited for | `[measured 2026-12-29, the code and the log]` |
| F-725 / RE8-348, the M1897's "hammer mechanism" | the hand's pull IS read (pump back 86 to 100 % in the log). The gun has the joints Reload_Slider, Bolt, Carrier, Hammer (child of Carrier), Trigger. We move the first two, by place only; Carrier and Hammer are left to the game's after-shot motion. Tefa said "hammer mechanism", the board row had turned it into "pump" | `[hypothesis]`: needs the joints' numbers over the game's own pump motion |
| F-726 / RE8-349, the left hand will not dock at the LEMI | the magazine's zone stood 7 cm beside the gun, where b178 had put it for the CONTROLLER; zones are measured from the drawn palm since F-504 and nobody moved it: see section 2 | `[measured 2026-12-29, the walk file of the run]` |

"Only a med bottle at both shoulders": the log has no med at a shoulder. **Drawn with EMPTY hands the knife comes out and is gone again after
one frame** `[measured 2026-12-29, 3 of 3, the walk file: the weapon flag is up for 13 ms at 23:07:15.137, 23:07:20.674 and 23:07:58.662, each
18 ms after the holster asked for it]`. Drawn over something already in the hand (the shotgun, the mine) it stays, from the same spot with the
same held grip `[measured, the wear's other draws from 23:17:41 on]`; a mine drawn with empty hands and the grip held stays too. What takes the
knife away again is not known yet: section 3.

## 2. F-726, the cause and the fix

- Tefa pressed LG 46 times with the LEMI in hand and the magazine IN, mostly with the palm under the handle, 14 to 20 cm below the gun's
  middle `[measured 2026-12-29, walk-20261227-230015.csv]`. The magazine's zone (4.6 cm) stood 7 cm to the gun's RIGHT: 0 of the 46
  were in it, 4 took the slide.
- That place came from b178, made for the controller (note 2026-11-04). F-504 (2026-12-21) made every zone be measured from the drawn
  PALM; this zone was not moved with it.
- Two smaller ones of the same family: the LEMI's learned "mag" hold parks the hand 12 cm beside the gun, and the two-handed zone (magazine
  out) hung from the wrist, not from the palm (4.7 cm further along the hand's own x).
- Disproved on the way: the hand wall pushing the hand off the zone (its pushes were 3 cm at most), and "the magazine is out" as the main case
  (it was only ever out for about 2 seconds at a time).

**The fix, with Tefa's wish RE8-353** `[compile-verified 2026-12-29; not run]`: one tall zone (13 cm long, 9 cm big) under the handle, the same whether
the magazine is in or out; docked there with the magazine in, the hand is DRAWN in the two-handed grip while it holds the magazine
(`leftgrip::masked()`); B from there takes the magazine out with the hand gliding to it; after a magazine goes in the hand rides in with it
and stays on when LG is held, else it glides back. Of the 46 recorded presses the new zone would have caught about 20; many of the others were
searching presses far from the gun. The old behaviour: `magfollow` in off.txt. Pose for Tefa to make: "LEMI @ front grip" (until then the
"magazine" one is worn there).

## 3. The knife out of empty hands: open

To be measured on the pretend headset: the same draw with the grip kept shut and let go, with the aim handed to the game and held back, and what
the weapon change holds in the frames after it.
