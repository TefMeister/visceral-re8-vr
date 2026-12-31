# 2026-12-31, /pd (Fable, no game run): what grows over a long run of Village? The graphics card's memory, slowly; nothing else (RE8-320, first step)

[ID RE8-320]. **The game was not launched.** Read: the always-on collector's samples of every shelved run (one row about every 6 s). Tool and table:
`dev-archive/recon/2026-12-31-what-grows/` (`grows.py`, `runs-of-20-minutes.txt`).

## What the shelves say `[measured 2026-12-31, 30 runs of 20 minutes or more, 24 with numbers; 2026-11-23 to 2026-12-31]`

- **The processor's share does not climb** over a run (first third against last third: level or a little down in every run), and **the number of threads is flat**.
- **The graphics card's memory in use climbs in nearly every run, and the memory the game has reserved climbs with it by the same amount**: 22 of 24 runs. In the
  runs of 40 minutes or more: +100 to +1,700 MB an hour, about +500 MB an hour in the middle. Highest seen: 12.8 GB on the card (2026-11-23, a 44 minute run that
  started at 12.3 GB); December's runs start at 6 to 7.5 GB and end below 9 GB.
- The card's share of work is level. Working memory falls in four long runs (Windows trims it while the game sits), which says nothing.
- So in these runs nothing had yet run out: the card has 16 GB. At +500 MB an hour from 7 GB, the card would be full after many hours, at November's 12 GB after
  four to six. That fits "the longer it has not been shut down" `[hypothesis]`, and it is the only thing found growing.

## Not established

- **Whose memory it is**: the game's own (it streams pictures in as places are visited, which also climbs and is harmless) or ours (the scope's picture, the hands,
  anything we make on the card and do not give back). The samples cannot tell. The test that can: the same save standing still for 30 minutes with the mod and without.
- Frame times over a run: the collector's samples hold none; the mod's own once-a-second line is in the game's log only for the newest run. A frame-time column in the
  samples is the piece of the idea's probe that is still missing.
- The reading of our own code for things that only get longer (the job's second half) was not done in this session.
