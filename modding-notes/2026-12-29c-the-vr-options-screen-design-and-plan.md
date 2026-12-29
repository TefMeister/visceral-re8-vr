# 2026-12-29c: the VR options screen (RE8-234): the design and the numbered plan (Build PC, Fable, /pd, no game)

Nothing here was run in the game. It is a design read off rebuild 2's own code (tablets.h, poolshow.h, cardnums.h, bbutton.h,
smoothgate.h, steadylight.h, haptics.cpp, re8_vr.lua) and off Tefa's words. The plan waits for Tefa's yes; nothing is built.

Pictures of what is meant (made by `dev-archive/rebuild2/tools/art/options_mock.py`, the weapon cards' own colours and lettering):
`pictures/2026-12-29c-options-mock-hands.jpg`, `pictures/2026-12-29c-options-mock-picture.jpg`.

## 1. What Tefa asked

- 2026-12-27: "this time please don't use Dukes own windows, use the one like you made for holsters on screen so we have all the
  freedom to design the layout"; asked back: "yes in the style of weapon cards".
- 2026-12-27: "in VR options we have to be able to set left and right hand smoothing strength ... on/off single hand weapon
  smoothing ... no crazy individual tuning per weapon options like b178 had"; smoothing "has to be optional".
- 2026-11-15 (still standing): a setting that is not built yet stays hidden until it works; three tabs then (Comfort and Controls,
  Game Settings, Graphics and Display) and the list of what he wants in each (note 2026-11-15).
- RE8-309: the menu dressed as something from the game (Village: the Duke's Emporium look). RE8-325: VR comfort options.
  RE8-354: later, a tab where players set their own holster zones.

## 2. What the weapon cards taught us (the limits the design stands on)

| Fact | Where | Tag |
| --- | --- | --- |
| A flat piece with our own picture can stand anywhere in the room, turned and sized freely, every frame | poolshow::panel(), tablets.cpp | [verified-live 2026-12-25, simulator, robot] |
| A piece is made once, its picture set once, then only shown, hidden, moved and sized; never a picture swapped | poolshow.h's rules | [verified-live 2026-12-25] |
| The cards' material cannot be see-through: no cut-out letters, no glass highlight laid over a row | number_model.py (Env_Emissive, 160 uses read) | [inferred-static] |
| A piece 1.5 mm in front of another does not flicker through it | cardnums.h AHEAD_M | [verified-live 2026-12-25, simulator] |
| Text is a picture made ahead on the PC (PIL, Georgia Italic) and turned into the game's picture format by our own script | card_pictures.py, card_files.py | [verified-live 2026-12-25] |
| Live numbers are possible only as a model with every digit as a part of its own, at most 96 parts a piece | cardnums.h, poolshow::PartSet | [verified-live 2026-12-25, simulator] |
| A button can be kept from the game while we use it, and handed back | bbutton.h (S_GAME_B) | [verified-live, robot] |
| Both sticks reach the game through OUR copy of the loader's script (set_AxisL / set_AxisR) | re8_vr.lua lines 275-292 | [inferred-static]: so they can be zeroed there the way B is |

## 3. The design

### 3.1 How a label and a slider are drawn

**Everything that moves is a flat piece moved or stretched; everything that is read is a baked picture.** No letters as models, no
picture swapped, no see-through material needed. That is exactly what the cards already do, so nothing new has to be proven in the
engine before the first row shows.

- **A row is a strip of its own** (one piece, about 44 x 4 cm): its picture holds the label, the small words under it, the scale with
  its tick marks, and for an on / off row the two words. The lit row comes 3 cm nearer and grows a little, with a tick in the hand:
  the lit weapon card's own move (tablets.h LIT_M, LIT_GROW, LIFT_S), so no highlight has to be painted over anything.
- **The slider's knob** is one small gold piece per row, moved along the baked scale. **The dark bar** from the scale's start to the
  knob is one flat ink-coloured piece per row, stretched in width (panel() takes a size per axis). Both stand 1.5 mm in front of
  their strip and ride it when it comes forward.
- **On / off (and later a choice of three)**: the same moved gold piece becomes the mark under the chosen word.
- **No live digits in the first build**: the scale's tick marks say the value (0 at the left end, a longer mark every five). If Tefa
  wants a number beside the knob, it is the cards' digit model again, one piece per row (20 parts each): a later step, not needed to
  use the screen.
- **The tabs** are small tiles above the rows (one piece each); the open tab's tile is the lit look and stands a little forward.
- **The sheet behind** is the cards' own backdrop piece, sized to the screen.
- **One settings table, read by both sides** (the way cardnumsmath.h is read by number_model.py): `optionslist.h` names every row
  (tab, label, small words, kind, lowest, highest, step, which file and which line of it, the number it has with no file). The
  picture maker (`tools/art/options_pictures.py`) bakes one strip per row from it; the code places knob and bar from the same
  numbers. A new setting = one line in the table + one run of the maker. A row marked `hidden` gets no strip (Tefa 2026-11-15).

Count for the first build: 8 strips, 2 tab tiles, 4 knobs, 4 bars (only the open tab's four rows show at once), the backdrop reused.
Pictures: 8 strips of 1024 x 1024 (squeezed, as the cards are) and two small ones: about 12 MB of picture memory.
`[hypothesis]` that a 44 cm strip's lettering stays sharp from a squeezed square picture: step 3 of the plan looks at it first.

### 3.2 Where it stands and how big

A room screen: it stays put where it opened and does not follow the head (Tefa's own word for the cards). It opens 75 cm in front of
the head, its middle 15 cm under eye height, facing the head. **Wider than tall** (about 52 x 36 cm; Tefa's rule for everything read in
the headset). The labels' capitals are about 1.5 cm tall: a little over one degree at that distance. `[hypothesis]` readable on the
Quest 3; step 3 checks it on the pretend headset's picture and Tefa judges it in his wear.

### 3.3 How it opens (ONE question for Tefa, section 6)

Two ways; the plan builds the first and falls back to the second if the game refuses.
- **(a) Out of the pause menu, recommended.** With the game's pause menu up, Y opens our screen in front of it; B closes it back to
  the pause menu. The game is stopped, so nothing can bite while a slider is tuned, and it is where a player looks for options.
  `[hypothesis]`, two things not known: that our pieces are drawn and our frame steps run while the game is paused, and that Y is
  free in the pause menu. One short robot run answers both (plan step 5).
- **(b) In play:** both sticks pressed in together for half a second opens it, the same again or B closes it. Works by what is already
  proven (the cards open in play), but the game goes on around the player.

### 3.4 How it is steered

Sticks, as b178's screen was (Tefa knew that one): **right stick up / down = the row; right stick left / right = change the value**
(one step a push, held = steps repeat); **A = on / off; left stick left / right = the next tab; B = close.** Every step ticks in the
right hand. While it is open the game sees neither stick, nor A, nor B (zeroed in our copy of the loader's script, by a bridge slot,
the way B already is). Not in the first build, on the ideas side if Tefa wants it: grabbing the knob with the hand.

### 3.5 How a change is kept

The screen only writes the settings files the parts already read again by themselves (smooth.txt every 2 s, steadylight.txt every 2 s,
rumble.txt when it changes): no part is touched to make a row work. A file is written half a second after the last change, whole, to
a spare name first and then swapped in, so a part never reads half a file. On opening, every row's value is read from its file.

**Which step runs last (Lanes §11):** the screen writes the file (step 1 of 3); the part reads the file (step 2); the part uses the
number each frame (step 3). The screen is upstream of the decision. It proves its own effect: after each write the log says the row,
the old and the new number, and the state file carries them; the part's own log line ("smoothgate: smooth.txt: the right hand 6.0 ...")
must follow within 2 s. A robot check can tell "written but not taken" from "taken".

### 3.6 The first list (only what works in rebuild 2 today)

| Tab | Row | Kind | File, line | Now |
| --- | --- | --- | --- | --- |
| Hands and guns | Right hand smoothing | 0 to 10 (0 = off) | smooth.txt `right` | 4 |
| Hands and guns | Left hand smoothing | 0 to 10 (0 = off) | smooth.txt `left` | 4 |
| Hands and guns | Pistols and revolvers smoothed | on / off | smooth.txt `single` | on |
| Hands and guns | Rumble strength | 0 to 1.5 in tenths (0 = none) | rumble.txt | 0.8 |
| Picture | Steady brightness | on / off | steadylight.txt `hold` | on |
| Picture | Brightness | 11 steps, right = brighter (the file's `ev` runs the other way) | steadylight.txt `ev` | 6.4 |
| Picture | Contrast | 0.8 to 1.6 in tenths | steadylight.txt `contrast` | 1.2 |
| Picture | The game's colour tint | on / off | steadylight.txt `grading` | off |

That gives RE8-344 its three settings with a plain OFF each. Melee, throwables and bare hands stay raw whatever the sliders say (the
rule is inside the smoothing, not on the screen).

**Comfort (RE8-325) is the third tab; it appears with its first working row.** From Tefa's list of 2026-11-15, what each needs in
rebuild 2 (none is built here, each is a small job of its own with its own ID when it is taken):

| Row | Needs |
| --- | --- |
| Snap turn on / off and its degrees | find the loader's own setting and write it from our row `[not checked]` |
| Movement vignette + strength | build (a darkening at the eye edges while moving or turning) |
| Seated / standing | the holster zones' sitting offset + height and recentre on change |
| Head bobbing on / off | find the game's walk shake in rebuild 2 `[not checked]` |
| Snap turn on enemy grabs (1/4, 1/2, at once) | find the grab moment |
| Recoil strength | kick.json has keys per frame; one strength number over them, read live |
| Reloading immersive / automatic | the automatic mode does not exist in rebuild 2 |
| Hands and body on / off | the draw switches + a cutscene reading |
| The game's own weapon cross off (RE8-343) | the game's own setting, written from the mod |

Decoupled pitch is not a row: it is always on (Tefa's rule for every game).

### 3.7 The look (RE8-309)

The cards' look IS the Emporium look (sand cards, gold frames, dark brown ink, Georgia Italic: taken from the old options Emporium
on 2026-12-25), so the screen is dressed as the Duke's without using one of his windows. Tabs "like the Duke's shop": the tab tiles.
Any wording to the player says Ethan, never "stranger" (Tefa 2026-12-25).

### 3.8 The code's shape

New files, each small: `optionslist.h` (the table), `optionsmath.h` (stepping, where knob and bar stand, self-tested with no game),
`optionsfile.cpp` (read and write the three files), `options.cpp / .h` (open, steer, place the pieces, state for the robot).
poolshow.cpp (323 lines) gets a range of named pieces; re8_vr.lua gets the one slot that zeroes sticks, A and B. Switch "options" in
off.txt. A robot check `optround.py`: open, step to a row, change it, read the file, read the part's log line, close.

## 4. The numbered plan (for Tefa's yes)

Each step is built, then checked by the robot on the pretend headset before the next; `testq.py need` after each build.

1. **The table and the pictures** (no game): optionslist.h, options_pictures.py, the 8 strips, 2 tiles, knob and bar as game files;
   optionsmath.h with its self-test in build.sh.
2. **The files** (no game): optionsfile.cpp reads and writes smooth.txt, rumble.txt, steadylight.txt; self-test: write, read back,
   the comment lines kept.
3. **The screen stands** (robot): a test line shows it in front of the head; a picture from the pretend headset: is the lettering
   sharp, is anything flickering, is it the size meant. The size and distance are tuned here.
4. **Steering** (robot): sticks, A and B kept from the game while it is open; the lit row comes forward; knob and bar follow the
   value; the tab change. In play first (way b), because that is proven ground.
5. **Out of the pause menu** (robot): does it draw and step while the game is paused, is Y free there. Yes: way (a) becomes the way
   in. No: way (b) stays, and the note says why.
6. **Changes are kept and taken** (robot): optround.py on every row of both tabs: the file changes, the part's log line follows.
7. **The full robot round once, then Tefa's wear**: one look at reading it, steering it, and smoothing OFF against ON on a rifle.
8. **After his word:** the comfort rows one at a time (each its own ID), then RE8-354's holster tab when the mod is closer to done.

MODEL: OPUS for steps 1 to 7 (code from a settled plan); FABLE only if step 5's pause check turns up something nobody wrote down.

## 5. Not established

- Whether our pieces draw while the game is paused (step 5).
- Whether zeroing the sticks in the script is enough to keep the pause menu or the player from moving (step 4 measures against a
  run with no input).
- Whether a squeezed square picture keeps a wide strip's lettering sharp (step 3); the fallback is two half strips side by side.
- rumble.txt is read "when it changes" by my reading of haptics.cpp lines 24 to 33 `[inferred-static]`.

## 6. Asked of Tefa (one yes, three small choices)

1. The plan above: yes?
2. The way in: out of the pause menu with Y (game stopped), or in play with both sticks pressed in?
3. Steering by the sticks as b178 had it: fine for the first build?
4. The two tabs' names and rows as in the pictures: anything to add or rename before the pictures are baked?

## 7. Tefa's answers the same day, and the design changed by them (2026-12-29 11:5x; this section wins over 3.1, 3.3, 3.4, 3.6 and the pictures named at the top)

Tefa, word for word: "2 looks really good! 6 please add those as options too, melee, throwables and also bare hands, all with a
saparate on/off 9 yes 10 yes Y please 11 can you change the design to be like the game's own options menu, things listed on the left
and settings on the right, no 3 tabs and all that, just made to look like the Duke's emporium colours and font. that will give us much
more flexibility to add what is needed with plenty of space for everything. the desing, please make it so that the design itself can be
changed, i mean the Duke's emporium style background, i think i wanna mess around with it a little more to add more little details and
engravings and stuff to it to make it look even more exquisite."

New pictures: `pictures/2026-12-29c-options-mock2-smoothing.jpg`, `pictures/2026-12-29c-options-mock2-brightness.jpg` (the first two
are taken out).

- **The plan: yes.** **The way in: Y in the pause menu** (still to be proven by plan step 5; way (b) stays the fallback).
- **The layout: a list on the left, its settings on the right, no tabs.** Each list entry is a small plate of its own (lit = forward,
  like a row); the right side shows the lit entry's rows, at most seven; an entry with more is two entries. A new group of settings is
  one more line in the list, a new setting one more strip: nothing else moves. About 60 x 37 cm, still wider than tall.
- **Steering for it:** left stick up / down = the list; right stick up / down = the setting, left / right = change it; A = on / off;
  B = back to the pause menu. (No "step into the right side" needed: each stick owns one side.) Tefa did not answer the sticks
  question in so many words; this is the same idea carried to his layout, to be judged in his wear.
- **RE8-359, three more smoothing rows, each on / off: melee weapons, throwables, bare hands.** They start OFF (raw), which is how
  the mod behaves today and what Tefa's rule of 2026-11-02 says; ON is the player's own choice. This is a change in the smoothing
  itself, not only on the screen: smoothmath.h answers 0 with no real gun in hand, and the left hand has no filter at all when it is
  free. To build: smooth.txt lines `melee 0|1`, `throw 0|1`, `bare 0|1`; Settings and Now get the three kinds; with one ON the right
  hand's strength is used for the right hand and the left hand's for a free left hand (bare hands = both hands, so the left
  controller needs its filter outside steering too: lua/visceral_re8_steer.lua has it only while steering). `[inferred-static]`
  My pick, not Tefa's words: the strength is the hand's own slider, no separate number; the PREFERENCES note "melee gets light
  smoothing" (said for SH2) is not carried here unasked.
- **RE8-360, the look is picture files Tefa can paint on.** Folder `dev-archive/rebuild2/tools/art/options_skin/`: `sheet.png` (the
  whole background), `entry.png` / `entry_lit.png` (a line of the list), `row.png` / `row_lit.png` (a setting's strip), `knob.png`.
  The maker draws the lettering, scales and marks over them and bakes the game's files; a repainted picture needs one run of the
  maker (a Desktop shortcut when it exists) and a game restart, because a piece's picture is set once. Rules for painting: keep each
  file's size; leave the lettering's places calm (the maker will print a guide picture showing where the words and scales land);
  no see-through areas except the knob. The sheet is one piece of its own behind everything, so engravings on it cost nothing.
  `[hypothesis]` a 2000 x 1240 sheet squeezed into a 2048 square picture keeps fine engraving lines: plan step 3 looks at it.
- **The list now:** Hand smoothing (right, left, pistols and revolvers, melee weapons, throwables, bare hands), Rumble (strength),
  Brightness and colour (steady brightness, brightness, contrast, the game's colour tint). Comfort appears with its first working row.

**The plan's steps as they stand:** 1 the table, the skin folder and the maker (with the guide picture); 2 the files; 2b RE8-359 in
the smoothing (smoothmath's self-test plays the three new kinds; no game); 3 the screen stands; 4 steering in play; 5 Y in the pause
menu; 6 kept and taken; 7 the full robot round, then Tefa's wear; 8 the comfort rows, later RE8-354. MODEL: OPUS.
