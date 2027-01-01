"""UE 4.27.2 Mac build (Development or Shipping) with a host guard. No engine or SDK edits."""
import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

from mac_guard import guarded


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument('--ue-root', type=Path, default=Path('/Users/Shared/Epic Games/UE_4.27'))
    cli.add_argument('--out-dir', type=Path, required=True)
    cli.add_argument('--game', action='store_true')
    policy=cli.add_mutually_exclusive_group()
    policy.add_argument('--utility',action='store_true',
                     help='Use utility QoS with serial actions and normal file reads under the full drive guard.')
    policy.add_argument('--background',action='store_true',
                     help='Constrain only UBT and its compilers to the macOS background QoS class.')
    cli.add_argument('--config', choices=['Development', 'Shipping'], default='Development')
    cli.add_argument('--bve', choices=['ON', 'OFF'], default='ON')
    cli.add_argument('--timeout', type=int, default=900,
                     help='UBT wall time in seconds for serial builds (1-3600, default 900).')
    args = cli.parse_args()
    if not 1 <= args.timeout <= 3600:
        cli.error('--timeout must be between 1 and 3600 seconds')
    engine = args.ue_root.resolve() / 'Engine'
    version = json.loads((engine / 'Build/Build.version').read_text())
    if tuple(version[x + 'Version'] for x in ('Major', 'Minor', 'Patch')) != (4, 27, 2):
        raise SystemExit('Expected UE 4.27.2')
    if not args.game and args.config == 'Shipping':
        raise SystemExit('Editor target is only built in Development')
    env = os.environ.copy()
    env.setdefault('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
    # Mono UBT treats Git's octal escapes in non-ASCII paths as invalid
    # separators. Apply only to Git subprocesses of this build.
    key=int(env.get('GIT_CONFIG_COUNT','0'))
    env['GIT_CONFIG_COUNT']=str(key+1)
    env['GIT_CONFIG_KEY_'+str(key)]='core.quotePath'
    env['GIT_CONFIG_VALUE_'+str(key)]='false'
    env['OT_ENABLE_BVE_PLUGIN'] = args.bve
    root = Path(__file__).resolve().parents[2]
    target = 'OpenTrainSimulator' if args.game else 'OpenTrainSimulatorEditor'
    cmd = ['bash', str(engine / 'Build/BatchFiles/Mac/Build.sh'), target, 'Mac', args.config,
           '-Project=' + str(root / 'OpenTrainSimulator.uproject'), '-MaxParallelActions=1',
           '-NoHotReload', '-NoUBTMakefiles']
    clang = subprocess.check_output(['xcrun', 'clang', '--version'], text=True, env=env)
    # UE4 assumes delayed lookup for a friend in TScriptInterface. Keep the
    # engine's legacy diagnostics visible on this newer Clang.
    if 'Apple clang version 21.' in clang:
        cmd.append('-CompilerArguments=-fdelayed-template-parsing -Wno-error=deprecated-builtins '
                   '-Wno-error=deprecated-literal-operator -Wno-error=bitwise-instead-of-logical '
                   '-Wno-error=single-bit-bitfield-constant-conversion')
    if args.background:
        cmd=['/usr/sbin/taskpolicy','-b','-c','background',*cmd]
    elif args.utility:
        cmd=['/usr/bin/nice','-n','15','/usr/sbin/taskpolicy','-c','utility',*cmd]
    args.out_dir.mkdir(parents=True, exist_ok=False)
    (args.out_dir / 'build.json').write_text(json.dumps(
        dict(version=version, clang=clang, target=target, config=args.config, bve=args.bve, timeout=args.timeout, args=cmd), indent=2))
    code=guarded(cmd, env, args.out_dir, args.timeout, drive=True)
    # UE 4.27 Build.sh can mask Mono failures with a zero status.
    log=(args.out_dir/'console.log').read_text(errors='replace')
    if not code and ('FATAL UNHANDLED EXCEPTION' in log or 'Unhandled Exception:' in log):
        raise SystemExit('UBT terminated exceptionally despite shell exit 0')
    return code


if __name__ == '__main__':
    sys.exit(main())
