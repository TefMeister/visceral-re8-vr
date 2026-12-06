"""guideproof.py -- the proof of the guided way in (2026-12-06, RE8-105, mod b211): a magazine at the well rides its tuned
path as far as the hand pushes it; past the track's finish mark the game takes it home; letting go before the mark drops it.

Needs Village in play on the OpenXR Simulator with the LEMI (puppet.py run, robot_boot_slot.sh 1) and evp.py run (the app
closed: two writers). The hand is the app's puppet hand, placed by "pose" in the gun's own space, so it moves exactly.
Steps: (1) the hand docks under the seated magazine (zone mag); (2) B: the magazine comes out onto the hand; (3) the hand
pulls it 30 cm down (out, and well clear of the well: it must be 3 cm outside the 9 cm well before it takes it again); (4) back up along
the gun's y to the seat in 2 cm steps, the state and the path step read after each; expected: "on its path" (6) at the
well, then "finished by the game" (7) past the mark, then seated (0). Then once more with the grip let go below the mark:
expected "falling" (3). tracks.json gets a finish mark at 24 for the run and is put back as it was.
"""
import json, os, shutil, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

TRACKS = os.path.join(evp.DATA, "tracks.json")
LOG = os.path.join(os.path.dirname(os.path.dirname(evp.DATA.rstrip("\\/"))), "..", "re2_framework_log.txt")

def say(**kw):
    d = evp.load(); d.update(kw); evp.save(d); evp.save(evp.said(d), evp.SAID)

def st(*keys):
    time.sleep(0.45)
    s = evp.state()
    return {k: s.get(k) for k in keys} if keys else s

def tap_b():
    subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "tap", "b", "0.25"], capture_output=True)

def pose_at(t0, dy=0.0, dz=0.0):
    return [t0[0], t0[1] + dy, t0[2] + dz] + list(t0[3:7])

def run(let_go_at=None):
    say(puppet=1, lg=1, zone="mag", move="", pose=None); time.sleep(1.5)
    s = st("dock", "mag", "ltarget_gun")
    print("docked:", s["dock"], "mag", s["mag"])
    t0 = s["ltarget_gun"]
    say(zone="", pose=pose_at(t0)); time.sleep(0.6)
    tap_b(); print("B:", st("mag"))
    for dy in (-0.04, -0.08, -0.12, -0.18, -0.24, -0.30):
        say(pose=pose_at(t0, dy)); print("  down %.2f:" % dy, st("mag"))
    seen = []
    for dy in (-0.26, -0.22, -0.18, -0.16, -0.14, -0.12, -0.10, -0.08, -0.06, -0.04, -0.02, 0.0):
        if let_go_at == "path" and seen and seen[-1] == 6:   # let go the moment it is on its path, before the mark
            say(lg=0); s = st("mag"); print("  let go at %.2f:" % dy, s); seen.append(s["mag"] % 10); break
        if let_go_at not in (None, "path") and dy >= let_go_at:
            say(lg=0); s = st("mag"); print("  let go at %.2f:" % dy, s); seen.append(s["mag"] % 10); break
        say(pose=pose_at(t0, dy)); s = st("mag"); seen.append(s["mag"] % 10); print("  up %.2f:" % dy, s)
    time.sleep(1.0)
    print("  after:", st("mag", "dock"))
    say(lg=0, pose=None, puppet=0); time.sleep(1.0)
    return seen

if __name__ == "__main__":
    shutil.copyfile(TRACKS, TRACKS + ".guideproof-backup")
    all_ = json.load(open(TRACKS))
    mv = all_["3046"]["mag-insert"]
    if not mv.get("finish"): mv["finish"] = 24        # Tefa's own mark is kept when there is one
    print("finish mark at", mv["finish"], "keys at", [k["at"] for k in mv.get("keys", [])])
    json.dump(all_, open(TRACKS + ".new", "w")); os.replace(TRACKS + ".new", TRACKS)
    try:
        print("== push it home")
        a = run()
        print("== let go below the mark")
        b = run(let_go_at="path")
    finally:
        shutil.copyfile(TRACKS + ".guideproof-backup", TRACKS); os.remove(TRACKS + ".guideproof-backup")
        print("tracks.json put back")
    # the finishing (7) lasts about a third of a second and may fall between two reads: home (0) after the path (6) is enough
    ok = 6 in a and 0 in a[a.index(6):] and 3 in b
    print("states pushing:", a, " letting go:", b, "->", "PASS" if ok else "FAIL")
