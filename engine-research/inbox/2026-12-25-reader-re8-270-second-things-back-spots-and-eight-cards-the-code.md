# RE8-270: a second thing in three holsters, two spots on the back, eight cards: the code (reader, 2026-12-25)

Where: `staging/visceral-re8-vr/reader-2026-12-25/`, part `second` of `apply.py`, files in `second/`. Made against the working tree with
cardnums in (b314). It refuses to write if one of the six files it replaces has changed since, and says "already in" the second time.

    python apply.py second <rebuild2 folder> --write

16 files changed, 13 new, 6 replaced (holsters.h/.cpp, tablets.h/.cpp, tabletmath.h, tablettest.cpp). The plugin and the two scripts belong
together: the bridge has one slot more (67 = a button pressed for the player, count 68).

Checked on a copy: the plugin builds; holstertest 64 (new), tablettest 191 (was 16), cardnumstest 1019, breechtest 82, magroundstest 56,
gunsoundstest 141, mathtest: none failed; `luac -p` clean on the scripts; the build's scans for joint setters, BeginRendering and 800 lines
clean `[compile-verified]`. Five breaks made on purpose each fail their test `[measured]`. walltest and fingertest were not built.
NOTHING of this has run in the game.

## What it does

- **Three holsters, two meanings** (`holstermath.h`). RG let go before 0.35 s, or the hand out of the spot with RG down = the main weapon.
  Still in the spot at 0.35 s = the second thing, with a stronger tick. A spot whose main weapon IS the second thing, or whose main or second is
  in the hand, has one meaning: it acts at the press as today, no waiting. After a hitch over 0.35 s with the grip already up: the main weapon.
  The left hip never has a second.
- **`second_items.txt`**: a spot and a word a line (knife pipebomb mine flash grenade med none). First guess as you gave it. Read live.
- **Never aim**: `aim_back()` stays on from before the press, through the waiting, until a gun is really drawn.
- **Back spots** (`backspots.h`, `backspots.txt`): right back = med drink by RG; left back = journal by RG or LG, whichever hand is there.
  The left hand's stands down in the ammo pouch and while the robot holds that hand. Both have rows in EVP's Holsters tab by themselves (the
  tab lists every `holster.<spot>_right` the bridge offers `[inferred-static]`).
- **Places**: 22 cm to the side, 62 down, 30 behind, 15 big. Height and depth are the old build's drink spot (Tefa, 2026-10-31: worn, works);
  the 22 cm is what Silent Hill 2 came to with two spots there (at 12 cm the map came out of the medicine one) `[reported]`.
- **Eight cards** (`tabletmath.h`): `layout ring` (default), `rows`, `four` in tablets.txt; picture `second/look-two-layouts.png`. Ring: the
  guns stay in the corners where the hand knows them, bomb right, mine left, knife up, drink down, middle empty; 44 x 56 cm; the closest
  two directions are 37 degrees apart. Rows: 58 x 39 cm, closest two 29 degrees `[verified-numerically]`. A thing you have none of keeps a small card and
  cannot be lit. An installed tablets.txt is a "keep" file and stays as it is: without the new lines the ring and its sizes count.
- **`THROWABLE[]`** is now `thingslist.h`: mine, flash and hand grenade too, 17 item numbers, each worked out again from its name in the test.

Switches in off.txt: `seconditems`, `backspots`, `heal`, `cards8`.

## Found on the way

1. **The menu button does not open the journal today.** Any press is the PAUSE menu (`menubutton.cpp`, RE8-256) `[measured]`. The journal is a
   page of the game's map screen (one screen, pages Binder and Map) `[measured in the files]`, opened by the pad's `CLeft` button, seen once to open the MAP
   `[verified-live 2026-11-15, simulator, n=1]`. So the left back spot presses `CLeft`. Which page comes up first, and which button turns it, is not in the files.
2. **The drink is the game's own heal button** (`RTrigTop`, praydog's way), not `requestUseItem`: a refused request wipes a waiting weapon change
   `[inferred-static]`, and the old build had to put the gun away and equip the bottle first "or the heal request is ignored" `[reported]`. Before it,
   the two checks are asked (`get_isMaxHealth`, `get_isQuickUseItemCommandAcceptable`); a no = one log line and a faint tick; "could not ask" = pressed all
   the same. 5 s later the log says whether the count went down.
3. **A fault in the tree, fixed in this version:** with the KNIFE in hand, a holster whose quick slot holds a bomb put the knife away instead of giving the bomb
   (`melee_back` asked only "not a gun") `[inferred-static]`.
4. **One piece stands in one place:** the knife in its quick slot and the knife's own card are the same picture. The four new cards have pieces of
   their own (`poolshow::more`), or one of the two would have been missing `[inferred-static]`.

## The left shoulder, plainly

Its quick slot holds the knife as the game sets it. Main and second are then both the knife, the spot has one meaning, and nothing changes. Only
when a gun is put into that quick slot in the game's case does short = that gun and hold = the knife. The knife no longer needs a slot to be drawn.
Until then the knife shows on two cards (its slot's and its own).

## What the first run must show (all by the robot; the log says each)

1. At each of the three spots: a tap, a pull out of the spot, a hold. Each press logs its time and how many cm the hand went. A slow pull that is still
   inside at 0.35 s gives the second thing (a spot is left at 1.4 x its size, 28 cm for a 20 cm spot): these numbers say whether a pull distance is needed.
2. Bomb and mine: drawn by a hold with RG kept down for 2 s: no aim, no throw; put away at the same spot by a tap and by a hold.
3. What the gun reader calls a mine in the hand: expected `ri3051...` `[hypothesis]`. If not, it is not known as a throwable: put it right before Tefa holds one.
4. Drink: hurt; at full health; with none. And whether the gun is back in the hand afterwards.
5. Left back with each hand: "a screen of the game is up ... s after the press", which page, and whether CLeft again closes it.
6. The eight cards: all lit once round, each taken, none missing with the knife in its slot; the frame time with up to eight pieces more (four cards, their numbers).

## Only Tefa can decide

- Which second thing sits where; whether 0.35 s feels right.
- The left shoulder's main weapon, if the knife is to be its second.
- Which hand for the left back spot, and where the two spots sit on the body.
- Ring or rows.
- Whether the map page is fine when "journal" is asked, if that is what opens.

## Not done

- The number on a card counts the copy shown. With two kinds of drink in the case the card shows the first kind's number, not the sum.
- RE8-233 (menu tap = map, hold = pause) stays a row of its own; it can use the same press (`padpress.h`).
