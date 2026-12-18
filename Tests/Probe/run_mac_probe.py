"""Bounded 4.27.2 Metal smoke test; actor ticks do not establish presentation FPS."""
import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

from mac_guard import guarded


def read_text(path):
    raw = path.read_bytes()
    return raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--ue-root', type=Path, default=Path('/Users/Shared/Epic Games/UE_4.27'))
    parser.add_argument('--project', type=Path, default=Path(__file__).resolve().parents[2]/'OpenTrainSimulator.uproject')
    parser.add_argument('--binary', type=Path, help='Optional packaged Mac executable')
    parser.add_argument('--out-dir', type=Path, required=True)
    parser.add_argument('--timeout', type=int, default=60, choices=range(1, 61), metavar='SECONDS')
    parser.add_argument('--frames', type=int, default=310)
    parser.add_argument('--toolchain')
    args = parser.parse_args()
    root = args.out_dir.resolve()
    engine = args.ue_root.resolve()/'Engine'
    v = json.loads((engine/'Build/Build.version').read_text())
    if tuple(v[k+'Version'] for k in ('Major','Minor','Patch')) != (4,27,2):
        raise SystemExit('Expected UE 4.27.2')
    if not 300 <= args.frames <= 800:
        raise SystemExit('Expected 300–800 diagnostic ticks')
    env = os.environ.copy()
    env.setdefault('DEVELOPER_DIR', '/Applications/Xcode.app/Contents/Developer')
    if args.toolchain:
        env['TOOLCHAINS'] = args.toolchain
    subprocess.run(['xcrun','--no-cache','metal','--version'],env=env,check=True,timeout=30)
    if args.binary:
        cmd = [str(args.binary.resolve())]
    else:
        cmd = [str(engine/'Binaries/Mac/UE4Editor.app/Contents/MacOS/UE4Editor'),
               str(args.project.resolve()), '-game']
    if not Path(cmd[0]).is_file():
        raise SystemExit('Missing binary: '+cmd[0])
    root.mkdir(parents=True, exist_ok=False)
    cmd += ['/Engine/Maps/Entry','-metal','-windowed','-ResX=640','-ResY=360','-NoSound',
            '-NoSplash','-unattended','-NoPause','-NoCrashDialog','-stdout','-FullStdOutLogOutput',
            '-OTProbe','-OTProbeFrames='+str(args.frames),'-OTProbeOut='+str(root),
            '-ABSLog='+str(root/'probe.log'),'-ExecCmds=t.MaxFPS 15']
    code = guarded(cmd, env, root, args.timeout)
    if code:
        raise SystemExit(f'UE process failed: {code}')
    summary = dict(line.split('=',1) for line in read_text(root/'summary.txt').splitlines() if '=' in line)
    if summary.get('rhi','').lower() != 'metal' or int(summary.get('frames','0')) != args.frames:
        raise SystemExit('Missing Metal RHI or tick count mismatch')
    shots = []
    for name in ('shot1_frame30.png','shot2_frame240.png'):
        path = root/name
        subprocess.run(['sips','-s','format','bmp',str(path),'--out',str(root/(name+'.bmp'))],check=True)
        bitmap = (root/(name+'.bmp')).read_bytes()
        data = bitmap[int.from_bytes(bitmap[10:14],'little'):]
        if len(data)<1024 or len(set(data))<4:
            raise SystemExit('Blank or incomplete image')
        shots.append(data)
    if shots[0] == shots[1]:
        raise SystemExit('No difference between shots')
    print('Smoke test artifacts ready for visual review. Summary times are actor ticks, not GPU presents.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
