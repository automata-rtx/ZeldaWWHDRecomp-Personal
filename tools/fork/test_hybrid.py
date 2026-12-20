"""FORK: offline tests. Run from repo root with python -B tools/fork/test_hybrid.py."""

from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
from pathlib import Path
import json
import math
import tempfile
import subprocess
import sys
import unittest
from unittest.mock import patch

import hybrid_audit as audit
import hybrid_verify as verify


def pair(step):
    return f"{step} 0 0.5\n{step} 1 0.5\n"


class Logs(unittest.TestCase):
    def setUp(self):
        build = Path(__file__).resolve().parents[2] / "build"
        build.mkdir(exist_ok=True)
        folder = tempfile.TemporaryDirectory(prefix="hybrid-verify-", dir=build)
        self.addCleanup(folder.cleanup)
        self.run_dir = Path(folder.name)
        self.steps = self.run_dir / "steps.txt"
        self.passes = self.run_dir / "passes.txt"
        self.log = self.run_dir / "log"
        self.log.write_text("[hybrid] fixed 60, output cap 144\n[test] origin at logic step 7\n")
        self.steps.write_text(pair(7) + pair(8))

    def test_view_turn(self):
        # Angle crosses the signed-pi seam. The second sample set has the
        # same speed and timestamps overall but alternates by 50% per draw.
        for uneven in (False, True):
            rows = []
            for k in range(70):
                a = math.radians(160 + k + (0.2 if uneven and k%2 else 0))
                rows.append(f"{k} C {7+70+k/4} 0 0 0 {math.sin(a)} 0 {math.cos(a)} 0 0 0")
            (self.run_dir / "motion.txt").write_text("\n".join(rows))
            if uneven:
                with self.assertRaisesRegex(ValueError, "uneven steady turn"):
                    verify.check_turn(self.run_dir, 7)
            else:
                verify.check_turn(self.run_dir, 7)

    def cli(self, expected, *args):
        output = StringIO()
        with redirect_stdout(output), redirect_stderr(output):
            status = verify.main([str(self.run_dir), *map(str, args)])
        self.assertEqual(status, expected, output.getvalue())
        return output.getvalue()

    def test_window(self):
        self.steps.write_text("6 1 1\n" + pair(7) + pair(8) + "9 0 0.5\n")
        self.cli(0, "--origin", "--frames", 2, "--fps", 144)
        self.cli(0, "--start", 7, "--end", 8)
        self.assertIn("30 Hz fallback", self.cli(1))
        self.assertIn("missing full", self.cli(1, "--origin"))
        self.cli(1, "--start", 10)

    def test_actors(self):
        for name, time in [("trace.txt","1.0 "), ("cam.txt","")]:
            (self.run_dir/name).write_text("".join(
                f"{j} {7+j//2} {time}{j%2} 0.50 1 0 0 0 1 0 0 1 0 0 0 1 1\n    details\n" for j in range(4)))
        self.cli(0, "--actors")
        (self.run_dir/"trace.txt").write_text("4 7 1.0 1 1 0 0 0 0\n")
        self.cli(1, "--actors")

    def test_switch(self):
        self.log.write_text("[test] origin at logic step 7\n" + "".join(
            f"[hybrid] {mode}, output cap {cap}\n[hybrid-test] switch after {key+7}\n"
            for mode, cap, key in (("fixed 60",120,30), ("fixed 60",144,90),
                                   ("off",144,150), ("fixed 60",120,210))))
        steps, passes = [], []
        for i in range(1, 271):
            n = 4 if i <= 31 or 152 <= i <= 211 else 2
            for sub in range(n):
                full = int(sub == n - 1)
                steps.append(f"{i+7} {full} {1/n}\n")
                passes.append(f"{len(passes)+1} {i+6+full} {full} {sub} {n} 1\n")
        self.steps.write_text("".join(steps))
        self.passes.write_text("".join(passes))
        motion = self.run_dir / "motion.txt"
        samples = "".join(f"{j} C {7+j/4}\n" for j in range(270*4))
        motion.write_text(samples)
        self.cli(0, "--scenario", 9, "--switch")
        # Before the handoff fix, the picture jumped one tick then held.
        motion.write_text(samples.replace("601 C 157.25", "601 C 158.0"))
        self.assertIn("camera time discontinuity", self.cli(1, "--scenario", 9, "--switch"))
        motion.write_text(samples)
        self.steps.write_text("".join(steps).replace("38 1 0.25\n", ""))
        self.cli(1, "--scenario", 9, "--switch")

    def test_invalid_groups(self):
        for data, reason in [
            ("", "no records"), ("7 1 1\n", "30 Hz fallback"),
            (pair(7) + pair(9), "missing ID"), (pair(8) + pair(7), "out-of-order"),
            (pair(7) * 2, "duplicate full"), ("7 0 0.5\n" + pair(7), "extra records"),
            ("7 1 0.5\n", "missing records"), ("7 1 0.5\n7 0 0.5\n", "early full"),
            ("7 0 0.25\n7 1 0.5\n", "wrong dt"), ("7 0 nan\n", "invalid"),
            ("7 0 0.5 1\n", "invalid"), ("7 2 0.5\n", "invalid"),
        ]:
            with self.subTest(data=data):
                self.steps.write_text(data)
                self.assertIn(reason, self.cli(1))

    def test_edges(self):
        for args in [("--start", 6), ("--end", 9), ("--origin", "--frames", 3)]:
            self.assertIn("missing ID", self.cli(1, *args))

    def test_mode(self):
        self.cli(1, "--fps", 120)
        with self.log.open("a") as stream:
            stream.write("[hybrid] off, output cap 144\n")
        self.cli(1)
        self.log.write_text("[t60] now running")
        self.cli(1)
        self.cli(0, "--cadence-only")

    def test_pass_trace(self):
        rows = ["1 6 0 -1 2 1", "2 6 0 0 2 1", "3 6 0 -1 2 1", "4 7 1 1 2 1",
                "5 7 0 0 2 1", "6 8 1 1 2 1"]  # adaptive budget
        args = ("--passes", self.passes)
        self.passes.write_text("\n".join(rows))
        self.cli(0, *args)
        for index, replacement in [(1, "2 6 0 -1 2 1"), (2, "3 6 0 0 2 1"),
                                   (3, "4 7 1 0 2 1"), (5, "7 8 1 1 2 1")]:
            self.passes.write_text("\n".join(rows[:index] + [replacement] + rows[index+1:]))
            self.cli(1, *args)

    def test_fractional_cap(self):
        self.steps.write_text("".join(pair(i) for i in range(7, 12)))
        for counts, status in [([4, 5, 5, 5, 5], 0), ([5] * 5, 1)]:
            rows = []
            for step, count in enumerate(counts, 7):
                for slot in range(1, count):
                    rows.append(f"{len(rows)+1} {step-1} 0 {0 if slot == 2 else -1} 2 1")
                rows.append(f"{len(rows)+1} {step} 1 1 2 1")
            self.passes.write_text("\n".join(rows))
            self.cli(status, "--passes", self.passes)

    def test_scenario(self):
        self.steps.write_text("7 1 1\n" + "".join(pair(i) for i in range(8, 38)) + "38 1 1\n")
        self.passes.write_text("".join(f"{2*i+1} {i+7} 0 0 2 1\n{2*i+2} {i+8} 1 1 2 1\n" for i in range(30)))
        self.assertIn("8..37", self.cli(0, "--scenario", 1))
        self.cli(1, "--scenario", 2)

    @patch.object(verify.subprocess, "run")
    def test_baseline(self, run):
        base = self.run_dir / "base"
        base.mkdir()
        spec = self.run_dir / "scenario.json"
        args = ("--baseline", base, "--hybrid-spec", spec)
        (base / "steps.txt").write_text("1 1 1\n2 1 1\n")
        run.return_value.returncode = 1
        self.cli(1, *args)
        self.assertEqual(run.call_args.args[0][-5:],
                         [str(base), str(self.run_dir), "--hybrid", "--hybrid-spec", str(spec)])
        run.return_value.returncode = 0
        self.cli(0, "--baseline", base)
        self.assertEqual(run.call_args.args[0][-2:], ["--hybrid", "--uninterrupted"])
        (base / "steps.txt").write_text(pair(1))
        self.cli(1, *args)
        self.assertEqual(run.call_count, 2)

    def test_peer(self):
        self.steps.write_text("".join(pair(i) for i in range(8,38)))
        self.passes.write_text("".join(f"{2*i+1} {i+7} 0 0 2 1\n{2*i+2} {i+8} 1 1 2 1\n" for i in range(30)))
        (self.run_dir/"motion.txt").write_text("".join(f"{j} C {7+j/2}\n" for j in range(60)))
        for name, time in [("trace.txt","1.0 "), ("cam.txt","")]:
            (self.run_dir/name).write_text("".join(
                f"{j} {8+j//2} {time}{j%2} 0.50 1 0 0 0 1 0 0 1 0 0 0 1 1\n" for j in range(60)))
        samples = verify.check_actors(self.run_dir, 8, 37)
        path = self.run_dir/"trace.txt"
        data = path.read_text()
        verify.compare_caps(samples, self.run_dir, 1)
        for value in ("2.1", "nan"):
            path.write_text(data.replace("0.50 1 0", f"0.50 1 {value}", 1))
            with self.assertRaisesRegex(ValueError, "nonfinite" if value == "nan" else "cap-dependent"):
                verify.compare_caps(samples, self.run_dir, 1)

    def test_level_hops(self):
        presses = [1.1 + 1.5*i for i in range(5)]
        (self.run_dir / "input.txt").write_text("".join(
            f"{t} 8080 1 0 0 0\n{t+.1} 80 0 0 0 0\n" for t in presses))

        def arc(raw=False):
            rows = [[0.]*15 for _ in range(600)]
            for i, press in enumerate(presses):
                v, g, proc = (19., 3., 34) if i == 2 else (16.800789, 2.4, 10)
                y = 0.
                # Independently step the original recurrence and reconstruct
                # midpoints with the known curvature. A raw launch derivative
                # instead lifts the entire flight and delays contact.
                for frame in range(16):
                    end = y + v - (g/2 if raw else g)
                    for half, h in enumerate(((y + end)/2 + g/8, end)):
                        if h > 0:
                            row = rows[round(press*60)+2*frame+half]
                            row[2], row[4], row[8] = proc, round(h, 3), round(v-g*(half+1)/2, 4)
                    y, v = end, v-g
            return rows

        verify.check_hops(self.run_dir, arc())
        with self.assertRaisesRegex(ValueError, "level hop"):
            verify.check_hops(self.run_dir, arc(raw=True))
        # Same peak with a distorted midpoint, wrong velocity, early landing,
        # missing launch, wrong action and motion after landing.
        for index, field, value in [(66,4,7.2), (75,8,1.), (91,4,0.), (66,4,0.), (246,2,10), (270,4,.1)]:
            rows = arc()
            rows[index][field] = value
            with self.subTest(index=index), self.assertRaisesRegex(ValueError, "level hop"):
                verify.check_hops(self.run_dir, rows)

    def test_short_contact_across_repos(self):
        # Synthetic two-frame capture. An entry-only zone is occupied from
        # 12 to 26 ms. A 30 Hz poll misses it. The event must still reach
        # the consumer once, even if Link has already left by the next poll.
        base = self.run_dir / "stock"
        base.mkdir()
        for folder, mode in ((base, ""), (self.run_dir, "[hybrid] fixed 60, output cap 60\n")):
            (folder / "log").write_text(mode + "[test] origin at guest time 1 s, logic step 6\n"
                                        "[test] t=0.067 s: end\n")
            (folder / "test_done").touch()
        (base / "steps.txt").write_text("7 1 1\n8 1 1\n")
        self.passes.write_text("1 6 0 0 2 1\n2 7 1 1 2 1\n3 7 0 0 2 1\n4 8 1 1 2 1\n")
        for name, actor in (("trace.txt", True), ("cam.txt", False)):
            trace = "".join(f"{j+1} {7+j//2} " + ("1.0 " if actor else "") +
                            f"{j%2} 0.5 1 {j+1} 0 0 2 2 0 0 0 0 0 1 2\n" for j in range(4))
            (self.run_dir / name).write_text(trace)
            (base / name).write_text("".join(
                f"{j+1} {7+j} " + ("1.0 " if actor else "") +
                f"1 1.0 1 {2*j+2} 0 0 2 2 0 0 0 0 0 1 2\n" for j in range(2)))
        spec = self.run_dir / "crossing.json"
        meta = dict(schema=1, scenario="short-entry", frames=2)
        spec.write_text(json.dumps(dict(**meta, reference_hz=1000,
            reference="Link and camera move at 60 units/s. Entry at x=.72, exit at 1.56. Deliver once.",
            midpoints={"link":[[1,0,0],[3,0,0]], "camera":[[1,0,0],[3,0,0]]},
            metrics={}, events={"zone":{"arrival":{"time_s":[.012, 1/30]}}})))
        evidence = self.run_dir / "hybrid-evidence.json"
        args = ("--baseline", base, "--hybrid-spec", spec)
        def compare(status, *options):
            result = subprocess.run([sys.executable, "-B", verify.__file__, str(self.run_dir),
                                     *map(str, options)], capture_output=True, text=True)
            self.assertEqual(result.returncode, status, result.stdout + result.stderr)
            return result.stdout

        self.assertIn("no scenario acceptance verdict", compare(0, "--baseline", base))
        self.assertIn("INCOMPLETE", compare(2, *args))  # no observations
        for times, status in (([1/60], 0), ([1/30], 0), ([], 1), ([1/60, 1/30], 1),
                              ([.045], 1), ([.005], 1)):
            events = [{"id":"arrival", "time_s":t} for t in times]
            evidence.write_text(json.dumps(dict(**meta, origin_step=6, source="synthetic fixture",
                                                metrics={}, events={"zone":events})))
            with self.subTest(times=times):
                self.assertIn("FAIL" if status else "PASS for short-entry", compare(status, *args))


