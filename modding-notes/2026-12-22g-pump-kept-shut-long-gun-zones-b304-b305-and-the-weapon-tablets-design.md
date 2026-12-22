# 2026-12-22g: the pump kept shut (b304), the long guns' zones moved (b305), the weapon tablets' design (RE8-246)

Build PC, `/lm`, the OpenXR Simulator with the robot's hands. Nothing here was worn by Tefa.

## b304: a pump gun's pump stays shut after a shot (RE8-223)

`rack.cpp`: `partmove::keep_shut(owed)` (was `owed && bolt`). One line; the lift code in `partmove.cpp` stays bolt-only.

- `[verified-live 2026-12-22, n=2 guns, simulator]` `pumpround.py M1897` and `pumpround.py W870`: PASS. After the shot the log
  says "kept shut until a hand works it"; the second RT gives no shot; the left hand on the pump with LG + LT pulls it to
  100 % and back, "PUMPED", the next RT fires.
- `[measured 2026-12-22, simulator]` M1897 while due: the game wanted its pump 21 % back (`game_p 0.2083`), ours held it at
  0. So the game does run the pump by itself after a shot, and b304 stops that.
- 0 exception lines and 0 refused joint asks in the run's log.
- The SYG-12 is a magazine gun with a charging handle (`gun.cpp`: pump false): nothing to do.
- Not looked at: whether the arms still play the game's pump animation; the pump's own sound.

## b305: the long guns' zones moved onto their parts (zones.json only, the same DLL)

Tefa 2026-12-22: "if you can move to zones to roughly where they should be, that would be amazing". Done by pictures: the
gun in the robot's hand, `spheres.txt` in the data folder, every zone shrunk to a 2.5 cm marker so the metal shows
(`tools/sim/zonelook.py`), the numbers set live with `tools/sim/zoneset.py` (the mod reads zones.json again at once).

The F2 before: bolt zone 14 cm, magazine 14 cm, well 16 cm, front grip 12.8 cm: one lump, the rifle hidden inside it
(`pictures-2026-12-22/f2-zones/before-sheet.png`). The bolt zone sat on the bolt's joint: the rifle's middle line, on top.

| gun | zone | now (metres, the gun's axes: x left, y up, z to the muzzle, from the zone's anchor) | size |
| --- | --- | --- | --- |
| F2 (3042, 3087) | `slide` = the bolt | -0.040, -0.035, -0.005: on the bolt's handle, right side | 7 cm |
| | `mag` | 0, -0.030, 0: the magazine's bottom half | 6 cm |
| | `well` | 0, -0.030, 0 | 8 cm |
| | `grip` | 0, -0.025, 0: under the forend | 10 cm |
| WCX (3049) | `slide` 8 cm; `mag` 0, -0.030, 0, 7 cm; `grip` 0, -0.030, 0, 10 cm | | |
| Dragoon (3125, 3129) | `slide` 8 cm; `mag` 0, -0.050, 0.020, 7 cm; `grip` 0.017, -0.035, 0, 10 cm | | |
| SYG-12 (3048, 3086) | `slide` 8 cm; `grip` 0, -0.035, 0, 10 cm; its magazine and well left as Tefa had them | | |

- The mod's name for the bolt's zone is `slide` (the app's row says "part"). The file had a `"bolt"` entry on the F2 that
  nothing ever read; taken out.
- `[verified-live 2026-12-22, n=1, simulator]` with the moved zones: `boltrightround.py rounds` PASS (racked by the right
  hand, shot, second shot refused, bolted, shot), `pumpround.py F2` PASS (the left hand on the bolt).
- Pictures: `pictures-2026-12-22/f2-zones/` (before, after), `pictures-2026-12-22/long-gun-zones/` (before, after per gun).
- The game folder's old file is kept beside it: `zones.json.bak-2026-12-22-before-f2-zones`. `data/zones.json` (the seed of a
  fresh install) now holds the same numbers.
