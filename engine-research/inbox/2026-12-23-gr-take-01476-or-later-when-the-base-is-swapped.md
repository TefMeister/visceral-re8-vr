# /gr → modding lane: when REFramework is next swapped, take nightly 01476 or later (our 01451 has a fault in the picture hand-over)

**From:** /gr check-in, 2026-12-23. **Dossier section:** the 2026-11-25 base ("nightly 01451 (22c713ce ...)"). **Board row:**
RE8-085 (DLSS as an option, from `pd-upscaler`).

The drop of 2026-12-12 said "01470 or later". Raise that to **01476 or later**: pull request #1898 (merged 2026-12-19) fixes a
description of the finished picture that had already expired when the headset's software reads it. Our 01451 has the fault,
and so does `pd-upscaler`, old and new `[measured 2026-12-23, read in the source]`. **No symptom of ours is tied to it.**

**Suggested change:** one line in the dossier beside the 01451 base; on RE8-085, "bring #1898 along". For RE8-246: the
loose-file loader has an open report about clearing its cache (#1920), and the same report shows that removing one hook on an
object can silence the others.

Topic: `external-research/topics/2026-12-23-reframework-hands-the-headset-a-dead-picture-description-fixed-in-01476.md`.
