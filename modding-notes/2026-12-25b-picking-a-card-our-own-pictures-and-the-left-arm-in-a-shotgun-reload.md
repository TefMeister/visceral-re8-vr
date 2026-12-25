# 2026-12-25b: picking a card, our own pictures on the cards, the left arm in a shotgun's own reload

Written while another session held the PC's one running game. **Nothing here has run in the game yet.** Everything is built into the next
build (b311) and passes the no-game tests `[compile-verified 2026-12-25]`. The first run's order is at the end.

## 1. RE8-246 T4: the pick

B held opens the cards; the way the right hand moves from where the hold began lights one of the four (`tabletmath.h`: nothing inside 4 cm,
kept lit until back inside 3 cm, 1 cm across a border before it changes); the lit one comes 3 cm nearer and grows by 15 % in 0.10 s with a
tick. B let go takes that quick slot's weapon by the holsters' own route (`holsters::take`; the weapon already in hand is put away instead).
Nothing lit, or closed by a film, a game screen or a load: nothing is taken. An empty slot's card is smaller and cannot be lit. The cards do
not open while a hand is off the gun for its reload. Tests: `native/tests/tablettest.cpp` (16 checks), by robot `playround.py tabletpick`.

## 2. RE8-246 T3: each weapon its own card

- The reader's note `2026-12-25-reader-our-own-picture-on-a-weapon-card.md` (folded into the dossier 2026-12-25, full text in git) has the file kinds and the risk. One piece per
  weapon, made the first time the weapon is in a quick slot and kept; no picture is ever swapped on a piece (`poolshow.cpp`, `card()`).
- `tablets.txt` switches it on: `cardmesh <square>` and one `card<item number> <name>` line per weapon. Without those lines everything is as in
  T2, so b311 looks as b310 until the pictures are proven.
- 18 files pairs in `models/cards/`: 16 weapons, the empty card, the sheet ("What will it be, Ethan?"). Knife, LEMI and M1897 have their drawing, the
  other 13 only their name until they are drawn. Made by `tools/art/card_pictures.py` and `card_files.py`; each read back within 0.4 of 255.
- The knife's item number is 2292458104 (the left slot in the log of 2026-12-25). The throwables have no card yet: which of the four is the pipe bomb
  and which the mine is not written down anywhere; ask the game for their names.
- Not in `tools/files.txt` yet: they go on the list when the run shows them. For the run they are copied by hand and must lie in
  `natives/stm/visceral` BEFORE the game starts.
- The four unused "lit frame" pieces are gone (T4 lights a card by moving it).

## 3. RE8-268 / F-592: the left arm

The reader's note `2026-12-25-reader-f592-the-left-hand-after-the-wall.md` (folded into the dossier 2026-12-25, full text in git) disproves "another part writes the hand after the
wall" for the 196 pictures. Two causes, both in what the wall READ:

1. Past the arm's reach the wall read the hand up to 32 cm short of the drawn one (the rubber arm is written after it).
2. While a shotgun reloads by itself (a tap of B, an empty trigger pull) the loader puts the left hand where the reload motion has it against the gun, and
   finds that place through the very question our `nodock.cpp` answers with "at the feet". So the arm points at the feet for about 3 s. I read the loader's
   source at the installed commit: while `m_is_reloading`, `lh_pos = lh_grip_position`, built from that answer `[inferred-static]`.

Cure in the build: the wall adds the rubber arm's shift, stands down when another part holds a hand or the game reloads, and counts misses against the hand's own
target; `nodock` lets go during the game's own reload. `reloadarm.py` shows both sides in one run: the robot's word `reloadarm:0` puts the old way back.

**For Tefa to choose after seeing it:** during that reload the left hand follows the reload motion on the gun (as built), or stays on the controller.

## 4. The first run, in this order

1. Before the start: `probe.py in`; `models/cards/*` and the reader's `t_*` test files into `natives/stm/visceral`; `build.sh --install` (it also sets the loose-file loader on).
2. `breechround.py handcannon`, `gm79`, `wolfsbane` with pictures; `playround.py bombhip 1042576120` first of the playrounds.
3. `reloadarm.py <pictures>`: PASS = the cause as read and the cure works.
4. `playround.py tabletpick <pictures>`, then `cardlook.py <pictures>`; blank cards: `cardlook.py <pictures> why`; shown: `glow`.
5. The SA-110's zones, `reloadsuite.sh <out> short`.
