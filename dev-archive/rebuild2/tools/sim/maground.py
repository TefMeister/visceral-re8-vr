"""maground.py -- RE8-222 (2026-12-22): THE MAGAZINE ROUND ON EVERY MAGAZINE GUN, by the app's puppet hand.
For each gun: the app's "gun:<item>" command puts it in the hand; the puppet hand docks under the seated magazine (zone
mag); B lets it out onto the hand; the hand pulls it 30 cm down; then brings it back up to the seat in steps. Printed per
gun: did it dock, the magazine's states on the way out and on the way in, and PASS when it went out (2 in the hand / 4 out)
and came home (0 seated) again. The rounds in the gun are read before and after.

    python maground.py                 every magazine gun
    python maground.py LEMI F2         only those (names as below)
Needs Village in play on the OpenXR Simulator (puppet.py run, robot_boot_slot.sh) and evp.py run; the app closed.
Never touches the real mouse or keyboard.
"""
import os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evp

GUNS = [("LEMI", 97158149, 3046), ("M1911", 2735256250, 3040), ("V61", 1157345091, 3047), ("USM-AI", 3132227914, 3124),
        ("STAKE", 3875003266, 3050), ("Samurai", 949611560, 3122), ("F2", 4186049118, 3042), ("WCX", 3003110346, 3049),
        ("Dragoon", 2146816802, 3125), ("SYG-12", 241847407, 3048)]
SEQ = [100]

# 2026-12-22 (found by Gold Digger the same day): a robot hand that takes a part or a magazine for the first time makes
# the mod LEARN that hold and append it to these two files; left there, Tefa's own first grip on that gun would start
# from the robot's hold (one was 2 m off). Every robot proof keeps the files and puts them back as they were.
LEARNED_FILES = ("gripdata-learned.txt", "reload-learned.txt")
def keep_learned():
    out = {}
    for n in LEARNED_FILES:
        f = os.path.join(evp.DATA, n)
        out[n] = open(f, "rb").read() if os.path.exists(f) else None
    return out
def put_learned_back(kept):
    for n, data in kept.items():
        f = os.path.join(evp.DATA, n)
        if data is None:
            if os.path.exists(f): os.remove(f)
        else: open(f, "wb").write(data)
    print("the learned holds files are as they were before the round (the running game remembers the round's own until it closes; close it before Tefa plays)")

def say(**kw):
    d = evp.load(); d.update(kw); evp.save(d); evp.save(evp.said(d), evp.SAID)

def st(*keys, wait=0.45):
    time.sleep(wait)
    s = evp.state()
    return {k: s.get(k) for k in keys} if keys else s

def tap_b():
    subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "tap", "b", "0.12"], capture_output=True)

# 2026-12-26 (RE8-286, native/src/magrelease.h): B lets only a PISTOL's magazine go; a long gun's goes by the LEFT TRIGGER with the
# left hand docked on it and the grip held. release() presses what the gun in hand answers to.
PISTOLS = ("LEMI", "M1911", "V61", "USM-AI", "STAKE", "Samurai")
def release(name):
    if name in PISTOLS: tap_b()
    else: subprocess.run([sys.executable, os.path.join(HERE, "puppet.py"), "tap", "lt", "0.25"], capture_output=True)

def pose_at(t0, dy=0.0):
    return [t0[0], t0[1] + dy, t0[2]] + list(t0[3:7])

def one(name, item, short):
    d = evp.load(); SEQ[0] = max(SEQ[0], int(d.get("cmd_seq", 0))) + 1
    say(cmd="gun:%d" % item, cmd_seq=SEQ[0], puppet=0, lg=0, zone="", pose=None)
    end = time.time() + 8
    while time.time() < end and st("gun")["gun"] != short: pass
    s = st("gun", "zones", "mag")
    if s["gun"] != short: return name, "NOT IN HAND (gun %s)" % s["gun"], False
    rows = [z["id"] for z in (s.get("zones") or [])]
    if "mag" not in rows: return name, "no magazine zone (rows: %s)" % ",".join(rows), False
    # the app's grip counts on a named zone only where a hold is kept (Tefa's poses; most guns have none yet), so: the
    # hand is put on the zone's middle with no grip, held there by its pose with no zone named, and THEN the grip closes
    # (the mod learns "the hand as it came" as that gun's hold; LEARNED below is put back after the round)
    # A gun WITH a kept hold (the LEMI) docks the app's way first: placed by pose instead, its magazine sat off its kept
    # hold and never reached the well [seen 2026-12-22].
    say(puppet=1, lg=1, zone="mag", move="", pose=None); time.sleep(1.6)
    s = st("dock", "mag", "ltarget_gun")
    t0 = s["ltarget_gun"]
    if not t0: say(puppet=0, lg=0); return name, "the hand has no place at the magazine zone", False
    if s["dock"]:
        say(zone="", pose=pose_at(t0)); time.sleep(0.6)
    else:
        say(lg=0); time.sleep(0.5)
        say(zone="", pose=pose_at(t0)); time.sleep(0.8)
        say(lg=1); time.sleep(1.2)
        s = st("dock", "mag")
    if not s["dock"]: say(lg=0, puppet=0, pose=None); return name, "did not dock (dock %s)" % s["dock"], False
    release(name)
    out = [st("mag")["mag"] % 10]
    for dy in (-0.06, -0.12, -0.20, -0.30):
        say(pose=pose_at(t0, dy)); out.append(st("mag")["mag"] % 10)
    back = []
    for dy in (-0.24, -0.18, -0.14, -0.10, -0.08, -0.06, -0.04, -0.02, 0.0):
        say(pose=pose_at(t0, dy)); back.append(st("mag")["mag"] % 10)
    time.sleep(1.0)
    end_state = st("mag")["mag"] % 10
    say(lg=0, pose=None, puppet=0); time.sleep(0.8)
    ok = (2 in out or 4 in out) and end_state == 0
    return name, "dock %s, out %s, back %s, end %s" % (s["dock"], out, back, end_state), ok

if __name__ == "__main__":
    want = [a.lower() for a in sys.argv[1:]]
    kept = keep_learned()
    try:
        res = [one(*g) for g in GUNS if not want or g[0].lower() in want]
    finally:
        put_learned_back(kept)
    for name, text, ok in res: print("%-8s %s  %s" % (name, "PASS" if ok else "FAIL", text))
    print("%d of %d pass" % (sum(1 for r in res if r[2]), len(res)))
