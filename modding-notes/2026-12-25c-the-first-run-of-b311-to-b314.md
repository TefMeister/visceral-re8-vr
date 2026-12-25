# 2026-12-25c: the first run of b311 to b314 on the simulator

`/lm`, Opus, pretend headset, save `church-lemi`, 20:17 onward. What `2026-12-25b` and `2026-12-25-guns-that-open-to-load` built, seen running.
Builds: b311 `(20:17)`, b312 `388159aa18f8` (20:38), b313 `9d5f03d893fb` (20:56), b314 `ee4ad06dba13` (21:05), b315 `8f8717255f58` (21:29), b316 `6e02f42c920e` (21:38).

## 1. What was seen working

| What | Test | Result |
| --- | --- | --- |
| RE8-224 Handcannon PZ | `breechround.py handcannon` | b311 9 of 10 (the fifth round never went in: a count fault), b312 **10 of 10** `[verified-live 2026-12-25, n=1]` |
| RE8-224 GM 79 | `breechround.py gm79` | b311 13 of 14 (the test aimed wrong), b312 **14 of 14** `[verified-live 2026-12-25, n=1]` |
| RE8-224 Wolfsbane | `breechround.py wolfsbane` | b311 10 of 10 `[verified-live 2026-12-25, n=1]` |
| RE8-268 the left arm in a shotgun's own reload | `reloadarm.py` | cure off: 1.34 m from the controller; on: 0.04 m, worst 0.16 `[verified-live 2026-12-25, n=1]`; F-592 closed |
| RE8-262 / F-607 the bomb | `playround.py bombhip 1042576120` | b313 12 of 12; RT held 1.2 to 2 s keeps it, let go throws after 0.25 to 0.4 s (3 of 3); the log line 0 times |
| RE8-246 the cards | `playround.py tabletpick`, `cardlook.py` | our own pictures show on the first try (unlike RE2, F-330); glow 0 / 5 / 25 works |
| RE8-246 the live numbers | `cardlook.py`, `cardcount.py` | b314: "LEMI 4 + 30" on the card, the gun in hand says the same; 9 + 23, three shots, 6 + 23 `[verified-live 2026-12-25, n=1]` |
| RE8-225 the magazine's look | `maglook.py` | every line, twice |
| RE8-226 the handling sounds | `soundround.py` | section 3 |

## 2. The spare rounds: a loose handful

Tefa: *"the bullets must sit somewhat messily inside the palm, not in a perfect parallel placement"*. `breechmath.h` `MESS`: each round its own small
turn and slide, fixed (nothing flickers) and counted from the little finger's end, so the rounds that stay keep the way they lie while others are
loaded. Neighbours in the row cross by 15 degrees at most; the third and the sixth lie on top. `palm_mess` 1 (0 = the old neat row). The bandaged left
palm is thicker: at 2.0 cm the rounds sank into the bandage, `palm_left_cm` 0.9 more frees them. Pictures: `palmlook.py`.

## 3. The sounds, measured without recording

`gameloud.ps1` reads the one number Windows keeps for the game's own sound (nothing recorded, no other program looked at); `soundround.py` prints it beside
every line of the mod. M1897, the room 0.03: the shot 0.34, the pump 0.09 back and 0.09 forward, our empty click 0.22, the game's own doubled pump
sounds kept quiet 2 + 2 `[measured 2026-12-25, n=1]`. Every sound the F2's bolt asks for (up, back, forward, down) and the LEMI's magazine (out, in) is
known by its gun. The click is louder than the pump: Tefa's ears decide. The F2's shot itself was not measured (its magazine was empty in the test).

`gunfoley` asked for the player's motion and weapon sounds once, at the change of player, before they were there, and never found them (b312). It
now asks once a second until both are found (b313: found 55 s after the start).

## 4. A trigger let go in the Duke's shop

