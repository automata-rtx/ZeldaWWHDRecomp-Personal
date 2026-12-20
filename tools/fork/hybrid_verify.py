#!/usr/bin/env python3
"""FORK: Check WWHD_T60_STEPLOG cadence, optionally followed by Hybrid scenario checks.

RUN is a capture directory. Use --origin --frames 900 for 30 seconds of raw
logic IDs (including loads), or --start N --end M for a steady interval.
Without bounds every record counts, including startup and partial last frames.
Cadence alone cannot identify the selected mode or prove actor execution.
"""

import argparse
import math
from collections import Counter
from itertools import groupby
from statistics import median
from pathlib import Path
import re
import subprocess
import sys


COMPARE = Path(__file__).resolve().parents[2] / "decomp/tools/true60/compare60.py"


def records(path, passes):
    # t60.cpp pass_begin: the tick ends logic_steps, substeps build logic_steps+1.
    previous = None
    with path.open(encoding="ascii") as stream:
        for line, raw in enumerate(stream, 1):
            fields = raw.split()
            try:
                if passes:
                    serial, logic, full, sub, n, world = map(int, fields)
                    if (full not in (0, 1) or world not in (0, 1) or
                            n not in (1, 2, 3, 4) or logic < 0 or serial < 1):
                        raise ValueError
                    if previous is not None and serial != previous + 1:
                        raise ValueError
                    previous = serial
                    yield logic + 1 - full, full, sub, n
                else:
                    step, full, dt = fields
                    if not step.isdecimal() or full not in ("0", "1"):
                        raise ValueError
                    if not re.fullmatch(r"[0-9]+(?:\.[0-9]+)?", dt):
                        raise ValueError
                    yield int(step), int(full), float(dt)
            except ValueError:
                raise ValueError(f"{path}:{line}: invalid or discontinuous record {raw.strip()!r}") from None


