# 2026-12-25: the Handcannon, the GM 79 and the Wolfsbane loaded by hand in rebuild 2 (RE8-224), and the bomb rule (RE8-262)

`/pd`, Opus, no game started, nothing installed (the game folder still has b310). Everything here is `[compile-verified 2026-12-25]`; the rules
themselves are `[verified-numerically]` (`native/tests/breechtest.cpp`, 78 checks). Nobody has seen any of it in the game.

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
- **GM 79:** right B: the latch. LG on the barrel's top or its front grip + LT and 2 cm down: all the way open; 2 cm up: shut, the latch with it
  (a flick of the gun hand down or up does the same). A grenade from the pouch brought to the chamber end: the animation has it from there, LG
  or not. A spent case still in the barrel comes out first and stays in the hand until LG is let go. LG there with an empty hand: the case comes
  out into the hand. LG + LT: a live one comes out (LT too, because the hand is at that spot after every load).
- **Wolfsbane:** right B: the cover, one case out. LG anywhere: the left hand has the gun. RG at the pouch, RG held to the cover: docked. RT one
  in, and the left hand turns the drum by itself (a case out); an RT that comes too early goes in right after. After the last one the cover
  shuts and the gun is handed back.

## Tefa's rules of the evening (2026-12-25), and what they changed

*"LG grabs it and LT plus even a little bit of motion controller movement in the direction - down when opening, up when closing, closes it fully,
and also closes the guard"*; *"does having a live grenade in hand and bringing it to the barrel automatically swap out the spent one, put the live
one in the barrel and leave the spent one in hand until let go of LG? b178 had it, where hand docks on the reload zone ... we are not doing that
anymore, now, once bringing the ammo to the activation zone - the animation takes over and shows the reloads regardless of LG being held or not
after the reload animation has started for shotgun and gm79, wolfsbane needs bullets inserted one at a time but left hand moves the barrel
automatically"*.

| Asked | The first build (18:2x) | Now |
| --- | --- | --- |
| two grips at the front, top and bottom | yes | the same |
| a little movement is enough | no: the hand's whole 12.6 cm | 2 cm (`nudge_cm`), one move per LT press |
| the latch shuts with the barrel | yes | the same |
| the spent grenade shows, must come out | yes, by LG + LT and a 10 cm pull | by the swap, or LG with an empty hand |
| the swap with a live one in the hand | no: the pouch gave nothing while a case was in | yes |
| the reload runs on without LG | shotgun yes, GM 79 no | both |
| the Wolfsbane's drum turns by itself | no: LT | yes |

**The two revolvers stay as they were (asked and answered the same evening):** *"i still want revolvers to need trigger press every time many rounds are held in palm of hand, hand docked with Grip"*.
So the Handcannon (left hand, LG docks on the drum, LT) and the Wolfsbane (right hand, RG docks at the cover, RT) take ONE round per trigger press,
and the grip keeps the hand docked. The first build counted the rounds in the hand but drew only one of them. Now one is at the fingertips and the
rest lie in a row in the palm, as in b178 (Tefa 2026-11-11: *"as many ammo in the palm of hand, as is either needed to fill the drum or amount in the
pouch"*); each press moves the next one up. They are drawn with the round joints of chambers without a live round. On a Wolfsbane full of spent cases
that takes every joint, so for the 0.6 s a case falls one round is missing in the palm (b178 did the same). `palm_*_cm` in breech.txt moves the row.

**The swap needs two grenades drawn at once, the gun has one joint set** (`Ammo01` to `Ammo04`): the live one is drawn with it, the spent one with
b178's own model (`models/gm79/`, from `dev-archive/native/tools/blender/build_gm79_spent_shell.py`; gold or blue band by the grenade fired). They
are loose files: `tools/settings.txt` now switches REFramework's `LooseFileLoader_Enabled` on (it was off in rebuild 2, on in b178). If the model does
not load, the live one is still drawn right and the spent one is missing during a swap; the state file's `our_case` says which.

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

6. Our spent shell: does it load (`poolshow: panel 9 is ready`), does it sit where the game's case sat, is it lit like the gun?
7. The swap's look: `beside_y_cm` (the case above the live one in the palm) is a guess from b178's 3.5 cm.
8. The rounds in the palm: on the inside of the hand, nose toward the fingers, not through the palm? The numbers are b178's, seen there on the RIGHT
   hand only; the Handcannon's left hand is the mirror by calculation (`palm_out_cm` with a minus turns it over).

## Found by reading my own first draft, cured before it ever ran

- A round in the fingers was placed by the hand as it stood when read, not as it is drawn: up to 10 cm off with the hand docked.
- A grenade just pulled out would have jumped back into the barrel for a frame, until the game's count had changed.
- A gun put away open was remembered as open, one put away carried would come out beside the hand, hidden rounds stayed invisible.
  The F2's bolt carry (`boltright.cpp finish()`, `gun_still_ours = false`) has the same shape as the second one: `[hypothesis]`, not tried.

## Not ported yet (the old build had them)

The choice between the two kinds of grenade and the bands on the live ones; the Wolfsbane's hammer by the
palm, fanning, the thumb's lift over the hammer; the gun sounds (rebuild 2 has no player for them yet).

## The SA-110

**Closed 2026-12-25: it is never the player's.** The game's files know it only as the squad's "SA110 Sniper Rifle (HWS only)", with no item and no
number (reader, `engine-research/inbox/2026-12-25-reader-*sa110*`), so there is nothing to give, hold or make zones for. What stood here before:

Only a name in our notes: no gun number anywhere. It needs one look with the game running: hold it, read the log's `gun:` line.
