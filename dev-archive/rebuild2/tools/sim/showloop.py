# 2026-12-20 (RE8-200): kept from the LEMI thumb fix; see modding-notes/HAND-HOLD-PLAYBOOK.md
"""Slow rack loop for Tefa to watch: grab, pull 0->60 over 3 s, hold, let go, repeat. Ends when showloop.stop exists."""
import os, sys, time
sys.path.insert(0, os.path.expanduser("~/github-backups/visceral-re8-vr/dev-archive/rebuild2/tools/sim"))
from partproof import setcmd
ROW = sys.argv[1] if len(sys.argv) > 1 else "slide-left"; MOVE = sys.argv[2] if len(sys.argv) > 2 else "rack-left"
STOP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "showloop.stop")
if os.path.exists(STOP): os.remove(STOP)
while not os.path.exists(STOP):
    setcmd(puppet=1, lg=1, zone=ROW, move=MOVE, step=0); time.sleep(2.0)
    for s in range(0, 61, 2): setcmd(step=s); time.sleep(0.1)
    time.sleep(1.5)
    setcmd(lg=0, move="", step=0); time.sleep(2.0)
setcmd(lg=1, step=0); print("stopped")
