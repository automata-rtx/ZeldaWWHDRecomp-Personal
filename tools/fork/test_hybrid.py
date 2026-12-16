"""FORK: offline tests. Run from repo root with python -B tools/fork/test_hybrid.py."""

from contextlib import redirect_stderr, redirect_stdout
from io import StringIO
from pathlib import Path
import math
import tempfile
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
                f"{j} {7+j//2} {time}{j%2} 0.50 1 0 0 0\n    details\n" for j in range(4)))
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
        args = ("--baseline", base, "--admp-exact", "swtact")
        (base / "steps.txt").write_text("1 1 1\n2 1 1\n")
        self.cli(1, *args)
        run.assert_not_called()
        for folder in (base, self.run_dir):
            (folder / "swtact.admp").write_bytes(b"synthetic")
        run.return_value.returncode = 3
        self.cli(3, *args)
        self.assertEqual(run.call_args.args[0][-4:], [str(base), str(self.run_dir), "--admp-exact", "swtact"])
        (base / "steps.txt").write_text(pair(1))
        self.cli(1, *args)
        run.assert_called_once()


class Source(unittest.TestCase):
    def test_profiles(self):
        text = "short kT60Converted[] = {0xA8, /* 123 */ 0x138,};"
        self.assertEqual(audit.profiles(audit.code(text)), {168, 312})
        with self.assertRaises(ValueError):
            audit.profiles(audit.code(text.replace("0x138", "168")))

    def test_scoped_guard(self):
        src = "bool execute() { t60w::Guard<A> t60g(a, ops); if (t60g.skip) return true; hit(); }"
        audit.check(src, "execute", (*audit.GUARD, "hit"))
        for bad in [src.replace("hit();", "/* hit(); */") + "void other(){hit();}",
                    src.replace("if (t60g.skip)", "if (!t60g.skip)")]:
            with self.assertRaises(ValueError):
                audit.check(audit.code(bad), "execute", (*audit.GUARD, "hit"))


if __name__ == "__main__":
    unittest.main()
