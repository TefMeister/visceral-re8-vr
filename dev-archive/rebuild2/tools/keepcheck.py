"""keepcheck.py -- is a "keep" file in the game folder really tuned, or only an old default of ours? (2026-12-29, F-727)

    python keepcheck.py <source, relative to rebuild2/> <the file in the game folder> <the record file>

files.txt marks what is tuned in play "keep": install.sh never wrote over it. So a file nobody had ever touched stayed at the FIRST
default for good: the holsters still gave the first guess of the sub weapons two days after the answer had gone into the source.
A copy that equals ANY version this repo ever committed was never tuned. One word is printed:
    same         it is today's default already
    old-default  it equals an older committed version: install.sh backs it up and puts today's default in
    tuned        it equals none: it stays. If our default changed since the last install a second line says so (the record file keeps
                 which default stood beside it): look by hand what is new in it
Line ends and the blanks at the end of the file do not count. Reads only, but for the record file.
"""
import hashlib, os, subprocess, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))      # rebuild2/


def plain(b):
    return b.replace(b"\r\n", b"\n").rstrip()


def git(*a, **k):
    return subprocess.run(["git", "-C", HERE] + list(a), capture_output=True, **k).stdout


def versions(src):
    """every committed version of the file, newest first (one git call for all of them)"""
    names = git("log", "--format=%H", "--", src).decode().split()
    if not names:
        return []
    prefix = git("rev-parse", "--show-prefix").decode().strip()
    out, got, at = git("cat-file", "--batch", input="".join("%s:%s%s\n" % (n, prefix, src) for n in names).encode()), [], 0
    while at < len(out):
        head, at = out[at:out.index(b"\n", at)].split(), out.index(b"\n", at) + 1
        if len(head) == 3 and head[1] == b"blob":
            got.append(out[at:at + int(head[2])])
            at += int(head[2]) + 1
    return got


def record(path, src, now):
    """which default stood beside the tuned file at the last install; writes today's, hands back the old one ('' = none)"""
    rows = {}
    if os.path.exists(path):
        rows = dict(l.rstrip("\n").split("  ", 1)[::-1] for l in open(path, encoding="utf-8") if "  " in l)
    was, rows[src] = rows.get(src, ""), now
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.writelines("%s  %s\n" % (h, s) for s, h in sorted(rows.items()))
    return was


def main(src, target, rec):
    default, there = plain(open(os.path.join(HERE, src), "rb").read()), plain(open(target, "rb").read())
    now = hashlib.sha256(default).hexdigest()[:16]
    was = record(rec, src, now)
    if there == default:
        return "same"
    if any(plain(v) == there for v in versions(src)):
        return "old-default"
    return "tuned" + ("" if was == now else "\n!! TUNED IN PLAY, and our default %s: look by hand what it misses: %s" % ("has changed since" if was else "was never compared with it", src))


if __name__ == "__main__":
    print(main(*sys.argv[1:4]) if len(sys.argv) == 4 else __doc__)
