"""No game or build needed: exercise both editions with synthetic host output."""
import contextlib
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

if __package__:
    from . import conformance
else:
    import conformance


def output(cc):
    entry, dat = ('00636601', 'genie_x1') if cc else ('00632881', 'genie')
    return (f'entering 0x{entry}\nopen data\\{dat}.dat -> ok\n'
            'SetDisplayMode(800, 600, 8)\nframe 100 presented\n'
            'CreateWindowExA "InputDisabledWindow"\nExitProcess(0)\n')


class ConformanceTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name) / 'test edition'
        self.log = self.root / 'work' / 'conformance.log'
        stub = patch.object(conformance.subprocess, 'run')
        self.run_host = stub.start()
        self.addCleanup(stub.stop)

    def stage(self, cc=False):
        for name in (('build/swgbccrecomp.exe', 'work/battlegrounds_x1.exe',
                      'game/Data/genie_x1.dat') if cc else
                     ('build/swgbrecomp.exe', 'work/Battlegrounds.exe', 'game/Data/GENIE.DAT')):
            p = self.root / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.touch()
        self.run_host.return_value = subprocess.CompletedProcess([], 0, output(cc).encode(), b'')

    def check(self, *args):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = conformance.main(['--root', str(self.root), *args])
        return code, out.getvalue()

    def test_base_and_cc(self):
        for cc in (False, True):
            self.stage(cc)
            code, report = self.check('--require-data', *(['--cc'] if cc else []))
            self.assertEqual(code, 0)
            self.assertIn('5/5', report)
            cmd = self.run_host.call_args.args[0]
            self.assertEqual(Path(cmd[0]).name, 'swgbccrecomp.exe' if cc else 'swgbrecomp.exe')
            self.assertEqual(Path(self.run_host.call_args.kwargs['cwd']), self.root)
            self.assertEqual(self.log.read_text(), output(cc))

    def test_skip_or_require_data(self):
        for args in ([], ['--cc']):
            code, report = self.check(*args)
            self.assertEqual((code, report.count('SKIP:')), (0, 5))
            self.assertNotEqual(self.check(*args, '--require-data')[0], 0)
        self.run_host.assert_not_called()

    def test_cc_requires_own_root_and_executable(self):
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as err:
            conformance.main(['--cc'])
        self.assertEqual(err.exception.code, 2)
        self.stage()
        self.assertNotEqual(self.check('--cc', '--require-data')[0], 0)
        self.run_host.assert_not_called()

    def test_require_cc_data_does_not_accept_only_base_dat(self):
        self.stage()
        self.stage(True)
        (self.root / 'game/Data/genie_x1.dat').unlink()
        self.assertNotEqual(self.check('--cc', '--require-data')[0], 0)
        self.run_host.assert_not_called()

    def test_base_log_cannot_pass_cc(self):
        self.stage(True)
        self.run_host.return_value.stdout = output(False).encode()
        code, report = self.check('--cc')
        self.assertEqual(code, 1)
        self.assertIn('FAIL: boot', report)
        self.assertIn('FAIL: genie', report)

    def test_nonzero_exit_and_override(self):
        self.stage()
        self.run_host.return_value.returncode = 3
        host = self.root / 'custom.exe'
        host.touch()
        code, report = self.check(str(host), '--exit-at', '45')
        self.assertEqual(code, 1)
        self.assertIn('FAIL: exit', report)
        self.assertEqual(Path(self.run_host.call_args.args[0][0]), host)
        self.assertIn('45:move:40:565,46:click:40:565', self.run_host.call_args.args[0])

    def test_timeout_preserves_partial_log(self):
        self.stage()
        self.log.write_text(output(False))
        self.run_host.side_effect = subprocess.TimeoutExpired([], 120, output=b'partial\n', stderr=b'stalled\n')
        code, report = self.check()
        self.assertEqual(code, 1)
        self.assertIn('timed out', report)
        self.assertEqual(self.log.read_text(), 'partial\nstalled\n')


if __name__ == '__main__':
    unittest.main()
