# 2026-12-25 reader: RE8-246, the ammo as live numbers on the weapon cards: the code and the files

By the background reader of the 2026-12-25 live session. No game was run or touched, nothing installed, nothing committed.
Decided by Tefa today: "add the ammo please that's a nice touch"; later: "this would mean we need 8 cards in total with long B press -
4 for guns and 4 for bomb, mine, knife and med drink". Known from the run of b311 at 20:22 (simulator, the live session's own
report): our card pictures show on the first try, the glow works at 0 / 5 / 25 `[reported]`.

Code and files: `staging/visceral-re8-vr/reader-2026-12-25/cardnums/`, put in by `apply.py cardnums <rebuild2 folder> --write` beside it.
Previews: `look-lemi-10-plus-30.png`, `look-eight-cards.png` there (put together from the finished digit sheet, not game pictures).

State: `[compile-verified]` the whole plugin builds and links with it on a copy of the working tree at b312.
`[verified-numerically]` `cardnumstest`: 1,019 checks, 0 failed; five deliberate breaks each fail it. **Never run in the game.**

## 1. See-through or a strip: a STRIP

The card's material (`Env_Emissive.mmtr`) has no see-through picture slot and its flags are "casts no shadow" and "uses glow" only; of its 160
uses in the game's own material files none has alpha test `[measured]`. So each card has a flat patch of one colour where the numbers
stand, softly running into the paper, and the digits stand on the same colour. In the finished, compressed pictures the two are the same
to within 2 of 255 `[measured]`. **The digits and the cards must have the same glow** (`card_files.py --glow`, both 1.0 now): change one, change both.

## 2. Not a pool of tiles: ONE small model per card with every digit in every place as its own part

`cardnums.mesh` is ours: a flat square of the card's size with 93 parts (ten digits in each of six places round the "+", the "+", a dash for
"not known" on each side, and a count alone in the middle). A number = which parts are drawn. One piece per card, one material, set once.

- Our own `.mesh` stands ready on a made piece: the GM 79's spent shell, log 2026-12-25 20:19:40 `[measured, log]`.
- `setPartsEnable` works on a made piece: the magazine copies in `pool.cpp` do it daily. It is not `setMaterialsEnable`, the call that
  made pieces vanish.
- The part number is the group number written in the file, not its order (W870: groups 0,1,2,3,50; its shell is part 50) `[measured]`.
- The game's own models have up to 246 parts, numbers up to 255 `[measured, 5,390 models]`.
- **New and unproven: many parts in OUR model** `[hypothesis]`. If it fails: the pool of ten tiles on `plane.mesh`, 50 to 80 pieces at
  about 0.3 s each.

## 3. What it does

| kind | shown | for |
| --- | --- | --- |
| `GUN` | rounds in the gun + rounds in the case | guns |
| `COUNT` | one number, 0 too | pipe bomb, mine, med drink |
| `NONE` | nothing | knife |
| `BY_ITEM` | asked of the item (gun / melee / anything else) | today's four quick slots |

- It takes a list "which item, which kind", up to 8 (`cardnums::Card`); it knows nothing of quick slots. `tablets.cpp` hands it today's
  four with `BY_ITEM`. For the eight: a longer list and `cardnums::frame(list, 8, g_open)`; card `i` calls `cardnums::show(i, ...)` with its own
  place, turn and size. For bomb, mine and med say `COUNT`: `BY_ITEM` shows nothing for an item the case no longer holds, `COUNT` shows 0.
- The same reads as the gun in hand, for any item of the case: `ammo::loaded_in(item)`, `ammo::carried_for(item)`; the item comes from
  `gunpick::item_in_case(number)`. That they work on a gun that is not in hand: `getBulletItemID` and `get_work` already do in
  `gunpick.cpp`; `get_includeStackSize` there is `[hypothesis]`.
- Read at the opening and every 0.5 s while open, never while closed. Above 999: 999. One number not known: a dash; both: no line.
- The digits ride with their card: same place (1.5 mm in front), turn and size, so the lit card carries them. `flick 14 0.18` in
  `tablets.txt` is the THUMB's flick off B (`bbutton::thumb_deg`), it does not turn the cards `[measured, source]`.
- Numbers stand only on a card with our own picture, never on the plain parchment. Switch `cardnums` in off.txt.

## 4. New cards, and where they sit

Pipe Bomb, Mine, Flash Grenade, Hand Grenade, First Aid Med, Med Injector: name only so far, no drawing. The names of the name-only
cards moved to the line above the numbers. `card_empty`, `card_knife`, `card_sheet` are byte for byte what is installed.
`tools/files.txt` gets all cards (none were listed there; 51 lines) `[measured]`. `card_pictures.py --lines` prints the new
`card<number> <name>` lines for `tablets.txt`, which is a "keep" file: **they must be put into the game folder's copy by hand.**
`cardlook.py` counts cards from piece 7 on: the number pieces (31 to 38) are now among them.

## 5. What the first run must show

1. Log: `poolshow: panel 31 is ready (visceral/cardnums.mesh ...)`, to 34. A quick look with no gun: `mesh visceral/cardnums.mesh`,
   `mat visceral/cardnums.mdf2`, `show 1` in `tablets.txt` must show all digits on top of each other.
2. At each opening one line `cardnums: <item> (LEMI) 10 + 30, ...`, then `cardnums: the gun in hand says the same: 10 + 30`. A warning
   `the gun in hand says ..., its card ...` = the read of an item is wrong.
3. On the picture: the right digits, no digit on top of another (= the parts are not switched), no edge of the patch in a dark and
   in a bright room, no flicker between digits and card.
4. Fire three rounds, open again: the left number is three lower. The lit card carries its numbers. The knife has none.
