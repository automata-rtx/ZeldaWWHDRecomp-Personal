#!/usr/bin/env python3
"""Fork: smoothness numbers from a true-logic draw log (WWHD_T60_DRAWLOG=<file>), to compare runs before / after a fix.

Usage: drawlog_stats.py DRAWLOG [--link OWNER_HEX]

Reports, from the camera lines ('c', first per pass) and optionally one model owner's lines ('m', first per pass):
- pacing: how far the drawn world time W advanced per pass (0.25 at N 4 is even; 0 = a repeated image; > 1 = a hitch)
- unevenness: per pass, the drawn move divided by the average of it and the next one (1.0 = even), at steady N 4,
  split by the pass's phase in the 30 Hz frame; "off" = more than 40 % from even. Phase 0.00 is the pass on an exact
  frame end, where interpolating between frame ends changes speed (30 Hz velocity steps).
Log line: pass kind owner w ta tb newest f x y z ... (runtime/src/t60/t60_draw.cpp log_draw)."""
import argparse
import collections
import math


def first_per_pass(path, kind, owner=None):
    rows, seen = [], set()
    with open(path) as f:
        for line in f:
            p = line.split()
            if len(p) < 11 or p[1] != kind or (owner and p[2].upper() != owner.upper()):
                continue
            n = int(p[0])
            if n in seen:
                continue
            seen.add(n)
            rows.append((n, float(p[3]), float(p[4]), float(p[5]), float(p[8]), float(p[9]), float(p[10])))
    return rows


def pacing(rows):
    h = collections.Counter()
    for a, b in zip(rows, rows[1:]):
        if b[0] == a[0] + 1:
            h[round(b[1] - a[1], 2)] += 1
    return h


def unevenness(rows):
    stats = collections.defaultdict(lambda: [0, 0])
    for i in range(1, len(rows) - 1):
        p0, p1, p2 = rows[i - 1], rows[i], rows[i + 1]
        if p1[0] != p0[0] + 1 or p2[0] != p1[0] + 1:
            continue
        if not (0.24 < p1[1] - p0[1] < 0.26 and 0.24 < p2[1] - p1[1] < 0.26):
            continue
        d = math.dist(p0[4:], p1[4:])
        a = math.dist(p0[4:], p2[4:]) / 2
        if a < 1 or a > 60:
            continue
        ph = "%.2f" % (p1[1] - math.floor(p1[1] + 1e-9))
        s = stats[ph]
        s[0] += 1
        if not 0.6 < d / a < 1.4:
            s[1] += 1
    return stats


def report(name, rows):
    print("== %s: %d passes" % (name, len(rows)))
    h = pacing(rows)
    tot = sum(h.values()) or 1
    print("  world time advance per pass: " + ", ".join("%.2f x%d" % (k, v) for k, v in sorted(h.items())))
    print("  hitches (advance > 1 frame): %d, repeated images: %d, of %d" %
          (sum(v for k, v in h.items() if k > 1.0), h.get(0.0, 0), tot))
    for ph, (n, off) in sorted(unevenness(rows).items()):
        print("  phase %s: %5d moving passes, %4d off by > 40 %% (%.1f %%)" % (ph, n, off, 100.0 * off / max(n, 1)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("drawlog")
    ap.add_argument("--link", help="model owner (hex, the draw log's third column) to report as well")
    a = ap.parse_args()
    report("camera (eye)", first_per_pass(a.drawlog, "c"))
    if a.link:
        report("owner %s (first model)" % a.link, first_per_pass(a.drawlog, "m", a.link))


if __name__ == "__main__":
    main()
