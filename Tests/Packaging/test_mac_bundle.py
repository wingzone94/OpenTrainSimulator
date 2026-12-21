"""Regression cases for an app that booted in Stage but not from its ZIP."""
import io
import stat
import unittest
import zipfile
from pathlib import Path
from tempfile import TemporaryDirectory

from mac_bundle import RUNTIME_DIRS, add_runtime_dirs, check_runtime_dirs


class TestMacBundle(unittest.TestCase):
    prefix = 'OpenTrain Simulator Beta4/OpenTrain Simulator Beta4.app/'

    def test_empty_directories_after_unzip(self):
        with TemporaryDirectory() as tmp:
            src = Path(tmp) / 'staged.app'
            for rel in RUNTIME_DIRS:
                (src / rel).mkdir(parents=True)
            buf = io.BytesIO()
            with zipfile.ZipFile(buf, 'w') as out:
                add_runtime_dirs(out, src, self.prefix)
                out.writestr(self.prefix + 'Contents/Info.plist', b'plist')
            with zipfile.ZipFile(buf) as saved:
                check_runtime_dirs(saved, self.prefix)
                saved.extractall(tmp)
            for rel in RUNTIME_DIRS:
                self.assertTrue((Path(tmp) / self.prefix / rel).is_dir())

    def test_files_only_and_partial_archive(self):
        for missing in (None, *RUNTIME_DIRS):
            with self.subTest(missing=missing), zipfile.ZipFile(io.BytesIO(), 'w') as out:
                out.writestr(self.prefix + 'Contents/Info.plist', b'plist')
                for rel in RUNTIME_DIRS:
                    if missing is not None and rel != missing:
                        out.writestr(self.prefix + rel + '/', b'')
                with self.assertRaisesRegex(ValueError, 'Missing UE Mac'):
                    check_runtime_dirs(out, self.prefix)

    def test_missing_from_staging(self):
        with TemporaryDirectory() as tmp, zipfile.ZipFile(io.BytesIO(), 'w') as out:
            with self.assertRaisesRegex(ValueError, 'Missing staged'):
                add_runtime_dirs(out, tmp, self.prefix)

    def test_non_traversable_or_symbolic_link(self):
        for mode in (stat.S_IFDIR | 0o600, stat.S_IFLNK | 0o755):
            with self.subTest(mode=mode), zipfile.ZipFile(io.BytesIO(), 'w') as out:
                info = zipfile.ZipInfo(self.prefix + RUNTIME_DIRS[0] + '/')
                info.external_attr = mode << 16
                out.writestr(info, b'')
                with self.assertRaisesRegex(ValueError, 'Invalid archive'):
                    check_runtime_dirs(out, self.prefix)

    def test_file_is_not_a_directory(self):
        with zipfile.ZipFile(io.BytesIO(), 'w') as out:
            out.writestr(self.prefix + RUNTIME_DIRS[0], b'')
            with self.assertRaisesRegex(ValueError, 'File shadows'):
                check_runtime_dirs(out, self.prefix)


if __name__ == '__main__':
    unittest.main()
