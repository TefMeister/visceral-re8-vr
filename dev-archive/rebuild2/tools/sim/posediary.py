"""posediary.py -- 2026-12-20 (Tefa: "ride along and see what i'm doing ... i'll always save the milestone ones by hand ... and
i'll save a complete one separately so you can learn what a complete thing looks like for each weapon type").

The Enhanced VR Presence app's recorder (enhanced-vr-presence app/PoseDiary.cs) writes every change Tefa makes while tuning
hands to <game>\\reframework\\data\\hand_poser\\pose_diary.jsonl; SAVE MILESTONE / SAVE COMPLETE keep copies in
hand_poser\\milestones\\<gun>\\ and hand_poser\\complete\\<gun> <time>\\. This reads them.

    python posediary.py summary [since YYYY-MM-DD]   per file: how many changes, which numbers moved most, start -> end;
                                                     the milestones and complete guns marked, in order
    python posediary.py keep                         copy the diary, the milestones and the complete guns into this repo's
                                                     pose-library/ (kept on GitHub; nothing in the game folder is touched)
Read HAND-HOLD-PLAYBOOK.md (modding-notes) for how they are used: a new gun starts from Tefa's COMPLETE gun of the same kind.
"""
import collections, json, os, shutil, sys
DATA = os.environ.get("POSE_DATA") or r"C:\Steam\steamapps\common\Resident Evil Village BIOHAZARD VILLAGE\reframework\data\hand_poser"
REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..", "pose-library"))

def lines(since=""):
    for name in sorted(os.listdir(DATA)) if os.path.isdir(DATA) else []:
        if not (name.startswith("pose_diary") and name.endswith(".jsonl")): continue
        for l in open(os.path.join(DATA, name), encoding="utf-8"):
            try: d = json.loads(l)
            except ValueError: continue
            if d.get("t", "") >= since: yield d

def summary(since=""):
    per = collections.OrderedDict(); marks = []
    for d in lines(since):
        if d.get("what") in ("MILESTONE", "COMPLETE"): marks.append(d); continue
        f = per.setdefault(d.get("file", "?"), {"n": 0, "first": d["t"], "last": d["t"], "moved": collections.Counter(), "start": {}, "end": {}, "spots": set()})
        f["n"] += 1; f["last"] = d["t"]; f["spots"].add("%s / %s" % (d.get("lspot", ""), d.get("rspot", "")))
        for c in d.get("changes", []):
            k, a, b = c
            f["moved"][k] += 1; f["start"].setdefault(k, a); f["end"][k] = b
    for name, f in per.items():
        print("\n%s: %d change(s), %s .. %s, hands at %s" % (name, f["n"], f["first"], f["last"], ", ".join(sorted(f["spots"]))))
        for k, n in f["moved"].most_common(12):
            print("   %-40s %3d times   %s -> %s" % (k, n, f["start"][k], f["end"][k]))
    print("\nMarked by Tefa:")
    for m in marks: print("   %s  %s  %s  %s" % (m["t"], m["what"], m.get("gun", ""), m.get("kept", "")))
    if not marks: print("   none yet")

def keep():
    os.makedirs(REPO, exist_ok=True); n = 0
    for name in os.listdir(DATA) if os.path.isdir(DATA) else []:
        src = os.path.join(DATA, name)
        if name.startswith("pose_diary") and name.endswith(".jsonl"): shutil.copy2(src, os.path.join(REPO, name)); n += 1
        elif name in ("milestones", "complete") and os.path.isdir(src):
            shutil.copytree(src, os.path.join(REPO, name), dirs_exist_ok=True); n += 1
    print("kept into %s (%d item(s))" % (REPO, n))

if __name__ == "__main__":
    a = sys.argv[1:]
    if not a or a[0] == "summary": summary(a[2] if len(a) > 2 and a[1] == "since" else "")
    elif a[0] == "keep": keep()
