# 2026-12-25: the Handcannon, the GM 79 and the Wolfsbane loaded by hand in rebuild 2 (RE8-224), and the bomb rule (RE8-262)

`/pd`, Opus, no game started, nothing installed (the game folder still has b310). Everything here is `[compile-verified 2026-12-25]`; the rules
themselves are `[verified-numerically]` (`native/tests/breechtest.cpp`, 45 checks). Nobody has seen any of it in the game.

## Where it lives

| File | What it does |
| --- | --- |
| `breechmath.h`, `posemath.h` | the rules, with no game in them (tested) |
| `breech.cpp` | the Handcannon's drum, the GM 79's latch and barrel, the left hand's rounds and cases |
| `gateload.cpp` | the Wolfsbane: the left hand carries it, the right hand loads |
| `gunrounds.cpp` | the guns' OWN round joints drawn in the fingers, going in, falling |
| `breechset.cpp`, `data/breech.txt` | the tuning numbers, read again within 2 s with the game running |
| `tools/sim/breechround.py` | the robot plays each gun's whole reload; also in `reloadsuite.sh` |

Switch in off.txt: `breech` (it also needs `reload`, `leftgrip` and `partmove` on).

## How each one is loaded

- **Handcannon PZ:** LG on the drum, LT held, the hand 5 cm out to the left: open. Muzzle up 30 degrees: the spent cases fall. LG at the
  pouch: as many rounds as empty chambers. Back to the drum with LG held: the hand docks; each LT puts one in. LT with none left shuts it, or a
  flick of the gun hand right or up with the left hand off it.
- **GM 79:** right B: the latch. A flick down, or LG + LT on the barrel's top or its front grip and the hand down: open. LG at the chamber end
  + LT, 10 cm back: the case is out (a live grenade the same way: back to the carried ones). LG at the pouch, the grenade to the chamber end: in.
  The hand or a flick up shuts it; the latch shuts itself.
- **Wolfsbane:** right B: the cover, one case out. LG anywhere: the left hand has the gun. RG at the pouch, RG held to the cover: docked. RT one
  in, LT turns the drum (a case out) before the next. After the last one the cover shuts and the gun is handed back.

## The zones (all rows the EVP app already shapes)

`part` = the drum (8 cm) / the top of the GM 79's barrel (10 cm); `grip` = the GM 79's front grip, on b178's kept hold; `well` = its chamber
end (7 cm) / the Wolfsbane's cover (10 cm). The `default` rows of zones.json do NOT count for these three (they are tuned for pistols with a slide:
14 and 16 cm); a gun's own number (3116, 3023, 3008) does.

## What the first run must answer (the log says it, look for `gunrounds:`, `breech:`, `gateload:`)

1. Are the joints found? "NOT FOUND" for a part: that gun keeps the game's own reload, nothing breaks.
2. How the game shows an empty chamber: `gunrounds: loaded a -> b: mesh parts ... round sizes ...`. If a mesh part goes off with each round,
   a round in the hand could be invisible: the part has to be switched on (done by itself only when the game's list has one part per chamber).
3. Which chamber is which: the code takes the loaded ones as 00 upward. A wrong guess shows as a hole where a round is.
4. The Handcannon's swing-out (85 degrees, hinge 3 cm under the drum) was never drawn anywhere: a first guess, `drum_deg` / `drum_down_cm`.
5. Whether a round joint written in the world lands right when its drum was written in the same frame.

## Found by reading my own first draft, cured before it ever ran

- A round in the fingers was placed by the hand as it stood when read, not as it is drawn: up to 10 cm off with the hand docked.
- A grenade just pulled out would have jumped back into the barrel for a frame, until the game's count had changed.
- A gun put away open was remembered as open, one put away carried would come out beside the hand, hidden rounds stayed invisible.
  The F2's bolt carry (`boltright.cpp finish()`, `gun_still_ours = false`) has the same shape as the second one: `[hypothesis]`, not tried.

## Not ported yet (the old build had them)

A live grenade in the hand while the case is still in the barrel; the two kinds of grenade and the coloured rounds; the Wolfsbane's hammer by the
palm, fanning, the thumb's lift over the hammer, the spare rounds lying in the palm; the gun sounds (rebuild 2 has no player for them yet).

## The SA-110

Only a name in our notes: no gun number anywhere. It needs one look with the game running: hold it, read the log's `gun:` line.
