# REFramework handed the headset a picture description that had already expired; fixed in nightly 01476, ours is 01451

**Status:** 🆕 new · **Priority:** medium. It is a real fault in the layer under our mod, with no symptom of ours tied to it.
It changes **which** REFramework to take when the base is next swapped.

Read online on 2026-12-23. Nothing downloaded, nothing copied.

## The fault

Every frame, the program describes the finished picture (a "projection layer") and hands the runtime a list pointing at
that description. In REFramework the description was created **inside** a block of code that ends before the hand-over, so
by the time the runtime reads it, the memory it sits in is free for anything else to use.

- Fixed by armax9 in pull request #1898, merged 2026-12-19 (`726412df`), first in **nightly 01476** `[reported 2026-12-23]`.
- **Our installed nightly 01451 (`22c713ce`) has the fault:** in `src/mods/vr/runtimes/OpenXR.cpp` the description is made at
  line 1321 inside the "should we draw" block, its address is stored at 1325, and the list is read at 1338. The fixed version
  makes it at line 1304, before the block `[measured 2026-12-23, by reading both versions]`.
- The `pd-upscaler` branch (the DLSS road, RE8-085) has it too, in our old March base 76298bd and in the newest
  (2026-10-11) `[measured 2026-12-23]`.

**What it is not:** proof of anything we see. The author showed it with a memory checker, not in a running game. A freed
spot is usually still intact a moment later, which is why everybody's games have worked. If it ever bites, it would look like
a wrong or missing picture for a frame, or an error from the headset's software `[hypothesis]`.

## What else changed since our 01451

- 01470 (topic of 2026-12-12): callbacks inside the engine's managed frame. **Follow-ups of 2026-12-18** put a script's
  first load, its first frame and a plugin's start inside such a frame too.
- 2026-12-13, `c79beac7` (issue #1916): crashes with code 0xC0000409 from its file handling, fixed.
- 2026-12-17, #1902: a hooked job could get another job's function back; seen in Onimusha.
- Several fixes to its .NET side (#1922 to #1925), for plugins written in C#.
- **Still open:** #1920, four separate fixes. One matters to us: removing one hook on an object's method **drops every other
  hook on that object**, shown by its author in RE4. Another concerns clearing the **loose-file loader's** cache. RE8-246 wants our
  own pictures on the menu cards, and one road for that is this loader (off today). Also open: #1921, #1926, #1927.
- `kananlib`, the library under it: nothing since 2026-12-01.

## Next step it unlocks

1. When the base is next swapped (its own numbered build, nothing else changed in it), take **01476 or later**, not 01470.
2. If RE8-085 (DLSS as an option) is built from `pd-upscaler`, bring this fix along: move the one line out of the block.
3. If a hook of ours goes silent after another is removed on the same object, think of #1920 first.