def verify(path, start=None, end=None, *, baseline=False, passes=False, fps=None):
    expected = [(1, 1.0)] if baseline else [(0, 0.5), (1, 0.5)]
    if passes:
        expected = [(0, 0, 2), (1, 1, 2)]
    n = len(expected)
    remainder = 29  # unknown phase at start of selected window
    counts = Counter()
    examples = []

    def issue(kind, step, count=1):
        counts[kind] += count
        if len(examples) < 8:
            examples.append(f"{step}: {kind}" + (f" x{count}" if count > 1 else ""))

    first = last = None
    previous = None
    for step, rows in groupby(records(path, passes), key=lambda row: row[0]):
        if previous is not None and step < previous:
            raise ValueError(f"{path}: out-of-order ID {step} after {previous}")
        previous = step
        if (start is not None and step < start) or (end is not None and step > end):
            continue
        want = start if last is None else last + 1
        if want is not None and want < step:
            issue("missing ID", want, step - want)
        if first is None:
            first = step
        last = step
        actual = [row[1:] for row in rows]
        if passes:
            # Clock may trim presentation work. Check the upper bound on
            # every interval and the feasible midpoint(s) for this slot count.
            cap = fps or 240
            remainder = min(29, remainder + cap - 30 * len(actual))
            if remainder < 0:
                issue("display cap exceeded", step)
            # Tick k is followed by the first display strictly after it.
            # For a fractional window either half can have the extra slot.
            mids = {len(actual) // 2, (len(actual) + 1) // 2}
            if not actual[-1][0] or not any(i in mids and row[:2] == (0, 0)
                                            for i, row in enumerate(actual, 1)):
                issue("midpoint or final pass", step)
            if any(row[-1] != 2 for row in actual):
                issue("pass N != 2", step)
            actual = [row for row in actual if row[:2] != (0, -1)]
        if actual == expected:
            continue
        if n > 1 and any(row[-1] == 1 for row in actual):
            issue("30 Hz fallback", step)
        full = sum(row[0] for row in actual)
        if full != 1:
            issue("duplicate full" if full else "missing full", step)
        if len(actual) != n:
            issue("extra records" if len(actual) > n else "missing records", step, abs(len(actual) - n))
        elif full == 1 and not actual[-1][0]:
            issue("early full", step)
        if any(row[-1] != expected[0][-1] for row in actual):
            issue("wrong N" if passes else "wrong dt", step)
        if passes and [row[1] for row in actual] != list(range(n)):
            issue("substep order", step)
    if last is None:
        raise ValueError(f"{path}: no records in requested range")
    if end is not None and last < end:
        issue("missing ID", last + 1, end - last)
    if counts:
        summary = ", ".join(f"{name}={count}" for name, count in counts.items())
        raise ValueError(f"{path}: {summary}\n  " + ", ".join(examples))
    print(f"PASS {path} IDs {first}..{last}, {last-first+1} frames x {n} steps", flush=True)
    return first, last


def check_actors(run, start, end):
    """Require two real executes per actor for ordinary play on static ground."""
    samples = {}
    for filename, index in (("trace.txt", 3), ("cam.txt", 2)):
        seen = {}
        samples[filename] = []
        with (run / filename).open() as stream:
            for line in stream:
                if not line[:1].isdigit():
                    continue
                fields = line.split()
                if len(fields) < 2:
                    raise ValueError(f"{filename}: incomplete actor record")
                frame = int(fields[1])
                if start <= frame <= end:
                    stop = 18 if index == 3 else 12
                    if len(fields) < stop:
                        raise ValueError(f"{filename}: incomplete actor record at {frame}")
                    if not all(math.isfinite(float(v)) for v in fields[:stop]):
                        raise ValueError(f"{filename}: nonfinite actor sample at {frame}")
                    if frame != start + len(samples[filename]) // 2:
                        raise ValueError(f"{filename}: missing or reordered actor sample at {frame}")
                    seen.setdefault(frame, []).append((int(fields[index]), float(fields[index+1])))
                    # Exclude the draw serial and guest clock. Compare procedure,
                    # movement, animation, camera eye, centre and field of view.
                    samples[filename].append(tuple(map(float, fields[index:stop])))
        bad = [k for k in range(start, end+1) if seen.get(k) != [(0,.5), (1,.5)]]
        if bad:
            raise ValueError(f"{filename}: {len(bad)} frames without two half steps, first {bad[0]} {seen.get(bad[0])}")
        print(f"PASS {filename} {len(seen)} complete pairs")
    return samples


def compare_caps(samples, other, seconds, *, turn=False, hops=False):
    log = (other / "log").read_text(errors="replace")
    ids = re.findall(r"\[test\] origin.*logic step (\d+)", log)
    caps = re.findall(r"\[hybrid\] fixed 60, output cap (\d+)", log)
    if len(ids) != 1 or len(set(caps)) != 1 or "[hybrid] off" in log or not 60 <= int(caps[0]) <= 240:
        raise ValueError("expected a second fixed-mode run with one origin and cap")
    origin = int(ids[0])
    start, end = origin + 1, origin + 30 * seconds
    verify(other / "steps.txt", start, end)
    verify(other / "passes.txt", start, end, passes=True, fps=int(caps[0]))
    check_motion(other, origin, end - 1)
    if turn:
        check_turn(other, origin)
    ref = check_actors(other, start, end)
    if hops:
        check_hops(other, ref["trace.txt"])
    for name, rows in samples.items():
        if len(rows) != len(ref[name]):
            raise ValueError(f"{name}: inconsistent sample coverage")
        # Both runs use the same fixed simulation clock and script. Allow
        # only the final logged digit of rounding for continuous quantities.
        for i, (a, b) in enumerate(zip(rows, ref[name]), 1):
            for j, (x, y) in enumerate(zip(a, b)):
                exact = j <= 2 or (name == "trace.txt" and j in (10, 11))
                unit = .0001 if name == "trace.txt" and 6 <= j <= 9 else .001
                if not math.isfinite(x + y) or (x != y if exact else abs(x-y) > unit + 1e-10):
                    raise ValueError(f"{name}: cap-dependent state at sample {i}, field {j}: {x} vs {y}")
        print(f"PASS {name}: {len(rows)} common simulation samples across caps")


def check_hops(run, samples):
    """Unobstructed, level -Hops route. Measure from recorded A presses."""
    presses = []
    previous = 0
    for line in (run / "input.txt").read_text().splitlines():
        fields = line.split()
        if len(fields) != 6:
            raise ValueError("incomplete scripted input record")
        time, buttons = float(fields[0]), int(fields[1], 16)
        if not math.isfinite(time) or time < 0:
            raise ValueError("invalid input time")
        if buttons & ~previous & 0x8000:
            if not buttons & 0x80:
                raise ValueError("hop without targeting")
            presses.append(time)
        previous = buttons
    # Validate the route before inferring any missed responses. Allow input
    # publication on either side of the nearest simulation sample.
    if len(presses) != 5 or any(abs(t - (1.1 + 1.5*i)) > 1/60 + .0001
                                for i, t in enumerate(presses)):
        raise ValueError("expected the five scripted -Hops inputs")
    floor = samples[0][4]  # trace.txt, starting at the full-step column
    # Uninterrupted flight follows the game's velocity-first recurrence.
    # t is elapsed design intervals. The stored velocity is a discrete state,
    # not the derivative of the continuous path at launch.
    expected = {}
    for i, press in enumerate(presses):
        v, g, proc = (19., 3., 34) if i == 2 else (30 * math.sin(math.tau * 0x1838 / 65536), 2.4, 10)
        launch = round(press * 60)
        landing = math.ceil(2 * (2*v/g - 1))
        if launch + landing > len(samples):
            raise ValueError(f"hop {i+1}: missing landing sample")
        for j in range(1, landing):
            t = j / 2
            expected[launch+j-1] = (v*t - g*t*(t+1)/2, v - g*t, proc)
    # Two positions rounded to .001, plus float32 accumulation on this
    # route (floor near 150). Speed is printed to four decimal places.
    for k, row in enumerate(samples):
        height, vy, proc = expected.get(k, (0., 0., None))
        if (not abs(row[4] - floor - height) <= .002 or not abs(row[8] - vy) <= .0001
                or (proc is not None and row[2] != proc)):
            raise ValueError(f"level hop sample {k+1}: expected height {height:.4f}, vy {vy:.4f}, "
                             f"procedure {proc}, got {row[4]-floor:.4f}, {row[8]}, {row[2]}")
    print("PASS five level flights, vertical state at every half step and first floor contact")


def check_motion(run, start, end):
    """The hidden walking route has an uninterrupted camera. Check drawn time too."""
    first = last = None
    with (run / "motion.txt").open() as stream:
        for line in stream:
            fields = line.split()
            if len(fields) < 3 or fields[1] != "C":
                continue
            world = float(fields[2])
            if not math.isfinite(world):
                raise ValueError("nonfinite camera time")
            if not start <= world <= end:
                continue
            if last is not None and not 0 < world - last <= 0.50002:
                raise ValueError(f"camera time discontinuity at pass {fields[0]}: {last} -> {world}")
            if first is None:
                first = world
            last = world
    if first is None or first > start + 0.5 or last < end - 0.5:
        raise ValueError(f"missing camera coverage for {start}..{end}")
    print(f"PASS camera time advanced continuously from {first} to {last}")


def check_turn(run, origin):
    """Default walk script only. Use actual view angles, including wraparound."""
    samples = []
    with (run / "motion.txt").open() as stream:
        for line in stream:
            f = line.split()
            if len(f) < 12 or f[1] != "C":
                continue
            time = (float(f[2]) - origin) / 30
            if 2.35 < time < 2.9:
                dx, dz = float(f[6]) - float(f[9]), float(f[8]) - float(f[11])
                if not math.isfinite(dx + dz) or math.hypot(dx, dz) < 1e-4:
                    raise ValueError("invalid camera direction")
                samples.append((time, math.atan2(dx, dz)))
    if len(samples) < 28 or samples[-1][0] - samples[0][0] < .49:
        raise ValueError("incomplete steady turn")
    speeds = []
    for (a, x), (b, y) in zip(samples, samples[1:]):
        if not 0 < b-a < .018:
            raise ValueError("missing or repeated turn sample")
        speeds.append(math.degrees(math.remainder(y-x, math.tau))/(b-a))
    # Catch alternating short/long turns even if each cadence is internally
    # consistent. Compare adjacent speeds to allow gradual acceleration.
    speed = abs(median(speeds))
    changes = sorted(abs(x-y) for x, y in zip(speeds, speeds[1:]))
    if speed < 5 or any(v * speeds[0] <= 0 for v in speeds) or changes[int(.95*len(changes))] > .15*speed:
        raise ValueError(f"uneven steady turn, median {speed:.1f} deg/s, peak change {changes[-1]:.1f} deg/s")
    print(f"PASS steady turn, median {speed:.1f} deg/s")


def verify_switch(run, log, seconds):
    """A rate request after ID k changes the display at k+1 and physics at k+2."""
    origins = re.findall(r"\[test\] origin.*logic step (\d+)", log)
    changes = re.findall(r"\[hybrid-test\] switch after (\d+)", log)
    modes = re.findall(r"\[hybrid\] (off|fixed 60), output cap (\d+)\b", log)
    if len(origins) != 1 or modes != [("fixed 60", "120"), ("fixed 60", "144"),
                                     ("off", "144"), ("fixed 60", "120")]:
        raise ValueError(f"missing origin or unexpected mode changes {modes}")
    origin = int(origins[0])
    if [int(k) - origin for k in changes] != [30, 90, 150, 210]:
        raise ValueError(f"incorrect switch boundaries {changes}")
    start, end = origin + 1, origin + seconds * 30
    terms = {}
    for key, full, dt in records(run / "steps.txt", False):
        if start <= key <= end:
            terms.setdefault(key, []).append((full, dt))
    for key in range(start, end + 1):
        rows = terms.get(key, [])
        if not 1 <= len(rows) <= 4 or any(full != int(i == len(rows) - 1) or
                                         abs(dt - 1/len(rows)) > 1e-6
                                         for i, (full, dt) in enumerate(rows)):
            raise ValueError(f"partial or duplicate update at {key}: {rows}")
    for lo, hi in ((1, 31), (152, 211)):
        if not any(len(terms[origin+i]) == 4 for i in range(lo, hi+1)):
            raise ValueError(f"legacy N=4 never active in frames {lo}..{hi}")
    for lo, hi, cap in ((32, 91, 120), (92, 151, 144), (212, 30 * seconds, 120)):
        verify(run / "steps.txt", origin + lo, origin + hi)
        verify(run / "passes.txt", origin + lo, origin + hi, passes=True, fps=cap)
    check_motion(run, origin, end - 1)
    print("PASS True 120 -> Hybrid 120 -> Hybrid 144 -> True 120 -> Hybrid 120")


def compare(args):
    # Keep this mode explicit even if the capture omits a mode marker.
    verify(args.baseline / "steps.txt", baseline=True)
    cmd = [sys.executable, "-B", str(COMPARE), str(args.baseline), str(args.run)]
    if args.seconds is not None:
        cmd.append(str(args.seconds))
    cmd.append("--hybrid")
    if args.hybrid_spec:
        cmd.extend(["--hybrid-spec", str(args.hybrid_spec)])
    else:
        cmd.append("--uninterrupted")
    return subprocess.run(cmd).returncode


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    p.add_argument("run", type=Path)
    p.add_argument("--switch", action="store_true", help="verify the hidden switch scenario")
    p.add_argument("--actors", action="store_true", help="require two Link and camera executes per frame (static ground)")
    p.add_argument("--peer", type=Path, help="compare actor samples with another hybrid cap on this route")
    p.add_argument("--fps", type=int, help="expected output cap 60..240 in RUN/log")
    begin = p.add_mutually_exclusive_group()
    begin.add_argument("--start", type=int, help="first absolute ID, inclusive")
    begin.add_argument("--origin", action="store_true", help="start at [test] origin in RUN/log")
    begin.add_argument("--scenario", type=int, metavar="SECONDS",
                       help="hybrid-scenario.ps1 window (origin, origin+30*SECONDS], with passes.txt")
    stop = p.add_mutually_exclusive_group()
    stop.add_argument("--end", type=int, help="last absolute ID, inclusive")
    stop.add_argument("--frames", type=int, help="require this many IDs from --start or --origin")
    p.add_argument("--passes", type=Path, help="also check WWHD_T60_TRACE file (distinct from Link trace.txt)")
    p.add_argument("--cadence-only", action="store_true", help="skip mode check for steps-only captures")
    p.add_argument("--baseline", type=Path, help="30 Hz common-time motion reference for compare60 --hybrid")
    p.add_argument("--seconds", type=int, help="compare60 scenario duration only, independent of ID bounds")
    p.add_argument("--hybrid-spec", type=Path, help="scenario rules for the Hybrid comparator")
    p.add_argument("--hops", action="store_true", help="check the level, unobstructed -Hops route against the original flight path")
    p.add_argument("--turn", action="store_true", help="check steady right-stick rotation in the default walking scenario")
    args = p.parse_args(argv)
    if args.hops:
        if not args.scenario or args.scenario < 9 or args.switch or args.turn or args.cadence_only:
            p.error("--hops requires --scenario SECONDS (>=9) on the fixed-mode -Hops route")
        args.actors = True
    if args.cadence_only and args.baseline:
        p.error("--baseline requires a verified Hybrid capture")
    if args.turn and (not args.scenario or args.scenario < 3 or not args.actors or args.switch):
        p.error("--turn requires --scenario SECONDS (>=3) --actors on the walking route")
    if args.peer and (not args.scenario or not args.actors or args.switch or args.cadence_only):
        p.error("--peer requires --scenario SECONDS --actors in fixed mode")
    if args.switch:
        if not args.scenario or args.scenario < 9 or args.fps or args.baseline or args.cadence_only:
            p.error("--switch requires --scenario SECONDS (>=9) alone")
        try:
            verify_switch(args.run, (args.run / "log").read_text(errors="replace"), args.scenario)
            return 0
        except (OSError, ValueError) as error:
            print(f"FAIL {error}", file=sys.stderr)
            return 1
    if args.scenario is not None:
        if args.scenario <= 0 or args.frames is not None or args.end is not None:
            p.error("--scenario takes positive seconds and sets its own end")
        args.origin = True
        args.frames = 30 * args.scenario
        args.passes = args.passes or args.run / "passes.txt"
        if args.baseline and args.seconds is None:
            args.seconds = args.scenario
    if args.fps is not None and (args.cadence_only or not 60 <= args.fps <= 240):
        p.error("--fps needs a mode log and an output cap in 60..240 (gameplay always 60)")
    if not args.baseline and (args.seconds is not None or args.hybrid_spec):
        p.error("comparison options require --baseline")
    if args.seconds is not None and args.seconds <= 0:
        p.error("--seconds must be positive")
    try:
        start, end = args.start, args.end
        if args.origin or not args.cadence_only:
            log = (args.run / "log").read_text(errors="replace")
            if not args.cadence_only:
                modes = re.findall(r"\[hybrid\] (off|fixed 60), output cap (\d+)\b", log)
                if not modes or any(mode != "fixed 60" for mode, _ in modes):
                    raise ValueError("missing hybrid activation or mode switched off in log")
                cap = args.fps or int(modes[0][1])
                if not 60 <= cap <= 240 or any(int(rate) != cap for _, rate in modes):
                    raise ValueError(f"expected one stable output cap {cap}, saw {modes}")
                args.fps = cap
                print(f"PASS hybrid fixed 60, output cap {cap}")
            if args.origin:
                origins = re.findall(r"\[test\] origin.*logic step (\d+)", log)
                if len(origins) != 1:
                    raise ValueError("expected one scenario origin in log")
                start = int(origins[0]) + int(args.scenario is not None)
        if args.frames is not None:
            if start is None or args.frames < 1:
                p.error("--frames requires a positive count and --start or --origin")
            end = start + args.frames - 1
        if (start or 0) < 0 or (end is not None and end < (start or 0)):
            p.error("invalid ID range")
        bounds = verify(args.run / "steps.txt", start, end)
        if args.passes:
            verify(args.passes, *bounds, passes=True, fps=args.fps)
        if args.actors:
            samples = check_actors(args.run, *bounds)
            if args.scenario:
                check_motion(args.run, start - 1, end - 1)
                if args.turn:
                    check_turn(args.run, start - 1)
            if args.hops:
                check_hops(args.run, samples["trace.txt"])
            if args.peer:
                scripts = [folder / "input.txt" for folder in (args.run, args.peer)]
                if any(path.is_file() for path in scripts):
                    a, b = ([[*line.split()] for line in path.read_text().splitlines() if line.strip()]
                            for path in scripts)
                    if a != b:
                        raise ValueError("different scripted inputs across caps")
                compare_caps(samples, args.peer, args.scenario, turn=args.turn, hops=args.hops)
        if args.baseline:
            return compare(args)
        return 0
    except (ValueError, OSError) as error:
        print(f"FAIL {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
