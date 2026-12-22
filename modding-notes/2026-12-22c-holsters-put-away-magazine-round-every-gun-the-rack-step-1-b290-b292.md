# 2026-12-22c: holsters put a gun away, the magazine round on every gun, the rack's first step (b290, b291, b292)

Build PC, Fable, pretend headset (OpenXR Simulator + VR Bench), the robot's hands. Nothing here was tried by Tefa yet.

## b290, RE8-220: putting a weapon away

The three put-away calls of `app.PlayerWeaponChange` tried live, one at a time, the LEMI in hand
[measured 2026-12-22, n=4 for the one that works]:

| call | what happened |
| --- | --- |
| `removeWeapon(true)` | nothing: the gun stayed in the hand |
| `removeWeapon(false)` | nothing: the gun stayed in the hand |
| `removeWeaponWithNoAction()` | the hand is empty at once, nothing left drawn; `equipWeapon` brings the gun back each time |

So b178's long stow chain (mesh hide, equip manager, bare-hands id) is not needed on the nightly: one call.
`gunpick::put_away()` makes it, from the request gate. RG pressed in the holster of the weapon in hand puts it away.
Any weapon of a quick slot comes out now, the knife too. The knife has no gun core, so "is it in the hand" is: a melee
weapon in hand and a melee weapon in this slot. Robot round, 7 presses: pistol away, knife out / back / out, shotgun
out / back, pistol out: all as expected.

The quick-slot cross as the four holster points (`quickcross.cpp`, b178's `visceral_re8_hud.lua` ported): the hook only
remembers the cross, the moving is done in PrepareRendering; `set_FontSize` is never called (it crashed b178). NOT SEEN:
`app.GUIQuickEquip` only exists while the cross is up (no component in the scene otherwise, its late update never runs),
and the robot has no D-pad. [compile-verified]

## b291, RE8-222: the magazine round on every magazine gun

`tools/sim/maground.py`: each gun in hand in turn (the app's `gun:<item>` command), the app's hand under the seated
magazine, B, pulled 30 cm down, brought home. 10 of 10: LEMI, M1911, V61, USM-AI, STAKE, Samurai Edge, F2, WCX,
Dragoon, SYG-12 [measured, n=1 each, the LEMI n=2]. `reload.cpp` needed no change: it was written for any gun whose
table row says magazine.

Found on the way, F-506: since b285 the grip zones are measured from the palm as drawn, and the app places its hand by
its point, so the app's hand on "mag" read as "slide" and could not take the magazine. Fixed: the app's hand is
measured at its own point again (`leftgrip.cpp zone_hand`).

Two things the proof taught:
- The app's grip only counts on a named zone where a hold is kept (`puppet::lg`). Only the LEMI has kept holds. On the
  other guns the proof puts the hand on the zone, holds it there by pose with no zone named, then closes the grip.
- A gun put away with its magazine out comes back without one ("as it was put away"): that is the reload's own rule.

## b292, RE8-223 step 1: an empty gun needs a rack after its magazine

The game holds an empty gun's slide back by itself and lets it go when the gun counts as loaded (b178, b096). So
`rack.cpp` never fights the slide: when a magazine is seated into a gun whose chamber was empty, the rounds it just got
are taken back and kept for that gun; the game still sees an empty gun. The part pulled to 85 % or more (a slide held
back is there already when taken) and let go gives the rounds through the request gate, and `partmove::close_now()`
runs the slide shut and keeps it shut until the game lets its own lock go (measured: the game only drops its lock at
the next shot, so without this the slide stayed drawn back after the rack).

Proof `tools/sim/rackround.py` (the robot's own hands: B drops the magazine, LG at the pouch, the magazine steered into
the well, the hand on the slide, LG + LT, pulled, let go, one shot):
- M1911 (slide held back by the game): PASS, 7 rounds kept, racked, shut, fired.
- V61 (slide NOT held back by the game): a third of a pull was rightly not a rack; the full pull: PASS, 12 rounds.
  The same run showed rounds leaving with a magazine pulled out before the rack, and coming back with it.
- USM-AI, STAKE, Samurai Edge: not proven. The robot's hand did not get the magazine into the well (the robot's
  steering closes only a third of the gap per step; the script, not the mod).

Known gap: while a rack is due the kept rounds are not in the game's record, so a save made in that moment loses them.

The robot's room map: `evp.room_map()` starts from the head saved in `evp_map.json`, which held a flown, turned head
from an app session; the robot then steered the wrong way (the gap grew from 56 to 70 cm). `rackround.py` puts the
pretend head straight and level first.
