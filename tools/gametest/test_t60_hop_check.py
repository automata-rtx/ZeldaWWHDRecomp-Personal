"""Offline #1072 checks. The launcher is always mocked."""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import t60_hop_check as hop


class HopCheckTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.log = 'portable state: first frame in the new stage: mCounter0 1 (was 2, mTimer 3), logic step 100\n'
        self.phases = (0, 1)
        self.change = None
        self.attempt = 0

    def launch(self, args, *, cwd, env, check, timeout, **kwargs):
        self.assertTrue(check)
        self.assertEqual(timeout, 400)
        self.assertEqual(args[args.index('--data-dir') + 1], cwd)
        self.assertEqual(Path(args[args.index('--save') + 1]).parent, Path(cwd))
        self.assertTrue(os.path.isabs(env['WWHD_STATE_DIR']))
        self.assertNotIn('WWHD_FORK_HYBRID_FPS', env)
        Path(env['WWHD_LOG_FILE']).write_text(self.log)
        steps = int(env['WWHD_T60_STEPS'])
        proc = hop.PROC[Path(cwd).name.split('-')[0]]
        phase = self.phases[int(cwd.endswith('1717'))] if steps == 2 else 1
        rows = []
        for frame in range(100, 110):
            for full in range(2 - steps, 2):
                # A pre-load occurrence must never stand in for the requested launch.
                action = proc if frame == 100 or (frame, full) >= (102, phase) else '9'
                rows.append([str(len(rows)), str(frame), '0.0', str(full), str(1 / steps),
                             action, '0', str(frame), '0', '0', '0', '1.0'])
        if steps == 2 and self.change:
            row, column, value = self.change
            rows[row][column] = value
        Path(env['WWHD_LINK_TRACE']).write_text(''.join(' '.join(r) + '\n' for r in rows))

    def check_result(self, expected, *, error=None, **options):
        env = dict(HOP_STATE='synthetic', HOP_GAME=str(self.root / 'unused'), WWHD_FORK_HYBRID_FPS='120')
        output = io.StringIO()
        self.attempt += 1
        with patch.dict(os.environ, dict(env, **options), clear=True), contextlib.redirect_stdout(output), \
                patch.object(subprocess, 'run', side_effect=error or self.launch) as run:
            result = hop.main(['unused', self.root / ('out%d' % self.attempt)])
        self.assertEqual(result, expected, output.getvalue())
        self.assertEqual('PASS' in output.getvalue(), expected == 0)
        return run.call_count

    def test_both_kinds_and_phases(self):
        self.assertEqual(self.check_result(0), 6)
        self.phases = (1, 0)
        self.assertEqual(self.check_result(0, HOP_KINDS='back'), 3)
        for phase in (0, 1):
            self.phases = (phase, phase)
            self.check_result(2)

    def test_endpoint_mismatch(self):
        for column in (5, 7, 11):
            self.change = (-1, column, '999')
            self.check_result(1)

    def test_invalid_trace(self):
        self.check_result(2, HOP_FRAMES='9')  # Only eight complete frame ends.
        self.log = self.log.replace('step 100', 'step 109')
        self.check_result(2)  # All occurrences precede arrival.

    def test_invalid_cadence_and_measurements(self):
        for change in ((3, 1, '100'), (6, 0, '5'), (6, 1, '109'), (6, 3, '1'), (5, 4, '1.00'),
                       (7, 7, 'nan'), (6, 11, 'inf')):
            with self.subTest(change=change):
                self.change = change
                self.check_result(2)

    def test_unverified_runs(self):
        for error in (subprocess.TimeoutExpired('unused', 400), subprocess.CalledProcessError(1, 'unused')):
            self.assertEqual(self.check_result(2, error=error), 1)
        self.log += '[hybrid] fixed 60, output cap 120\n[hybrid] off, output cap 120\n'
        self.assertEqual(self.check_result(5), 1)
        self.log = ''
        self.assertEqual(self.check_result(2), 1)
        self.assertEqual(self.check_result(2, HOP_FRAMES='0'), 0)
        self.assertEqual(self.check_result(2, HOP_KINDS=''), 0)


if __name__ == '__main__':
    unittest.main()
