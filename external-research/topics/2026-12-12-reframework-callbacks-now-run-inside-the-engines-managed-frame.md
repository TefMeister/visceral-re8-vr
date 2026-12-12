# REFramework's callbacks now run inside the engine's own "managed frame" (nightly 01470, 2026-12-11), and what else moved since our 01451

**For:** the from-zero Village install, which runs praydog's REFramework nightly **01451** (2026-11-23) under our native
plugin and our Lua scripts; the crash rows on the board (F-284, the title-screen crash of 2026-11-26, cause unknown);
any future nightly swap.

## What it is

In plain words: the game's scripting machine cleans up its short-lived objects in batches, at the end of what it calls a
*managed frame*. The game's own code always works inside such a frame. REFramework's callbacks (the Lua `re.on_frame`,
the plugin "application entry" callbacks, GUI drawing, `on_message`, threads a plugin starts itself) did **not**: there
the clean-up happened at once, and under heavy per-frame calls into the game an object could be thrown away while the
same thread was still handing out memory from the page it lived on. That is a use-after-free crash inside the engine's
own clean-up code `[reported]`.

- Reported as REFramework issue **#1910** (2026-12-07, RE4 remake, by a modder doing heavy per-frame combat calls from
  `re.on_frame`) `[reported]`.
- praydog's pull request **#1912** (merged 2026-12-11, nightly **01470**) reproduced it on RE4 and RE2 at the title
  screen with no save loaded: inside `re.on_frame` all three of the engine's frame counters read 0 in every frame
  measured, and 100 "store a new object, then clear it" pairs per frame crashed the game within about a second
  `[reported]`. The plugin application-entry callbacks, Lua GUI drawing, `hook_update`, plugin `on_message` and a
  plugin-owned thread crashed RE4 the same way within 13 to 18 s `[reported]`.
- The fix wraps every REFramework callback in an engine managed frame. The engine functions it needs are found at run
  time in **every supported game**, with no per-game patterns, so it is not RE4-only `[reported]`. Plugin API **1.17**
  adds `begin_managed_frame` / `end_managed_frame` so a plugin's **own thread** can open a frame too; plugins built
  against older headers load unchanged `[reported]`.

## Why it matters here

- Our native plugin does its per-frame work in an application-entry callback (`on_pre_application_entry("UpdateBehavior")`
  in `dev-archive/rebuild2/native/src/plugin.cpp`) and our Lua scripts call into the game every frame `[inferred-static]`.
  That is exactly the kind of caller #1912 says ran outside a frame. On 01451 the protection is absent.
- Our own MCP Game Bridge listens on its own pipe thread (`gamebridge/bridge.c`). It appears to hand work to the frame
  (an "on frame" wait exists) `[inferred-static]`; any bridge command that calls a game method **directly on the pipe
  thread** would be the "plugin-owned thread" case, which only the new 1.17 functions cover `[hypothesis]`.
- It does **not** obviously explain F-284: that crash was on one of the game's own worker threads with none of our code
  on it `[measured 2026-11-26, per FAULTS.md]`. Treat this as a general stability fix to have, not as F-284's cause.

## What else changed between 01451 and 01470 (praydog's master, about 190 commits)

Worth knowing before a swap; each from the commit titles `[reported]`:

- Lua fixes that change behaviour a script may lean on: a method called on a ValueType (a vector, a quaternion) got the
  wrong `this` in three of four call spellings (2026-11-27); a ValueType call made from inside a hook could change the
  call it interrupted; number arguments are now encoded by the parameter's type; managed object reads and writes are
  bounded by the object's real size; engine references are tracked per address instead of being released on garbage
  collection.
- Hooks: a struct result written by a pre-hook that skips the original was being overwritten (fixed 2026-11-27).
- Plugin API **1.16**: `method->get_param_modifiers` tells out/ref parameters from by-value ones (2026-11-29).
- D3D12 (Village's renderer): a swap chain created for **another window**, or a Present for another window, could reset
  REFramework or deadlock it (nightlies 01466, 01467). Relevant only if something inside the game process draws a
  second window `[hypothesis]`.
- Third-party warning: the Nexus page of a Village/Shadows of Rose third-person VR helper (a DLL plus Lua scripts) says a
  recent nightly **broke its bridge**, fixed in its v2.1 (2026-12-02) and tested on nightly **01465** `[reported, read
  through a search summary; the page refuses automated fetch]`. So a swap is not free for mixed DLL + Lua mods like ours.

## Next step it unlocks

1. A nightly swap (01470 or later) is now worth a planned, on-a-copy test: the old builds folder kept, the from-zero
   install backed up, our plugin and scripts run through the usual simulator checks. That is the tool check's (/gu) or
   a /pd decision, not research's.
2. Before that, a quick static look (no game) at our Lua scripts for ValueType method calls and hooks that skip the
   original, the two places most likely to behave differently.
3. If the bridge ever calls game methods on its own thread, wrap those calls in the 1.17 frame functions once on a
   nightly that has them.

## Sources

- praydog, REFramework pull request #1912 "Run REFramework's callbacks inside an engine managed frame (fixes #1910)",
  merged 2026-12-11 — https://github.com/praydog/REFramework/pull/1912
- REFramework issue #1910 (RE4 remake, managed frame and local-heap crashes from `on_frame`) —
  https://github.com/praydog/REFramework/issues/1910
- praydog, REFramework commit history 2026-11-17 to 2026-12-11 — https://github.com/praydog/REFramework/commits/master
- praydog, REFramework nightlies 01465, 01466, 01467, 01470 — https://github.com/praydog/REFramework-nightly/releases
- Nexus Mods, Resident Evil Village mod 784 (third-person gamepad VR fix, v2.1) —
  https://www.nexusmods.com/residentevilvillage/mods/784
