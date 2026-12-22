# The bolt's lift, the spent case at the back, the magazine on the floor (b295, b296)

2026-12-22, rebuild 2, Fable, pretend headset (OpenXR Simulator + VR Bench, the robot's hands). Follows note
2026-12-22d. Features RE8-223 and RE8-222. Nothing here has been worn by Tefa.

## 1. Robot runs that closed leftovers, no code changed

| tool | gun | result |
| --- | --- | --- |
| `pumpround.py` | W870 | refused, pumped, fired, due again: PASS `[verified-live 2026-12-22, n=1]` |
| `rackround.py` | USM-AI, STAKE, Samurai Edge | magazine from the pouch in, rack due, racked, shut, one shot: PASS each `[verified-live 2026-12-22, n=1 each]` |
| `rackround.py` | WCX, Dragoon | the same: PASS `[n=1 each]` |
| `rackround.py` | SYG-12 | magazine from the pouch in (rack due, 10 kept); then the robot's hand docked on the MAGAZINE zone, not the charging handle: no rack. The same overlap as the F2's. |

The three pistols "the robot missed the well" on this morning needed no script fix: `hand_map()` (b293) had already
cured it. With `boltproof.py` (F2) every one of the ten magazine guns has now taken a fresh magazine from the pouch by
the robot's own hand: the "spare from the pouch on the nine other guns" leftover of RE8-222 is done.

## 2. b295: the bolt's lift, the spent case, the wording (RE8-223)

**The lift** (`partmove.cpp`). The old build's knowledge (its `rack.cpp`, worn 2026-10-19 / 10-24 `[reported]`): the F2's
bolt is the joint `Slide`; it turns about its own z, -60 degrees ("+60 went into the gun"), on a timer of 0.12 s and NOT
by the hand's turn (the controllers' turn readings jumped). Rebuilt on rebuild 2's one number:
- the bolt is up while a hand has it (LT on the docked part, or the app's slider) or while it is off home (more than 8 %);
- the hand's pull only starts once it is up (the pull's zero follows the hand until then);
- pulled past half and home again under 8 %: the stroke is over, it turns down and stays down until LT is let go;
- written with the slide's place in one ask (`jointwriter::ask_joint_local`), one more frame at rest after the way down.
State for tools: `"part":{..., "turn":0..1}`.

**The spent case** (`eject.cpp`, new). The game throws the case through `app.WeaponCore.ejectCartridge()`. Measured
today: the call comes about 0.5 s AFTER the shot (M1897: shot 13:05:17.31, the held-back call .84)
`[measured 2026-12-22, n=3 shots over two guns]`. For a pump or bolt gun in hand the call is skipped (the hook compares
one address) and made by `rack.cpp` when the part reaches the back. Log on the F2: "the case stays in the gun at the
shot", then at the back "the spent case is thrown now (#1)" `[verified-live 2026-12-22, n=1]`. NOT SEEN BY EYE: whether a
case really flies at that moment (the old build never saw it either). Switch `eject` in off.txt.

**The wording**: `rack.cpp` says "bolt" / "BOLTED" for a bolt.

**Proof** `tools/sim/boltproof.py` (the robot's hand puts the magazine in, the app's hand works the bolt: the robot's own
hand lands in the magazine zone on this gun): rack due (4 kept) -> lift 1.00 at the back, 0.00 after -> racked -> shot ->
second shot refused -> case held back -> bolt worked, case thrown at the back -> shot. PASS `[verified-live, n=1]`.
`pumpround.py` M1897 still PASS on b295.

## 3. Things learned on the way

- **A gun given by the app's `gun:` command is EMPTY, and the first RT is a dry pull**: `kick` still logs "the shot is
  over" for it, and the GAME then reloads a shotgun by itself (0 -> 5 shells). So `pumpround.py`'s "shot 1" on a given
  gun is not a shot; its PASS still holds (refused, pumped, a real shot, due). `[measured 2026-12-22, n=2: W870, M1897]`
- **The game's own reload is only skipped for magazine guns** (`reload.cpp` `g_block`: `Reload::MAG`). An empty pump
  shotgun reloads itself on a trigger pull. Tefa is asked whether shotguns should be by hand only.
- **After a shot the F2's bolt runs by itself once** (the game's own after-shot motion moves `Slide`; our lift follows
  it: "the bolt is up / down" in the log with nobody on it), then it waits for the hand. The old build cut that motion
  (ids 24xx) at frame 8 in Lua. Not done here: a board leftover.
- **An app-slider move with no row in tracks.json has 60 steps** (`puppet.cpp` DEFAULT_STEPS); the state's `steps` key is
  the magazine move's, not the part's.
- **The REFramework connector does not answer on the simulator today** ("pipe not connected"): nothing was probed live.

## 4. b296: the dropped magazine lies on the floor (RE8-222)

`floormag.cpp` (new) + a second magazine copy per gun in the pool (`pool.h` `mag_copy(..., which = 1, gun)`; pool.cpp is
at 799 lines). `reload.cpp` asks `floormag::reached()` while its magazine falls and hands it over with `land()`.
No ray cast (the plugin has none; praydog's Lua has one): the floor is the height of the player's own object.
- **The play space's floor (room point 0,0,0) is NOT the game's floor**: 9 cm under it in the church save (body
  -34.331, room floor -34.421) `[measured 2026-12-22, n=1]`. The first build laid the magazine there, unseen.
- Tuning without a rebuild: `floormag.txt` in the data folder: lift cm, seconds, on its side 1/0, long axis 0/1/2.

(What the pictures showed is in section 5.)

## 5. What the pictures showed (b296)

- Lift 1.5 cm: nothing to see on the church's carpet (the magazine sank into it). Lift 30 cm, as it fell: a small
  magazine hanging above the carpet in front of the feet: so it IS drawn. Lift 3 cm, laid on its side about the joint's
  y axis: it lies on the carpet (M1911 and LEMI, one picture each) `[verified-live 2026-12-22, n=2, simulator]`.
  3 cm is now built in.
- A look straight down hides the spot (the body stands under the head); the picture is taken with the gun hand out of
  the way and the head pitched 50 degrees down.
- `floorround.py` (robot): a fresh magazine from the pouch in, B with nobody under it, the magazine lands a few cm above
  the floor straight under the gun, it stays with another gun in hand: PASS on the final build (LEMI); `rackround.py`
  M1911 and `boltproof.py` F2 PASS on the same build.

Limits, said plainly: one lying magazine per gun (the next drop takes its place), 60 s, no bounce, no throw speed, no
sound, no ray (on stairs it lies at the height of Ethan's feet), gone on a load.

## 6. What is NOT established

- Nothing worn. The lift's look (does the handle turn the right way round on the nightly?) was not judged: the
  robot's pictures of the F2 were too dark and the hand covered the bolt.
- Whether a case is seen flying when the pump / bolt is at the back.
- The kept rounds still do not survive a save made while a rack is due (no save hook is known; the connector was down).
- The right hand on the bolt is not built: Tefa is asked first (move the zones, or build it).

## 7. The reader's two reports (engine-research/inbox, 2026-12-22)

`2026-12-22-reader-old-bolt-eject-throw.md` (used above) and `2026-12-22-reader-guns-that-open-to-load.md` (for
RE8-224: the Handcannon's drum was never drawn moving; the Wolfsbane's cover is the most worn of the three; the GM 79's
coloured rounds were our own meshes; rebuild 2 has no zone, no part and no pool copy for any of the three yet).
