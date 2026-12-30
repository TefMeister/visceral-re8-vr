"""lemishot.py -- RE8-273 (2026-12-30): WHERE THE GAME'S SHOT BREAKS WITH THE LEMI IN THE LEFT HAND (IndexOutOfRangeException in shoot). Half a minute.
    python lemishot.py
The calls inside a shot, in order (q_shot_watch.lua), for the LEMI fired by RT in the right hand and by LT in the left: the first one missing is the place.
Puts the LEMI back into its holster (q_slot.lua) at the end."""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import playround as P, rackround as R, secondgun as G, spareshot as S
def tail(t, n=2): return " || ".join(t.strip().split("\n")[-n:])
reslot = G.reslot
if __name__ == "__main__":
    if G.spare().get("out"): G.press()
    P.gun(G.LEMI, 3.5); R.load(4); G.ask("q_shot_watch.lua"); G.ask("q_shot_watch.lua")
    R.pup("set", "rt=1"); time.sleep(0.3); R.pup("set", "rt=0"); time.sleep(0.9); print("RIGHT:", tail(G.ask("q_shot_watch.lua")))
    print("unslot", G.unslot(G.LEMI)); P.gun(G.M1911, 3.5); print(G.press()[-90:]); G.mirrored_hold(); G.ask("q_shot_watch.lua")
    n0 = P.log_len(); R.pup("set", "lt=1"); time.sleep(0.3); R.pup("set", "lt=0"); time.sleep(0.9); print("LEFT:", tail(G.ask("q_shot_watch.lua"))); print(" / ".join(l[:120] for l in P.log_since(n0, "sparefire:")))
    a = S.look(); R.pup("set", "rt=1"); time.sleep(0.4); R.pup("set", "rt=0"); time.sleep(1.0); b = S.look(); print("the M1911 in the RIGHT hand, RT 0.4 s beside the spare: rounds (LEMI, M1911 as spareshot counts them)", a[:2], "->", b[:2])
    G.press(); a = S.look(); R.pup("set", "rt=1"); time.sleep(0.4); R.pup("set", "rt=0"); time.sleep(1.0); b = S.look(); print("... and with no spare out:", a[:2], "->", b[:2])
    P.gun(G.LEMI, 3.0); print("back in its holster:", reslot(G.LEMI)); R.pup("hold", "village")
