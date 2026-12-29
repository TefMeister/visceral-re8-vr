"""knifetwice.py -- the knife put away at its own spot and drawn again there at once (Tefa's run of 2026-12-27, 23:07:56 to 23:07:58)
    python knifetwice.py [n] [seconds between]      Needs what knifeempty.py needs. About a minute.
"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import knifeempty as K, playround as T, rackround as R, seconds as S

if __name__ == "__main__":
    n, gap = int(sys.argv[1]) if len(sys.argv) > 1 else 4, float(sys.argv[2]) if len(sys.argv) > 2 else 0.4
    spot = T.spots()[K.where()]
    try:
        T.gun(97158149, 1.0); a, w = S.press(spot, 0.8); T.check("nife" in a, "the knife over the LEMI: '%s'" % a)
        for i in range(n):
            a, w = S.press(spot, 0.8); T.check(a == "", "put away: '%s'" % a); time.sleep(gap)
            n0 = T.log_len(); R.pup("set", "rg=1"); time.sleep(0.8); mid = T.name(); time.sleep(0.8); R.pup("set", "rg=0"); time.sleep(0.4); b = T.name()
            T.check("nife" in b, "drawn again: '%s' then '%s' | %s" % (mid, b, S.words(n0)[-150:]))
    finally: R.pup("set", "rg=0", "lg=0", "rt=0"); R.pup("hold", "village")
    print("PASS" if not T.bad else "FAIL: %d" % len(T.bad))
