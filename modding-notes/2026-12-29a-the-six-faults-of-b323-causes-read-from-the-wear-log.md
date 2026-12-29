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
| F-726 / RE8-349, the left hand will not dock at the LEMI with the magazine out | not settled: see section 2 | |

"Only a med bottle at both shoulders": the log has no med at a shoulder; RG held at the left shoulder asked for the knife twice (23:07:15,
23:07:20) and nothing was seen to arrive `[measured]`; why is not known.

## 2. F-726, what is known so far

- The LEMI wears no two-handed hold with the magazine IN (Tefa 2026-12-01: "so only hand on mag remains"); with it OUT the hold is the
  two-handed grip (`griprules.h`), and its zone is 7 cm big.
- `leftgrip.cpp` `nearest()` puts that zone's middle at the kept hold's place, which is where the WRIST's target sits, but measures the
  hand by its PALM (`zone_hand()`, since F-504). The palm is several cm ahead of the wrist, so a hand laid on the grip as the hold wants
  it stands with its palm outside the middle `[inferred-static 2026-12-29]`.
- In the wear the magazine was only ever out for about 2 seconds at a time (23:10:43 to 23:10:46, 23:12:42 to 23:12:44); most of Tefa's
  LG presses near the gun came with the magazine IN, when the hold wanted is the magazine's bottom, in a zone of 4.6 cm `[measured 2026-12-29, the log]`.
  Both have to be looked at.