`bombshop.py` opens the shop's own wall (`GUIShopBg`) by script where the robot stands: with the rule as built the bomb is THROWN behind the shop's screen
(a real fault). **The first cure did not work:** `re8_vr.lua`'s `last_shop_open_time` never sees the wall when a script opens it (it is a model, not a drawn
screen), and the passes of that run were false: the robot stood in the New Game film (section 7), where nothing can be thrown at all.
**The cure that works (b315): the game's own flag** `app.GUIManager.get_isEnableShopEventFlow`, together with "any screen is up"
(`exclusiveArrayLastIndex` > 0): `visceral_re8_throw.lua` `screen_open()`, and the same flag in `ready.cpp`. `bombshop.py` passes every line
`[verified-live 2026-12-25, n=1, simulator; the shop is a stand-in opened by script, the Duke's real shop has not been tried]`.
The wall has to be made in one frame and shown in a later one (0.6 s): both in one go threw inside the game.

## 5. Small things worth knowing

- `puppet.py tap <key> <s>` comes back only AFTER the release: a look "while held" needs `set rt=1` and `set rt=0`.
- `weapon_go()` in the aim script asked a thrown bomb's object for its name after it was gone: 53 internal errors in the log after one throw; it asks
  `get_Valid` first now (9 of another kind left in the b313 log, not looked at).
- A fresh magazine that is seated but not racked counts 0 in the game's own number, so the card says 0 too.
- **The game vanished at 20:34:26 and it was not our build:** Steam's `logs/gameprocess_log.txt` has exit code 143, Git Bash's stop signal; a time limit
  in another window ran out in that very second (F-660). -1073741819 there = a crash; most closes of Village end with it (F-661), 0 = clean.

## 6. A second weapon per holster, the back spots, eight cards (RE8-270, b315 `8f8717255f58`, b316 `6e02f42c920e`)

Tefa's wish: *"is there a way to add knife, land mine, pipe bomb, as alternitive to the 3 main hlosters, all except left hip - drawn with the long hold of
RG? i think health drink has to stay in it's own holster at the right back holster, left back holster for the journal"* and *"we need 8 cards in total with
long B press - 4 for guns and 4 for bomb, mine, knife and med drink"*. RG let go or pulled away = the main weapon; RG kept 0.35 s with the hand still = the
second (`second_items.txt`: right shoulder mine, right hip pipe bomb, left shoulder knife). With a spot's own weapon in the hand, RG there puts it away.

| What | Test | Result (simulator, 2026-12-25, n=1 each) |
| --- | --- | --- |
| right hip: pipe bomb | `seconds.py hip` | 10 of 10 on b315: tap, hold, RG kept 2 s (no aim, no throw), put away by a tap and by a hold, a quick pull |
| right shoulder: mine | `seconds.py shoulder` | 10 of 10 on b316; in the hand its object is `ri3051_Inventory` |
| left shoulder: knife | `seconds.py knife` | 10 of 10 on b316, but the save's own quick slot holds the knife too, so tap and hold are the same thing there |
| right back: med drink | `seconds.py back` | drunk, 3 then 2, the LEMI still in the hand; the game let it at full health |
| left back: journal | `seconds.py back` | **opens nothing** on b316: the game's button is pressed; why: section 9 (b317) |
| the eight cards | `cardlook.py`, `eightpick.py` | a ring round the hand; each lights where it stands and is taken: LEMI, M1897, mine, knife, bomb, mine, knife, med (5 then 4) |

- **A slow pull was a fault of b315:** the spots are about 28 cm wide, so a hand pulled out slowly was still inside at 0.35 s and got the second weapon. b316: 10 cm
  from where the hand closed is a pull, whatever the spot (`PULL_M`); seen at 0.23 s and 11 cm.
- In this save two quick slots hold the mine and the knife, so both stand twice in the ring. With four guns in the slots nothing is double.
- The cards of the mine, the bomb and the med drink have their name and count but no drawing yet.
- **`addMap` with the maps' name numbers crashes the game** within seconds (21:35, my own test call for the journal, 133 of them); not our build.

## 7. The robot started a NEW GAME (21:21), and the crash at the close

