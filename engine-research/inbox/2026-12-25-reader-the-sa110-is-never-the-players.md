# The SA-110 is never the player's (reader, 2026-12-25)

**Drop it from the list.** The files know it only as a gun of the Hound Wolf Squad.

- The player reads the name in one place: the model viewer in the bonus menu, `Bonus_ModelWeapon_26` = "SA110 Sniper Rifle (HWS only)". The game says it itself:
  HWS only. The squad's other guns carry the same words (MA51 GQ Custom, GL7, PT Machine Gun) `[measured]`.
- There is no item of that name: none of the 27 `Item_weapon_...` texts (000 to 026) is it. Four of them (008, 015, 016, 025) are cut texts with no name `[measured]`.
  So it has no item number and no ri number.
- Its model is `it02_075_Sniperrifle_HoundWolf` `[inferred-static]`: the only squad sniper rifle, shown by figure gl2760, which fits text 26 in the viewer's numbering.
- That model is named by a squad figure (em4120), its own viewer figure, and four copies of one scene where the squad's guns stand together. None of the
  337 item prefabs names it; an item in the case needs one `[measured: every prefab, scene and data file up to 30 MB; locked entries skipped]`.
- Its moving parts: `Bolt`, `Trgger` (their spelling), two scope lids, `Cartridge`. No `Magazine` and no `Slide` part `[measured]`.
- Chris's part and the Mercenaries: with no item there is nothing to put in the case. Their gun lists themselves were not read `[inferred-static]`.

What our notes may have meant by it: the player's bolt rifle is the F2 (ri3042), the Dragoon (ri3125) is Chris's `[hypothesis]`. The section "The SA-110" in
`modding-notes/2026-12-25-guns-that-open-to-load.md` ("needs one look with the game running") can be closed with this.