- NOT done: the SA-110 and the GM 79 (no "give" number for them in the robot's tools yet; their front grip zone is still
  b298's 40 % spot with the built-in 10 cm). Rough by eye on the simulator; Tefa fine-tunes in the headset.
- A mistake of mine: the first bolt round after the pictures FAILED ("the left hand did not take the front grip"): the
  simulator's head was still where the picture camera had left it, so the robot's arm could not reach. `zonelook.py` now
  puts the head back at the end. Lesson: after any gunview / fly picture, `evp.py head 0,1.7,0,0,0` before a robot round.

## RE8-246, the weapon tablets: the design (to be confirmed by Tefa before building)

Tefa's design: "weapon 3d object floating in front of a emporium rectangle tablet, vertical sides longer, choose by holding B
and moving the motion controller to select, let go to pick". The groundwork:
`engine-research/inbox/2026-12-22-reader-weapon-tablets-groundwork.md`. Its 16 questions, answered. A = my proposal;
**ASK** = Tefa decides. The picture for Tefa: `pictures-2026-12-22/weapon-tablets-layout-A-or-B.png`.

1. **World object or the game's GUI?** A world object from the pool. Only that gives a real 3D gun in front of a tablet
   with depth in both eyes; a GUI panel is flat on the screen layer. Cost: the pool has no flat model, so the first build
   step is finding one flat box or card model in the game's files (live, with the REFramework connector); until then a
   test tablet may be a flattened ball. `[hypothesis]` until a model is found.
2. **B's short press.** Today B drops the magazine the moment it is pressed. With a hold on the same button that must
   become "B let go before 0.25 s". **ASK** (it delays the magazine drop by the length of the press).
3. **The game's own reload button during the hold.** Held back, by a new bridge slot `S_BLOCK_B` copied from
   `S_BLOCK_FIRE` / `S_BLOCK_AIM`: the script hands B to the game only as a short pulse on a release before 0.25 s. This
   matters for the shotguns, where the game's own reload still runs on B.
4. **Where the four stand.** In the room, around the place the right hand had when the hold began, turned to face the
   head, 10 cm further from the head than the hand. They stay put while B is held (a "room screen", not head-stuck).
   Tablet 12 x 19 cm. **ASK: layout A (two by two, like the holsters) or B (a row)**; my proposal is A: each tablet sits
   where its holster is (shoulders up, hips down, left and right as on the body), so the move is the same as reaching.
5. **How the hand picks.** By the direction the hand has moved since the hold began (A: which quarter; B: left / right
   in four steps of 6 cm). Less than 4 cm from the start = nothing lit; letting go there closes the tablets and takes
   nothing.
6. **The highlight.** No material change (one material per object, set once). The lit tablet and its gun come 3 cm
   towards the player and grow 15 %, the gun turns slowly; a second "lit frame" object behind the tablet is shown (its own
   brighter material, set once). A rumble tick on every change.
7. **Which four.** The quick slots as the holsters have them (right shoulder = Up, right hip = Right, left hip = Down,
   left shoulder = Left). An empty slot: a bare tablet, smaller, cannot be lit. The weapon in hand: its tablet shows it;
   picking it puts it away (the holster's rule). Weapons only.
8. **The mesh of a gun that is not in hand.** From the slot item's own object (the route Andyalpa's holster visuals
   use, and they draw), with the mesh's file path remembered per gun the first time it is in hand as the second route.
   A gun whose model is not ready yet: its tablet stands without a gun and can still be picked.
9. **Size and turn on the tablet.** Long guns stand upright (muzzle up), pistols and the knife level; the size from a
   small per-gun table (length of the gun, so its longest side fills 80 % of the tablet). No fresh mesh is measured.
10. **Draw order.** In the world with normal depth, not "over everything": the gun is really in front of its tablet (4
    cm), and the player's hands cover them properly. One look in the game decides whether the gun's copied draw settings
    must drop the "over everything" flag.
11. **Pool slots.** Their own: four whole-gun copies, four tablets, four lit frames, in a NEW file (`pool.cpp` is at 800
    lines): `poolshow.cpp`. A slot whose weapon changed gets a new copy; the old one stays hidden and is used again
    when that gun comes back (at most eight copies a scene).
12. **When they are made.** Asked for from the start of steady play, so they are ready before the first hold (about
    two seconds). Not ready at the hold: the tablets alone.
13. **When the tablets do not open.** A magazine or a shell in the left hand, a reload under way, the right hand on the
    bolt, no player / a cutscene, the app's robot on. A rack or pump that is due does NOT block (changing guns is fine).
14. **Sounds and rumble.** Rumble only at first: open 0.3, change 0.3, pick 0.8. Sounds come with RE8-226.
15. **What comes out.** `quickcross.cpp/.h`, its hook, `jointwriter::place_gui_now`, the "quickcross" switch. The
    un-numbered row "the cross on the thumb rest alone" is closed by this only on Tefa's word.
16. **Shared with RE8-234 (the Emporium menu).** One header, `emporium.h`: the colours (wall dark red, gold frames,
    parchment card, lit card, ink) and the tablet's proportions, used by both.

**Build order, one build each, robot proof each:** T1 B's timing (short press on release, the hold at 0.25 s, the game's B
held back; proof: `maground.py` still drops and seats a magazine, a hold drops nothing). T2 a flat model found, one tablet
shown at the hand. T3 the four slot guns' copies on their tablets. T4 the pick by hand movement, the take through the
request gate. T5 quickcross out.

