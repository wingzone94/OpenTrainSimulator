"""Exercise the serial UBT launcher without starting Unreal."""
import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
import build_mac


class BuildBudget(unittest.TestCase):
    def test_limits(self):
        for value in ('0', '3601', '-1'):
            with self.subTest(value=value), patch.object(sys, 'argv', ['build_mac', '--out-dir', 'unused', '--timeout', value]), contextlib.redirect_stderr(io.StringIO()) as err:
                with self.assertRaises(SystemExit):
                    build_mac.main()
                self.assertIn('--timeout must be', err.getvalue())

    def test_drive_guard_and_serial_actions(self):
        for extra, seconds in [([], 900), (['--utility', '--timeout', '3600'], 3600)]:
            with self.subTest(extra=extra), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                out = root / 'log'
                version = root / 'Engine/Build/Build.version'
                version.parent.mkdir(parents=True)
                version.write_text('{"MajorVersion":4,"MinorVersion":27,"PatchVersion":2}')
                argv = ['build_mac', '--ue-root', tmp, '--out-dir', str(out)] + extra

                def guarded(cmd, env, directory, timeout, *, drive):
                    self.assertIs(drive, True)
                    self.assertIn('-MaxParallelActions=1', cmd)
                    self.assertEqual(timeout, seconds)
                    (directory / 'console.log').write_text('')
                    return 0

                with patch.object(sys, 'argv', argv), patch.object(build_mac.subprocess, 'check_output', return_value='clang'), patch.object(build_mac, 'guarded', side_effect=guarded) as guard:
                    self.assertEqual(build_mac.main(), 0)
                    guard.assert_called_once()
                self.assertEqual(json.loads((out / 'build.json').read_text())['timeout'], seconds)
