"""palmlook.py -- RE8-224 (2026-12-25): DO THE SPARE ROUNDS LIE INSIDE THE HAND? The robot takes a revolver's rounds at the pouch
and holds that palm up in front of its own eyes; one picture per turn of the hand.

    python palmlook.py handcannon|wolfsbane <folder> [2.6,3.2,3.8]     the numbers: palm_out_cm tried one after the other (breech.txt is put back)

The steps up to the pouch are breechround.py's own. Live numbers: palm_* in breech.txt (read again within 2 s).
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
"""
import atexit, os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import breechround as B, evp, gameshot, maground as M, rackround as R

class Seen(Exception): pass
# the hand in front of the eyes (they stand at 0, 1.7, 0 and look along -z), the fingers across the view, the palm toward it
LOOKS = {"left": [("across", [-0.10, 1.56, -0.34, -90, 0]), ("half", [-0.10, 1.56, -0.34, -50, 0]), ("up", [-0.06, 1.52, -0.32, -80, 50])],
         "right": [("across", [0.10, 1.56, -0.34, 90, 0]), ("half", [0.10, 1.56, -0.34, 50, 0]), ("up", [0.06, 1.52, -0.32, 80, 50])]}

def main():
    name, out = sys.argv[1].lower(), sys.argv[2]
    os.makedirs(out, exist_ok=True); atexit.register(M.put_learned_back, M.keep_learned())
    outs = sys.argv[3].split(",") if len(sys.argv) > 3 else []
    tune = os.path.join(evp.DATA, "breech.txt"); kept = open(tune, encoding="utf-8", newline="").read()
    take = B.pouch_rounds
    def pouch_then_look(side="left"):
        b = take(side); print("in the %s hand:" % side, B.short(b))
        for cm in outs or [None]:
            if cm is not None: open(tune, "w", encoding="utf-8", newline="").write(re.sub(r"(?m)^palm_out_cm .*$", "palm_out_cm %s" % cm, kept)); time.sleep(2.3)
            for word, pose in LOOKS[side]:
                R.pup("set", "%s=%s" % (side, ",".join("%.3f" % x for x in pose))); time.sleep(0.8)
                gameshot.grab()[0].save(os.path.join(out, "%s-%s%s.png" % (name, "" if cm is None else cm + "-", word))); print("picture: %s %s, in the palm %s" % (cm or "", word, B.br().get("in_palm")))
        raise Seen
    B.pouch_rounds = pouch_then_look
    R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); B.tell("gun:%d" % B.GUNS[name][0]); R.pup("hold", "village"); time.sleep(4)
    B.tell("rounds:12"); time.sleep(1.0)
    for _ in range(7):   # a full gun takes no rounds: shot empty first (into the wall in front)
        if B.br().get("loaded", 0) < 1: break
        R.pup("tap", "rt", "0.15"); time.sleep(0.9)
    print("before:", B.short(B.br()))
    m = R.hand_map(); R.pup("hold", "village"); time.sleep(1.2)
    try: {"handcannon": B.handcannon, "wolfsbane": B.wolfsbane}[name](m); print("the pouch was never reached")
    except Seen: pass
    finally:
        open(tune, "w", encoding="utf-8", newline="").write(kept)
        R.pup("set", "lg=0", "rg=0", "lt=0", "rt=0"); R.pup("hold", "village")

if __name__ == "__main__":
    if len(sys.argv) < 3: sys.exit(__doc__)
    main()
