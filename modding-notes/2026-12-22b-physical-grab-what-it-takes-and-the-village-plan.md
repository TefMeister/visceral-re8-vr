# Physical grab: what makes it work, and the plan for Village (RE8-237)

2026-12-22, Build PC, Fable, desk only (no game run). Source read: a released RE7 VR mod whose author kindly lets us
learn from it (read on this PC only, in a read-only folder outside every repo; nothing of it is copied here: this note is
our own words and our own plan). Tags: `[read]` = seen in that mod's script; `[hypothesis]` = not checked in Village.

## 1. What the player gets

Reach for an item lying in the world, squeeze the grip: the REAL item (the game's own object, not a copy) comes into the
hand and follows it, the fingers close round it. Let go over the chest "pocket": it is picked up the game's own way
(the same pickup the A button does: the sound, the inventory, the inspect screen when the game wants one). Let go
anywhere else: it falls, bounces and can be thrown. A soft rumble says "in reach".

## 2. The five parts `[read]`

1. **Finding what can be picked up.** Two sources, merged, re-scanned about three times a second: the game's interaction
   manager (its list of interactable objects; each is asked for its item part) and a walk over the scene for item parts
   the list misses. Doors, drawers and cutscene triggers are filtered out; so is the player's own body. Up to 64.
2. **Is the hand in reach.** A cylinder round the item (radius 45 cm, 90 cm tall), the palm facing it, the arm stretched
   toward it (not tucked at the chest), a gentler rule for things on the floor. A holster zone wins over a grab.
3. **Holding.** While the grip is held the item's own transform is written every frame to the palm (an offset and turn
   per item kind, mirrored for the other hand), eased in over 0.18 s; the item's own updating is switched off so the game
   does not move it back; it is drawn over the hand. A per-item finger pose blends in over 0.12 s. The other hand is
   blocked from the same item; the right hand cannot grab while it holds a weapon.
4. **Pocket = the game's own pickup.** The hard part, and most of the script. The game only picks an item up when ITS
   rules say the player is looking at it, near it and pressing confirm. So at release in the pocket zone the mod: makes
   that item the manager's selected one, relaxes the item's own look / distance / ray checks for a moment (and answers
   the manager's "in view / in range / allowed" questions with yes for that item only), moves the item onto the look
   line with its mesh hidden, presses confirm for a few frames through the pad layer, then watches for the pickup to
   succeed (the item's state changes, or a cutscene starts) and restores every check. A full inventory gives a different
   rumble and the item drops instead. Items whose pickup starts a cutscene are handed over at the grab, untouched.
5. **Letting go elsewhere.** Its own small fall: the hand's smoothed speed at release (scaled 0.58, capped 4 m/s), gravity,
   a floor found by a ray, a bounce with the game's item sound; the item stays a normal pickable where it lands.

## 3. What carries to Village, and what must be found first

Village is the same engine family, but none of the names below is checked there `[hypothesis]`:
- the interaction manager and its list (step 1), the item part on an interactable, the item's state names;
- the manager's five gate questions (in camera view, ray check, length check, permit) and the item's own check fields;
- the confirm press: our bridge already hands buttons to the game the other way round; a press INTO the game needs the
  pad layer the request gate (gate.h) can reach.
Ours already: the palm's place as drawn (leftgrip's zone_hand), finger poses per thing held (handpose), pulses
(bridge::pulse), the pool for a "pocket" sphere, the body spot rule (holsters.cpp body_spot) for the chest pocket, the
hand's speed (wall.cpp).

## 4. The build order (each step proven by robot on the simulator before the next)

| Step | What | Proof |
| --- | --- | --- |
| 1 | READ ONLY: list what Village's interaction manager holds near Ethan (name, kind, place, has an item part) into the state file | the herbs and ammo of the church house show in the list with their places |
| 2 | "in reach": the nearest item within the cylinder, a pulse, its name in the state | the robot's hand near the item: named; away: none |
| 3 | hold: LG (left) / RG with no weapon (right) takes it: the item written to the palm after the joint writer's flush, its updating off; let go: put back where it was (no fall yet) | the item's place = the palm's, every frame, 0 mm |
| 4 | the fall and the throw (rule 7 of rebuild 2: one writer for the item's transform) | released above the floor: lands, still pickable |
| 5 | the pocket: the game's own pickup through the gates, one item kind first (a herb), then ammo, then key items | the inventory gains it; the world item is gone; no stuck prompt |
| 6 | finger poses per item kind (Tefa poses; a default "closed round a small thing" until then) | - |

Risks named now: step 5 touches the game's interaction rules for a few frames: every relaxed check is restored by a
guard that also runs when the item or the scene goes away; the request gate owns the confirm press; cutscene pickups are
left to the game.
