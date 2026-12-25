# 2026-12-25c: the first run of b311 to b314 on the simulator

`/lm`, Opus, pretend headset, save `church-lemi`, 20:17 onward. What `2026-12-25b` and `2026-12-25-guns-that-open-to-load` built, seen running.
Builds: b311 `(20:17)`, b312 `388159aa18f8` (20:38), b313 `9d5f03d893fb` (20:56), b314 `ee4ad06dba13` (21:05).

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

`bombshop.py` opens the shop's own wall (`GUIShopBg`) by script where the robot stands: with the rule as built the bomb is THROWN behind the shop's screen.
`re8_vr.lua` knows the shop by that wall already (`last_shop_open_time`), the throw rule now asks it too. The wall has to be made in one frame and
shown in a later one: both in one go threw inside the game.

## 5. Small things worth knowing

- `puppet.py tap <key> <s>` comes back only AFTER the release: a look "while held" needs `set rt=1` and `set rt=0`.
- `weapon_go()` in the aim script asked a thrown bomb's object for its name after it was gone: 53 internal errors in the log after one throw; it asks
  `get_Valid` first now (9 of another kind left in the b313 log, not looked at).
- A fresh magazine that is seated but not racked counts 0 in the game's own number, so the card says 0 too.
- **The game vanished at 20:34:26 and it was not our build:** Steam's `logs/gameprocess_log.txt` has exit code 143, Git Bash's stop signal; a time limit
  in another window ran out in that very second (F-660). -1073741819 there = a crash; most closes of Village end with it (F-661), 0 = clean.

## 6. NOT established

- How any of it feels or sounds: nobody has worn it. n=1 for nearly every line above.
- The rounds seen in the top of a magazine that is not empty: the pictures show its back.
- The SA-110: still only a name (the reader looks for it in the game's files).
- `reloadsuite.sh short` has not been run on these builds.
