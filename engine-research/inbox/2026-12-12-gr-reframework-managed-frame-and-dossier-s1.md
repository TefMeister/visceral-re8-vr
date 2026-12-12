# /gr → engine-research: dossier §1 names an old REFramework build; nightly 01470 adds a managed-frame fix that covers our callbacks

**From:** /gr check-in, 2026-12-12. **Dossier section:** §1 "The REFramework build in use".

§1 still says:

> `dinput8.dll` 76298bd (praydog's pd-upscaler / DLSS loader build, 2026-03-11 package ...). **No .NET support** ...

The board (2026-11-25, from zero) says the Village folder now runs **praydog's REFramework nightly 01451**. Since then
praydog has published 01465, 01466, 01467 and **01470** (2026-12-11). 01470 runs every REFramework callback (Lua
`re.on_frame`, the plugin application-entry callbacks like our `UpdateBehavior` one, GUI drawing, `on_message`) inside the
engine's own managed frame, fixing a use-after-free crash under heavy per-frame calls into the game, and adds plugin API
1.17 so a plugin's own thread can open a frame `[reported]`.

Topic: `external-research/topics/2026-12-12-reframework-callbacks-now-run-inside-the-engines-managed-frame.md`.

**Suggested change:** bring §1 up to date with the build actually installed (01451, and whether .NET now works on it), and
add one line that 01470 or later carries the managed-frame fix, to be weighed at the next nightly swap (on a copy; a
third-party Village VR helper reports a nightly between 01451 and 01465 broke its DLL + Lua bridge).