## b306: the kept rounds are let go when a save is loaded (RE8-223, found by the reader)

`rack.cpp` kept its per-gun "rounds waiting for a rack" and "pump is due" for as long as the plugin lived, and the plugin
outlives a load: a rack due with rounds kept, then an older save loaded, would hand that gun rounds the save never had
`[inferred-static]`. Now `rack::frame()` clears both on a new `ready::now().generation` and logs one line.
`[compile-verified]`; normal play unchanged (`pumpround.py W870` PASS on b306, 0 exceptions). NOT tried: the load case
itself; and whether `generation` also goes up outside a load (a cutscene, a chapter change), where a due rack would then be
forgiven. The other half (the kept rounds are lost if the game SAVES while a rack is due) is open: three shapes in
`engine-research/inbox/2026-12-22-reader-save-hook-for-the-kept-rounds.md`; shape B changes what b292 does and needs Tefa's yes.

## b307: one log line was written every frame in menus and loads (found by Gold Digger's read)

"leftgrip: the hand IKs NOT found" made up 15,000 of a run's 19,900 log lines (`find_iks` tries again every frame until the
player's hands are there, and logged every try). Now it logs only when what it found changes. `[compile-verified]`, not run.

## RE8-207: the W870's shell port is too deep inside the gun, the slide-in itself works

- `[measured 2026-12-22, simulator, b306]` the port (the rest place of `ShotgunCartridge_FK_0`) sits at 0, 43, 280 mm in the
  gun's frame (left, up, to the muzzle): inside the magazine tube, 17 cm behind the pump.
- `[verified-live 2026-12-22, n=2, simulator]` `shelltest.py` with the reach at 5 cm and at 8 cm: the robot's shell stops 9.6
  cm from the port (the mod's own `port_d` 12.1 cm) and gets no nearer in ten more steps.
- `[verified-live 2026-12-22, n=1, simulator]` with the reach at 13 cm: "the shell is at the port (12.5 cm): it slides in",
  "one round added (loaded 1, carried 19)". So the take, the slide and the count all work on the W870.
- `[hypothesis]` the hand is kept off the gun's metal (the gun's collision shapes) or the robot's arm ends there; either way
  the port must be on the gun's skin, not in the tube. Next: `LoadingGate_FK_0` for the place (the reader's diff in
  `engine-research/inbox/2026-12-22-reader-w870-shell-port.md`: the old build never used that joint, its port was the same
  joint with an 8.1 cm zone the hand docked to), or a per-gun port offset in `shells.txt`. `shells.txt` is back at 5.
- `shelltest.py` now prints the shell's distance to the port at every step.
- `q_gunjoints.lua` gave no answer: the probe script is not in rebuild 2's install list. Joint places need it put in for a
  run, or the REFramework connector.

## The reader's notes (all in `engine-research/inbox/`, 2026-12-22-reader-*)

The save hook; the W870's shell port; the old-build reads for RE8-225, 226, 227, 228, 229, 230, 232, 233, 235, 236. Questions
for Tefa that came out of them are on the board rows.
