"""scope_try.py in <folder> | out -- RE8-345: the scope release v1.1.5's own files beside rebuild 2, for a run on the pretend headset, and out again by list.
    gh release download v1.1.5 -R TefMeister/re-village-scope-vr   (unpack it in a folder of its own; <folder> = that folder)
in:  copies only files that are NOT in the game folder yet (stops if one is), leaves the four re8_vrz_* scripts out (rebuild 2 has its own hands).
out: takes away exactly the files it put in; files the scope made or changed are moved beside this script (__pycache__/scope_try_made).
The game closed both times. Then: robot_boot_slot.sh church-lemi, scopeglass.py. ALWAYS out again before a build for Tefa."""
import glob, hashlib, os, shutil, sys
HERE = os.path.dirname(os.path.abspath(__file__)); G = "C:/Steam/steamapps/common/Resident Evil Village BIOHAZARD VILLAGE"
P = HERE + "/__pycache__"; LIST = P + "/scope_try_list.txt"; KEEP = P + "/scope_try_made"; FROM = P + "/scope_try_from.txt"; os.makedirs(P, exist_ok=True)
if len(sys.argv) < 2 or sys.argv[1] not in ("in", "out") or (sys.argv[1] == "in" and len(sys.argv) < 3): sys.exit(__doc__)
if sys.argv[1] == "in": open(FROM, "w").write(glob.glob(sys.argv[2] + "/Resident*")[0])
SRC = open(FROM).read()
sha = lambda p: hashlib.sha256(open(p, "rb").read()).hexdigest()
def files():
    for d, _, fs in os.walk(SRC):
        for f in fs:
            rel = os.path.relpath(os.path.join(d, f), SRC).replace("\\", "/")
            if "/re8_vrz_" not in rel: yield rel
if sys.argv[1] == "in":
    rels = list(files()); there = [r for r in rels if os.path.exists(G + "/" + r)]
    if there: sys.exit("already in the game folder, nothing copied: " + ", ".join(there))
    dirs = [d for d in ("natives/stm/movie/rtex", "natives/stm/movie", "natives/stm", "natives", "reframework/autorun/re8scope") if not os.path.isdir(G + "/" + d)]
    open(LIST, "w").write("\n".join(rels) + "\n--dirs\n" + "\n".join(dirs) + "\n")
    for r in rels: os.makedirs(os.path.dirname(G + "/" + r), exist_ok=True); shutil.copy2(SRC + "/" + r, G + "/" + r)
    print("in: %d files; new folders: %s" % (len(rels), dirs))
else:
    a, b = open(LIST).read().split("--dirs\n"); rels, dirs = a.split("\n")[:-1], b.split()
    os.makedirs(KEEP, exist_ok=True); gone = kept = 0
    for r in rels:
        p = G + "/" + r
        if not os.path.exists(p): continue
        if sha(p) == sha(SRC + "/" + r): os.remove(p); gone += 1
        else: shutil.move(p, KEEP + "/" + os.path.basename(p)); kept += 1
    made = [p for pat in ("/reframework/data/re_scope_*", "/reframework/re_scope_*", "/reframework/data/re8_scope*") for p in glob.glob(G + pat)]
    for p in made: shutil.move(p, KEEP + "/" + os.path.basename(p))
    for d in dirs:
        if os.path.isdir(G + "/" + d) and not os.listdir(G + "/" + d): os.rmdir(G + "/" + d)
    print("out: %d taken away, %d changed ones and %d made by the scope moved to KEEP; folders left: %s" % (gone, kept, len(made), [d for d in dirs if os.path.isdir(G + "/" + d)]))
