import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


ORIGIN = "[test] origin at TV frame 3400, logic step 100\n"
LOAD = "portable state: loading the new stage: cM_rnd seeds 1 2 3 (were 4 5 6) (mTimer 3113)\n"
HYBRID = "[hybrid] fixed 60, output cap 144\n"
INTERP = "[interp] frame interpolation on, 60 fps\n"


class LegacyComparisonTest(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.a, self.b = (Path(directory.name, name) for name in ('a', 'b'))
        for run in (self.a, self.b):
            run.mkdir()
            (run / 'log').write_text(ORIGIN + LOAD)
            (run / 'trace.txt').write_text('1 100 0.0 1 1.0 6 0\n2 101 0.03 1 1.0 6 2\n')
            (run / 'si.bin').write_bytes(b'synthetic save info')

    def command(self, script, *runs, **overrides):
        env = {key: value for key, value in os.environ.items() if key not in ('INTERP_OK', 'START_CHECK', 'ALIGN')}
        result = subprocess.run([sys.executable, '-B', str(Path(__file__).with_name(script)), *runs],
                                env=env | overrides, text=True, capture_output=True, check=False)
        self.assertEqual(result.stderr, '')
        return result.returncode, result.stdout

    def test_legacy_identity_and_divergence(self):
        status, report = self.command('compare.py', self.a, self.b)
        self.assertEqual(status, 0)
        self.assertIn('1 steps, identical', report)
        (self.b / 'trace.txt').write_text('1 100 0.0 1 1.0 6 1\n2 101 0.03 1 1.0 6 2\n')
        status, report = self.command('compare.py', self.a, self.b)
        self.assertEqual(status, 1)
        self.assertIn('first at step 0', report)

    def test_render_only_interpolation_retains_its_opt_in(self):
        (self.b / 'log').write_text(ORIGIN + LOAD + INTERP)
        self.assertEqual(self.command('compare.py', self.a, self.b)[0], 4)
        self.assertEqual(self.command('compare.py', self.a, self.b, INTERP_OK='1')[0], 0)
        self.assertEqual(self.command('start_check.py', self.b)[0], 4)

    def test_hybrid_switch_is_out_of_scope_before_parity_or_start_checks(self):
        (self.a / 'log').write_text(INTERP)
        (self.b / 'log').write_text(HYBRID + '[hybrid] off, output cap 144\n')
        for script, overrides in (('start_check.py', {}), ('compare.py', {'INTERP_OK': '1', 'START_CHECK': '0'})):
            for runs in ((self.a, self.b), (self.b, self.a)):
                with self.subTest(script=script, runs=runs):
                    status, report = self.command(script, *runs, **overrides)
                    self.assertEqual(status, 5)
                    self.assertIn('HYBRID:', report)
                    self.assertNotIn('identical', report)

    def test_hybrid_metadata_with_truncated_log(self):
        for filename, marker in (("perf.json", '{"mode":"hopshybrid120"}'),
                                 ("options.json", '{"WWHD_TEST_HYBRID_SWITCH":"1"}'),
                                 ("options.json", '{"WWHD_FORK_HYBRID_FPS":144}')):
            path = self.b / filename
            path.write_text(marker, encoding="utf-8-sig")
            self.assertEqual(self.command("compare.py", self.a, self.b)[0], 5)
            path.unlink()

    def test_hybrid_start_can_still_be_inspected(self):
        (self.b / 'log').write_text(ORIGIN + LOAD + HYBRID)
        status, report = self.command('start_check.py', self.b)
        self.assertEqual(status, 0)
        self.assertIn('mTimer 3113', report)
        self.assertEqual(self.command('start_check.py', self.b, '--timer', '3113')[0], 5)

    def test_inactive_hybrid_and_legacy_true_diagnostics_still_use_legacy_rules(self):
        (self.b / 'log').write_text(ORIGIN + LOAD + '[hybrid] off, output cap 120\n[t60] steps per 30 Hz frame: 1\n')
        self.assertEqual(self.command('compare.py', self.a, self.b)[0], 0)
        (self.b / 'log').write_text(ORIGIN + LOAD.replace('3113', '3112'))
        self.assertEqual(self.command('compare.py', self.a, self.b)[0], 3)
        self.assertEqual(self.command('start_check.py', self.a, self.b)[0], 3)
