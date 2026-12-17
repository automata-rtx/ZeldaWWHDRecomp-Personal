from pathlib import Path
import tempfile
import unittest

from check_move_speed import read


class MoveSpeedTraceTest(unittest.TestCase):
    def test_trace_requires_original_rate_steps(self):
        with tempfile.TemporaryDirectory() as directory:
            trace = Path(directory, 'link.trace')
            row = '1 100 0.0 1 {} 6 0 0 0 17 0 0 17 0 0 1 1 17\n'
            trace.write_text(row.format('1.0'))
            self.assertEqual(len(read(trace)), 1)
            trace.write_text(row.format('1.0') + row.format('0.5'))
            with self.assertRaisesRegex(ValueError, 'expected original-rate Link updates'):
                read(trace)
