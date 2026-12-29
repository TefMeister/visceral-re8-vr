"""medhold.py -- a try of q_medhold.lua by hand: python medhold.py take|look|back|use ...   (each word in turn, a second apart)"""
import os, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import probe
Q = open(os.path.join(HERE, "q_medhold.lua"), encoding="utf-8").read()
for m in sys.argv[1:]: print(m, "->", probe.run(Q.replace("MODE\"", m + "\"", 1)).strip()); time.sleep(1.0)
