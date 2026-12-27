# 2026-12-27c: Tefa wore b323: his answers to the seven looks, six faults, one request, one idea

Build PC, evening. b323 (library b317) in the headset, Tefa at the controllers. Nothing was built after it in this session.

## 1. Tefa's words, whole

> B still automatically reloads the shotgun, so does the last shot. the hammer mechanism of the shotgun doesn't move with the manual racking, it still moves after a shot and follows the game's pump action timing. 1 works like it should, i don't have anything with a seated mag though. gun swings back smoothly when i let go of LG 2 feels great i like it, some don't at all 3 it does and can be switched off in the menu options in game 4 cannot get the left hand to dock at all, left hand should follow the mag that goes into the gun and get docked on it, with a hand pose that looks like i'm holding on to the grip, where actually it's masked holding on to the mag, but it doesn't do that either, and i pressed LG around the mag area and nothing so far 5 perfect! 6 long press only produces a med bottle at both shoulders and nothing at right hip. when i grabbed at the health potion at the back right holster, it spent it automatically - after i let go of RG i think - it should only work with RT press - but after that, knife comes out of left shoulder - should be right hip, and mine comes out of right shoulder, should be left shoulder. having a gun in hand and long pressing a holster spot just puts the gun away, instead of swapping for a sub weapon lets call these. having a SW in hand and single rg press in a holster zone gave a weapon straight away 7 it does. feels really good to use it all like this! one thing to add to ideas is having users set their own holster zones with sliders in the VR options screen - it would be great if that tab would let them view ethan from 8 different angles left and right, so his whole headless body is seen from a reasonable distance, and holster zones show up one by one as the user selects it, then tunes it. but, that is an idea to try when we are closer to finishing this.

The numbers are the list printed for him: 1 RE8-346 / RE8-344 (the left hand steers a long gun), 2 RE8-227 / RE8-295 (smoothing),
3 RE8-220 / RE8-343 (does the game's weapon cross show), 4 RE8-285 (the LEMI's two-handed hold with the magazine out), 5 RE8-268
(the left hand's return after a shotgun's own reload), 6 RE8-270 / RE8-275 (knife by the long grip press, gun by the short),
7 RE8-284 (the LEMI still wants its rack after a swap).

## 2. What it means, row by row

| look | Tefa | what was done |
| --- | --- | --- |
| 1 RE8-346 | the front works "like it should", the swing back is smooth; **the magazine hold not tried** (no magazine gun with him) | row kept open for the magazine hold alone `[verified-live 2026-12-27, Tefa, the front]` |
| 2 RE8-227 / RE8-295 | "feels great i like it, some don't at all" | CLOSED after his answer: some PEOPLE do not like smoothing, so it must be optional |
| 3 RE8-220 / RE8-343 | the game's own weapon cross DOES show; it can be switched off in the game's own options menu | `[reported, Tefa]`: our hide (crosshide) does not hold everywhere; the game has a setting for it. Next: find that setting in the game's config and switch it off from the mod (no game needed to find it) |
| 4 RE8-285 | the left hand cannot be docked at all with the magazine out | fault F-726. The robot had seen it dock (2026-12-26): by the PREFERENCES rule Tefa's report is the observation, the robot's steering onto the zone is what is suspect (it puts the palm inside the zone's middle; a worn hand comes from outside) |
| 4, the request | the left hand should follow the magazine into the gun and stay docked on it, posed as if holding the grip | new row RE8-353 |
| 5 RE8-268 | "perfect!" | CLOSED with his word |
| 6 RE8-270 / RE8-275 | long press: only a med bottle at both shoulders, nothing at the right hip; the med is drunk by itself on letting go of RG (should need RT); knife comes from the left shoulder (should be the right hip), mine from the right shoulder (should be the left shoulder); a gun in hand + long press only puts the gun away (should swap for the sub weapon); a sub weapon in hand + a short press gave a weapon at once | faults F-727, F-728, F-729. **"SUB WEAPONS" (SW)** is Tefa's name from now on for the knife, bomb, mine and med |
| 7 RE8-284 | "it does. feels really good to use it all like this!" | ticked with his word |
| before the list | B still starts the shotgun's own reload, and so does the last shot; the pump does not move with the manual racking, it moves after the shot on the game's timing | faults F-724, F-725 |
| the idea | players set their own holster zones with sliders on the VR options screen, headless Ethan seen from 8 angles, one zone at a time; "an idea to try when we are closer to finishing this" | RE8-354, on the ideas page, raw |

## 3. Not established

- (answered the same evening) The shotgun was the **M1897**: "11 1897". And look 2: "10 i mean some people don't like smoothing at all, that's why i has to be optional": RE8-227 and RE8-295 closed with his words; smoothing stays optional (smooth.txt, the options screen).
- Whether F-724 is the B rule of RE8-286 (long guns: B must not release / reload) not reaching the shotguns' own reload, or
  the game's auto-reload on empty: read reload.cpp's B path and the game's reload request for a ROUND-loaded gun first.
- F-725: partmove drives the pump joint while the hand pulls; "does not move" in the headset against pumpround's PASS on the
  simulator says the robot's check reads the number (pulled), not the drawn joint: look at the drawn joint in a picture.
- Nothing here was looked at in the source yet.
