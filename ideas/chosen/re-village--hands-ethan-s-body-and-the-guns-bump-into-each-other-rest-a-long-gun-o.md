# Hands, Ethan's body and the guns bump into each other; rest a long gun on the free wrist `[ID RE8-302]`

Order: 4024
From: the ideas repo, `games/re-village.md` (<https://github.com/TefMeister/mod-ideas/blob/main/games/re-village.md>), copied 2026-12-01

`[raw]` · `[looks doable]` — *not checked against the game: whether RE Engine's own physics can be used for this was not read; the plan below does not need it*

> "is there any way to make hands and ethan's body itself collide with itself. and weapons the same way, so i could touch the front part of the gun with it's own mag and place the weapon on my wrist if i wanted to use the sights that way, maybe because i had a flashlight or something in ly left hand and couldn't grip a long weapon"

Verbatim record: [`inbox/2026-12-01-re8-hands-body-guns-collide-rest-gun-on-wrist.md`](../inbox/2026-12-01-re8-hands-body-guns-collide-rest-gun-on-wrist.md)

**What it'd take:** our own simple invisible shapes (rounded tubes for the forearms and hands, a few boxes per gun,
one for the magazine in hand) checked against each other every frame in our code, not the game's physics: when two
touch, the in-game one stops at the surface instead of passing through, with a give-way limit so the gun never drifts
far from the real hand. The real arm already holds the controller up; the job is making Ethan's forearm sit where the
real one is, so the rest lines up. A "braced" state when the gun lies on the free wrist could count as a two-handed
hold for steadiness and accuracy (ties in with *The right grip holds the gun ... accuracy comes from how you hold it*).
Short buzz on contact. Shapes tuned per gun with the poser tools.

Chosen by Tefa: 2026-12-26
