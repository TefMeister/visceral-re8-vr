"""setslidehold.py <hold line>: replace the LEMI's `slide` hold (the right-side rack, the slingshot) in the game's gripdata.txt."""
import sys
G = r"C:/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE/reframework/data/visceral_re8/gripdata.txt"
line = sys.argv[1]; key = " ".join(line.split()[:3]) + " "
L = open(G).read().split("\n"); n = 0
for i, l in enumerate(L):
    if " ".join(l.split()[:3]) + " " == key: L[i] = line; n += 1
open(G, "w").write("\n".join(L)); print("replaced", n)
