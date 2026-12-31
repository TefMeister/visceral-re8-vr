"""eyepair.py <label> [n]: are the two eyes equally bright? n pictures of BOTH eyes at once from the OpenXR Simulator, split in the middle:
each eye's brightness, right / left, and how far the pixels differ (0 = the same eye twice, not a stereo picture).
Needs "view_mode": "both" in %LOCALAPPDATA%/OpenXR-Simulator/settings.json BEFORE the game starts (2026-12-31: on "left" it hands out the
left eye whichever eye is asked for, and the eyes then look equal for a wrong reason). Look at the first picture: a chapter card is equal too."""
import sys, os, io, contextlib
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "native", "tools"))
import scope_measure as M, numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__)); label = sys.argv[1]; os.makedirs(os.path.join(here, "__pycache__", "eyepair"), exist_ok=True); n = int(sys.argv[2]) if len(sys.argv) > 2 else 3
L, R = [], []
for k in range(n):
    p = os.path.join(here, "__pycache__", "eyepair", f"{label}-{k}.png")
    with contextlib.redirect_stdout(io.StringIO()): ok = M.shot(p, "both") == 0
    if not ok: sys.exit("no picture from the simulator")
    a = np.asarray(Image.open(p).convert("RGB")).astype(float); w = a.shape[1] // 2
    l, r = a[:, :w], a[:, -w:]; L.append(l.reshape(-1, 3).mean(0)); R.append(r.reshape(-1, 3).mean(0)); diff = abs(l - r).mean()
l, r = np.mean(L, 0), np.mean(R, 0)
print(f"{label:20s} {a.shape[1]}x{a.shape[0]} left {l.mean():6.2f} right {r.mean():6.2f} right/left {r.mean()/max(l.mean(),.01):.3f} | left RGB {l.round(1)} right RGB {r.round(1)} | pixel difference {diff:.1f}")
