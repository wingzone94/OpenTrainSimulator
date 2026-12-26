"""Host-guarded UE 4.27.2 MacNoEditor Cook and Stage/Pak/Archive steps (separated)."""
import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

from mac_guard import guarded
from verify_cook import verify as verify_cook


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument('--ue-root', type=Path, default=Path('/Users/Shared/Epic Games/UE_4.27'))
    cli.add_argument('--out-dir', type=Path, required=True)
    cli.add_argument('--mode', choices=['cook', 'stage'], required=True)
    cli.add_argument('--config', choices=['Development', 'Shipping'], default='Development')
    cli.add_argument('--archive-dir', type=Path, help='Required for --mode stage')
    cli.add_argument('--uncompressed', action='store_true', help='Stage a Pak without compression to reduce CPU load')
    cli.add_argument('--serial-shaders',action='store_true',
                     help='Compile locally on a single shader thread inside the editor')
    cli.add_argument('--timeout', type=int, default=900)
    cli.add_argument('--utility', action='store_true',
                     help='Keep the worker at utility priority while leaving the guard responsive')
    cli.add_argument('--background', action='store_true',
                     help='Constrain the worker to the macOS background QoS class, as build_mac.py does')
    args = cli.parse_args()

    engine = args.ue_root.resolve() / 'Engine'
    project = Path(__file__).resolve().parents[2]
    version = json.loads((engine / 'Build/Build.version').read_text())
    if tuple(version[x + 'Version'] for x in ('Major', 'Minor', 'Patch')) != (4, 27, 2):
        raise SystemExit('Expected UE 4.27.2')

    env = os.environ.copy()
    env.setdefault('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
    subprocess.run(['xcrun', '--no-cache', 'metal', '--version'], env=env, check=True, timeout=30)

    out_dir = args.out_dir.resolve()
    out_dir.mkdir(parents=True, exist_ok=False)

    if args.mode == 'cook':
        cmd = [
            str(engine / 'Binaries/Mac/UE4Editor-Cmd'),
            str(project / 'OpenTrainSimulator.uproject'),
            '-run=Cook',
            '-TargetPlatform=MacNoEditor',
            '-fileopenlog',
            '-unattended',
            '-nop4',
            '-nosound',
            '-stdout',
            '-FullStdOutLogOutput',
            '-ABSLog=' + str(out_dir / 'cook.log'),
        ]
        if args.serial_shaders:
            # 4.27 Shutdown waits for each runnable's thread, even when no
            # thread was created. Keep async enabled, bind to one local
            # thread without a concurrent external ShaderCompileWorker.
            cmd.append('-noshaderworker')
    else:
        if not args.archive_dir:
            raise SystemExit('--archive-dir is required for --mode stage')
        archive_dir = args.archive_dir.resolve()
        if archive_dir.exists():
            raise SystemExit(f'Archive dir already exists (use a fresh dir): {archive_dir}')
        cmd = [
            'bash',
            str(engine / 'Build/BatchFiles/RunUAT.sh'),
            'BuildCookRun',
            '-project=' + str(project / 'OpenTrainSimulator.uproject'),
            '-noP4',
            '-platform=Mac',
            '-clientconfig=' + args.config,
            '-skipbuild',
            '-skipcook',
            '-stage',
            '-pak',
            '-ForceUncompressed' if args.uncompressed else '-compressed',
            '-archive',
            '-archivedirectory=' + str(archive_dir),
            '-prereqs',
            '-nodebuginfo',
            '-unattended',
            '-utf8output',
        ]
        if args.config == 'Shipping':
            cmd.append('-distribution')

    if args.background:
        cmd = ['/usr/sbin/taskpolicy', '-b', '-c', 'background', *cmd]
    elif args.utility:
        cmd = ['/usr/bin/nice', '-n', '13', '/usr/sbin/taskpolicy', '-c', 'utility', *cmd]
    (out_dir / 'step.json').write_text(json.dumps(
        dict(version=version, mode=args.mode, config=args.config, cmd=cmd), indent=2))
    result=guarded(cmd, env, out_dir, args.timeout, drive=True)
    if result==0 and args.mode=='cook' and not verify_cook(out_dir):
        return 74
    return result


if __name__ == '__main__':
    sys.exit(main())
