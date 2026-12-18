"""Build the UE4 Mac global shader cache separately from the presentation probe."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import time

from mac_guard import guarded


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--ue-root', type=Path, default=Path('/Users/Shared/Epic Games/UE_4.27'))
    parser.add_argument('--out-dir', type=Path, required=True)
    parser.add_argument('--timeout', type=int, default=900)
    args = parser.parse_args()
    engine = args.ue_root.resolve()/'Engine'
    project = Path(__file__).resolve().parents[2]
    v = json.loads((engine/'Build/Build.version').read_text())
    if tuple(v[k+'Version'] for k in ('Major','Minor','Patch')) != (4,27,2):
        raise SystemExit('Expected UE 4.27.2')
    root = args.out_dir.resolve()
    root.mkdir(parents=True, exist_ok=False)
    env = os.environ.copy()
    env.setdefault('DEVELOPER_DIR','/Applications/Xcode.app/Contents/Developer')
    subprocess.run(['xcrun','--no-cache','metal','--version'],env=env,check=True,timeout=30)
    cmd = [str(engine/'Binaries/Mac/UE4Editor-Cmd'), str(project/'OpenTrainSimulator.uproject'),
           '-run=CookGlobalShaders','-platform=MacNoEditor','-unattended','-nop4','-nosound',
           '-stdout','-FullStdOutLogOutput','-ABSLog='+str(root/'shaders.log')]
    started = time.time()
    result = guarded(cmd,env,root,args.timeout)
    if result:
        return result
    cache = project/'Saved/CookGlobalShaders/MacNoEditor/Engine/GlobalShaderCache-SF_METAL_SM5.bin'
    if not cache.is_file() or cache.stat().st_size == 0 or cache.stat().st_mtime < started:
        raise SystemExit('No current global shader file')
    print('Global cache:', cache, cache.stat().st_size, 'bytes. Presentation untested.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