class Source(unittest.TestCase):
    def test_audit_distinguishes_history_and_safety(self):
        # Exercise real CLI verdict logic without touching production files.
        with patch.object(audit, "SITES", {}), patch.object(audit, "DECISIONS",
                [(None, "d/d_cc_s.cpp", "retiredDecision", "oldGuard")]), \
                patch.object(audit, "SCHEDULE", []), redirect_stdout(StringIO()) as output:
            self.assertEqual(audit.audit(audit.SOURCE), 0)
            self.assertIn("REVIEW", output.getvalue())
            with patch.object(audit, "SCHEDULE",
                              [(None, "d/d_cc_s.cpp", "missingScheduler", "noDisplayStep")]):
                self.assertEqual(audit.audit(audit.SOURCE), 1)

    def test_profiles(self):
        text = "short kT60Converted[] = {0xA8, /* 123 */ 0x138,};"
        self.assertEqual(audit.profiles(audit.code(text)), {168, 312})
        with self.assertRaises(ValueError):
            audit.profiles(audit.code(text.replace("0x138", "168")))

    def test_scoped_ordered_match(self):
        # Exercise the parser without prescribing an actor's scheduling.
        patterns = (r"begin\(\)", r"hit\(\)")
        src = "void execute() { begin(); hit(); }"
        audit.check(src, "execute", patterns)
        for bad in [src.replace("hit();", "/* hit(); */") + "void other(){hit();}",
                    "void execute() { hit(); begin(); }"]:
            with self.assertRaises(ValueError):
                audit.check(audit.code(bad), "execute", patterns)


if __name__ == "__main__":
    unittest.main()
