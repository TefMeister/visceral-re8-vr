# dev-archive — Visceral RE8 working source

| Folder | What it holds |
| --- | --- |
| `rebuild2/` | **the mod as it is now**, started again from the plain game on 2026-11-25: the plugin (`native/src/`) and `tools/build.sh` |
| `original-lua/` | Andyalpa's "Hands Off" pack for Resident Evil Village, exactly as received on 2026-10-15 (`MANIFEST.sha256`). The reference for the port; never edited. |
| `native/` | the first version (October and November 2026), retired as a build and kept to move features over from: a REFramework plugin (`src/`), the bridge and menu Lua (`lua/`), our copy of praydog's `re8_vr.lua` with stand-down switches, and `tools/build.sh` |

Build: `bash dev-archive/rebuild2/tools/build.sh` (Visual Studio 2022 Build Tools, CMake).

The first version's plan and port order: `modding-notes/2026-10-15-hands-off-port-plan.md`.
