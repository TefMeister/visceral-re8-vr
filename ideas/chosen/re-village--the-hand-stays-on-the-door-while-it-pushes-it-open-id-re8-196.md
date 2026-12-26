# The hand stays on the door while it pushes it open `[ID RE8-196]`

Order: 4040
From: the ideas repo, `games/re-village.md` (<https://github.com/TefMeister/mod-ideas/blob/main/games/re-village.md>), copied 2026-12-19

`[raw]` · `[not judged]` — *unchecked*

**Tefa, 2026-12-26 (picking from the numbered list):** *"42 43 only if that means that the motion controller will then cotroll the door, not the hand pushing it, hand is just stuck on the door for as long grip is holding the door. door must then be openable inwards or ourwards - if this is possible at all"*

> "when pushing doors open, hand stays at the spot it touches the door, and collision is the same as with body collision, fingers give in, and the hand follows with arms and all that"

Goes with "Open doors with your hands" above: that one is about the push opening the door; this one is how the hand
looks and moves while it does.

**What it'd take:** when a hand touches a door, pin the hand to that spot on the door (it rides along as the door
swings) instead of following the controller through it; the door counts as a wall for the hand, the same way the body
collision (Enhanced Virtual Presence's collision tab) already stops the body; the fingers bend back against the door
instead of poking through; the arm follows the pinned hand the way it already follows the hand when it holds a part
(the LEMI slide). Not checked against the game: finding the door's surface and its swing each frame is the unknown.
`MODEL: OPUS`.

Verbatim record: [`inbox/2026-12-18-village-door-push-hand-stays-on-door.md`](../inbox/2026-12-18-village-door-push-hand-stays-on-door.md)

Chosen by Tefa: 2026-12-26
