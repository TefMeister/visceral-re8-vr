# The pump and the bolt must be worked before the next shot (b293, b294)

2026-12-22, rebuild 2, Fable, pretend headset (robot hands). Follows note 2026-12-22c (holsters, the magazine
round, rack step 1). Feature RE8-223. Nothing here has been worn by Tefa yet.

## 1. Tefa's words this round

- Rack step 1 (b292): "11 yes and when ejecting one bullet must remain in the chamber like before, if at least one
  ammo left in the gun before ejecting". That is how `reload.cpp` already works (`g_mag_rounds = loaded - chamber +
  rack::take_back()`); it must stay.
- "13 carry on please": the pump and the bolt were built without waiting for the step 1 test.
- The D-pad cross of b290 (`quickcross.cpp`) is NOT wanted: "B held opens the weapon tablets, 4 of them on the
  screen in the design of Dukes Emporium" (RE8-246, not built). `quickcross.cpp` comes out when the tablets go in.

## 2. What b293 and b294 do

`rack.cpp` `pump_frame()`, for guns whose kind says `pump` (M1897, W870) or `bolt` (F2):

- A shot is seen as "loaded went down by one with rounds left"; the first round into an empty gun (0 to more than 0)
  counts the same. Either makes the part OWED.
- While owed, the right trigger is not handed to the game: bridge slot `S_BLOCK_FIRE = 64` (`S_COUNT` is now 65 in
  `bridge.h` AND in `lua/visceral_re8_bridge.lua`; both must change together), read in `lua/re8_vr.lua` as
  `__visceral_block_fire`. The inventory is left alone.
- Owed is cleared when the part was pulled to FULL (0.85) and then came back under PUMP_HOME (0.30), or was let go.
- State for tools: `"rack":{"due","kept","worked","pump"}` in the evp state.

Known and not yet done: the log lines still say "pump is back" / "PUMPED" for the bolt; the bolt has no lift before
its pull; no spent case flies out; the right hand cannot work the bolt (b178 could); a save made while a slide rack
is due loses the kept rounds.

## 3. Robot proofs

| build | tool | gun | result |
| --- | --- | --- | --- |
| b293 | `pumpround.py` | M1897 | refused twice, pumped, fired, due again; second run PASS `[verified-live 2026-12-22, n=2]` |
| b293 | `rackround.py` | M1911 | PASS again (step 1 not broken) `[verified-live 2026-12-22, n=2 over b292/b293]` |
| b294 | `rackround.py` | F2 | magazine in, rack due (kept 4), then FAIL by the robot: its left hand docked on the magazine zone, not the bolt |
| b294 | the app's slider | F2 | racked, shot, bolt due, shot refused, bolt worked, shot: PASS `[verified-live 2026-12-22, n=1]` |
| b294 | | W870 | not run |

USM-AI, STAKE and Samurai Edge are still not proven for rack step 1 (the robot missed the magazine well).

## 4. Things learned on the way

- **The F2's bolt zone and magazine zone sit so close that a left hand coming from below lands in the magazine
  zone first.** Either the zones are moved apart in the app (Tefa's job), or "right hand works the bolt" is ported
  from b178. Asked, not decided.
- **The robot's map of the room: measure it with the hand.** `evp_map.json` held a stale head, and
  `evp.room_map()` read nothing in this scene (went 0.000 m). `rackround.py` `hand_map()` moves the left hand a
  known step on each axis and reads where the game saw it go; steering gain 1.6 and more steps were needed to
  reach a zone.
- **A slide that was racked stayed drawn back** until `partmove::close_now()` was added: the part runs to 0 and
  stays there until the game's own value drops under 0.5 or a hand takes it.
- **F-507 (fixed): the robot proofs taught the mod.** 13 learned-hold lines (one 2 m off) had been written into
  Tefa's `gripdata-learned.txt` and `reload-learned.txt` by the robot runs; Gold Digger's digest found them. Removed,
  the files byte-identical to the shelved copies of 2026-12-20 and 2026-12-02. `maground.py`, `rackround.py` and
  `pumpround.py` now keep the learned files before a run and put them back after (`keep_learned()` /
  `put_learned_back()`). Any new robot tool that grips a gun must do the same.

## 5. Next

What is left of RE8-223 (the bolt's lift, the right hand on the bolt, the spent case, W870, the wording), then the
thrown magazine on the floor and the spare-from-pouch round (RE8-222), then RE8-224 onward in number order; RE8-246
(the tablets) is designed with Tefa first.
