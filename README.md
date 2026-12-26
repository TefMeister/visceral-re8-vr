# Visceral VR — Resident Evil Village

**Work in progress. There is nothing to download yet, and it may cause motion sickness.**

Hands-on VR for Resident Evil Village, on top of praydog's REFramework VR: guns you reload with your own hands,
holsters on the body, recoil and haptics.

## Where it stands (2026-12-23)

<!-- where it stands: copied by Lanes from the front page's row; change the row, not this line -->
**Newest (2026-12-26):** Started again from the plain game, rebuilt piece by piece as Tefa plays. Newest (build 318): on a pistol the left hand holds the magazine while one is in, and takes the gun in two hands while none is. Holding B opens eight drawn cards round your hand, each with its live ammo, and a longer grip at a holster draws a second weapon; that much is checked by the robot on the pretend headset, not worn yet. Written since and passing their own tests, not yet run in the game: two shells per grab for the shotguns, a magazine thrown away with the hand's swing, long-gun magazines let go by the left trigger, hand smoothing for guns only, and handgun accuracy that follows how the gun is held.
<!-- /where it stands -->

- **Started again on 2026-11-25, from the plain game.** The mod is being rebuilt piece by piece while Tefa plays the
  game from the beginning, so each part is made when it is needed and tried in play.
- **The first version** (October and November 2026) was a C++ port of Andyalpa's "Hands Off" pack, with manual reloads
  added. It is retired as a build; its features are being moved into the new one, one at a time and rewritten.
- **In the new build (309):** all ten magazine guns reload by hand, spare magazine and dropped magazine included; nine
  guns are racked by hand; both pump guns are pumped by hand; the bolt-action rifle's bolt can be worked by either hand
  while the other carries the rifle. These were checked with robot hands on a pretend headset. The newest parts have not
  been worn yet.
- **Still to move over:** among others the guns that open to load (revolvers, the grenade launcher), the handling
  sounds and the hand smoothing.

## Folders

| Folder | What it holds |
| --- | --- |
| `dev-archive/rebuild2/` | the mod as it is now: the C++ plugin, its Lua parts and the build script |
| `dev-archive/native/` | the first version's C++ code, kept to move features over from |
| `dev-archive/original-lua/` | Andyalpa's original pack, untouched, for reference |
| `modding-notes/` | dated notes, newest last |
| `engine-research/`, `external-research/` | what we know about the game's engine, and where outside facts come from |
| `ideas/fresh/` | new ideas copied here from the private ideas repo, not yet picked |
| `ideas/chosen/` | ideas Tefa has chosen to keep for this mod |

Its sister mods: [visceral-re2-vr](https://github.com/TefMeister/visceral-re2-vr) and
[visceral-re3-vr](https://github.com/TefMeister/visceral-re3-vr).

Credits: [CREDITS.md](CREDITS.md). A non-commercial fan project; you need your own copy of the game, and none of its
files are here.