- My start script pushed the stick blind in the main menu and went one line too far. Seen by Tefa: *"you started a new game"*. Closed by its own quit; every save is
  unchanged by hash. `mainmenu.py` now asks the game which screen is up and which line is lit before every step (`app.GUIMainMenu` `<lastIndex>`: 0 New Game,
  1 Load Game, 2 Continue) and opens Load Game by the game's own `onLoadGame()`; it is part of `robot_boot_slot.sh`. Three starts since, all right.
- F-661 / F-500: the crash at every close came from our own closing script, which closed the pretend headset's preview instead of the game
  (`engine-research/inbox/2026-12-25-reader-re8-271-*`). `close-game.ps1` asks the game's own window now and says how the game ended.

## 8. NOT established

- How any of it feels or sounds: nobody has worn it. n=1 for nearly every line above.
- The rounds seen in the top of a magazine that is not empty: the pictures show its back.
- The Duke's real shop with a bomb in the hand (section 4 used a stand-in).
- Why the game's own map button does nothing when we press it (section 9): the journal no longer needs it. How the glide to the F2's bolt feels.

## 9. b317: the journal opens, every card has its drawing (22:16)

| What | Test | Result (simulator, 2026-12-25) |
| --- | --- | --- |
| left back spot: the journal | `seconds.py back` | by either hand: the screen is up 0.08 s after the ask, on its Files page after 0.25 s; X shuts it, the game runs on (pause bits 0), the LEMI still in the hand |
| the bomb, the first test on a fresh save | `playround.py bombhip` | 12 of 12 |
| errors left by the throw (`get_Transform`) | the log of that run | none from the throw: the log's only such line (22:15:43) is from loading the save, before play, and b311 and b316 have the same one; b314 had 59 `[measured]` |
| the drawings | `cardlook.py`, by eye | knife, LEMI, mine and pipe bomb stand on the ring with their counts |

| the short suite, fresh start | `reloadsuite.sh ... short` | 14 of 15 at once; `holsters` failed on the CHECK: the game itself had put a given M1911 into the free left hip and it came out, as it should; the check looked for old log words. Cured, PASS: 15 of 15 |
| the hip's second weapon, the eight cards again | `seconds.py hip`, `eightpick.py` | 10 of 10; all eight taken; 56.6 frames a second shut, 55.8 open |
| does a neighbour's spot take the hand (RE8-223) | `neighbour.py spots` (new) | F2, WCX, Dragoon, SYG-12: at the middle of rack, magazine and front grip and 2 cm round it, 60 of 60 get the spot meant, by the mod's own distances. The W870 and M1897 have one spot only |
| does the hand jump at the F2's bolt (RE8-223) | `neighbour.py bolt` (new), every frame | the right hand goes 16 cm to the bolt and back in steps of 2.3 cm a frame at most (18 ms a frame): a quick glide, no jump; the left hand never moves without its controller |
| the close | `close-game.sh` | `closed: clean`, exit code 0, twice more |

- **A trap for the next hand test:** the mod measures from the middle of the drawn palm, about 5.7 cm beside the controller on the robot, and a script that reads the joints in
  UpdateMotion reads the game's pose, not the drawn one. `neighbour.py` takes the mod's own distances (`zones_state.json`).
- The Handcannon PZ makes no sound when its drum opens or shuts: none is known for it (from this evening's logs, RE8-226).
- Saved as build number b311 of the library (feature RE8-270), title "b317".
- **My first explanation was wrong:** the button does not fail because the save owns no map. The reader read the button's code: it never asks that. It asks a story switch,
  and that switch is ON in this save `[measured]`. So the screen is opened the way the game's own scripts open it (`native/src/journal.cpp`), and the button is only the
  fallback. The story's switch is obeyed: off = a short buzz, nothing opens.
- **19 drawings** made on this PC (FLUX schnell, `tools/art/card_draw.py`), picked by eye, mirrored where the muzzle pointed left. The picture maker does not know the
  GM 79 or the Skorpion: the GM 79 is drawn by our own script (`card_gm79.py`), the V61 is inked over a rough sketch and looks only roughly like the gun.
- 76 throwaway files of the card maker (99 MB on disk) went to GitHub with b317 by my mistake; out again and ignored the next commit, still in the history.

