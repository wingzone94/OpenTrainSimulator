"""Preserve the empty directories used by UE 4.27's FMacPlatformProcess::BaseDir."""
from pathlib import Path
import stat
import zipfile


# A file-only manifest misses these leaves. Without either directory, UE falls
# back to the parent of the .app and looks for an external project descriptor.
RUNTIME_DIRS = ('Contents/UE4/Engine/Binaries/Mac',
                'Contents/UE4/OpenTrainSimulator/Binaries/Mac')


def add_runtime_dirs(archive, app, prefix):
    """Add both directory entries ahead of the file payloads, with POSIX modes."""
    for rel in RUNTIME_DIRS:
        directory = Path(app) / rel
        if not directory.is_dir() or directory.is_symlink():
            raise ValueError('Missing staged Mac directory: ' + rel)
        archive.write(directory, prefix + rel + '/', compress_type=zipfile.ZIP_STORED)


def check_runtime_dirs(archive, prefix):
    """Require an explicit directory record with traversal permission for each leaf."""
    leaves = {prefix + rel for rel in RUNTIME_DIRS}
    required = {leaf + '/' for leaf in leaves}
    for entry in archive.infolist():
        if not entry.is_dir():
            if entry.filename in leaves:
                raise ValueError('File shadows Mac directory: ' + entry.filename)
            continue
        mode = entry.external_attr >> 16
        if (entry.filename not in required or not stat.S_ISDIR(mode)
                or not mode & stat.S_IXUSR or entry.file_size):
            raise ValueError('Invalid archive directory: ' + entry.filename)
        required.remove(entry.filename)
    if required:
        raise ValueError('Missing UE Mac launch directories: ' + ', '.join(sorted(required)))
