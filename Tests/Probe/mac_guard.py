"""Monitor one macOS build or probe in its own process group. Keep raw device samples."""
import ctypes as ct
import json
import os
import re
import signal
import subprocess
import time
from pathlib import Path


def _thermal_reader():
    objc = ct.CDLL('/usr/lib/libobjc.A.dylib')
    ct.CDLL('/System/Library/Frameworks/Foundation.framework/Foundation')
    ptr = ct.c_void_p
    objc.objc_getClass.argtypes = objc.sel_registerName.argtypes = [ct.c_char_p]
    objc.objc_getClass.restype = objc.sel_registerName.restype = ptr
    objc.objc_msgSend.argtypes = [ptr, ptr]
    objc.objc_msgSend.restype = ptr
    info = objc.objc_msgSend(objc.objc_getClass(b'NSProcessInfo'), objc.sel_registerName(b'processInfo'))
    if not info:
        raise RuntimeError('NSProcessInfo unavailable')
    get_state = ct.CFUNCTYPE(ct.c_long, ptr, ptr)(('objc_msgSend', objc))
    selector = objc.sel_registerName(b'thermalState')
    return lambda: get_state(info, selector)


def _read(*args):
    return subprocess.check_output(args, timeout=3, text=True)


def _gpu_usage(stats):
    # Intel's first counter can exceed 100 during a p-state transition.
    # Keep both raw counters, never clamp a bad sample to a made-up percentage.
    def value(name):
        key = re.search(r'"' + re.escape(name) + r'"\s*=\s*(\d+)', stats)
        return int(key[1]) if key else None
    raw = value('Device Utilization %')
    current = value('Device Utilization % at cur p-state')
    if current is not None and current <= 100:
        return raw, current, 'current_p_state', current
    if raw is not None and raw <= 100:
        return raw, current, 'device', raw
    return raw, current, 'unavailable', None


def _sample(pid, thermal, log, low_limit_streak, drive=False):
    started = time.monotonic()
    level = thermal()
    power = _read('pmset', '-g', 'therm')
    limit = int(re.search(r'CPU_Speed_Limit\s*=\s*(\d+)', power)[1])
    free = int(re.search(r'free percentage:\s*(\d+)', _read('memory_pressure', '-Q'))[1])
    pressure = int(_read('sysctl', '-n', 'kern.memorystatus_vm_pressure_level'))
    resources_at = time.monotonic()
    group_load = {}
    # Build tools may create nested process groups. Include descendants as well.
    procs = {}
    tracked = set()
    workers = set()
    for line in _read('ps', '-ax', '-o', 'pid=,ppid=,pgid=,%cpu=,rss=,comm=').splitlines():
        child, parent, group, pct, kb, name = line.split(None, 5)
        task = name.rsplit('/', 1)[-1]
        # Log only system and project categories. Do not log user paths.
        if task in ('backupd', 'WindowServer', 'SystemUIServer', 'kernel_task',
                    'mds', 'mdworker_shared', 'OpenTrainSimulator-Mac-Shipping',
                    'ShaderCompileWorker', 'clang', 'ld', 'UE4Editor'):
            group_load[task] = group_load.get(task, 0.) + float(pct)
        if task == 'ShaderCompileWorker':
            workers.add(int(child))
        procs[int(child)] = (int(parent), float(pct), int(kb))
        if int(group) == pid:
            tracked.add(int(child))
    while True:
        more = {child for child, (parent, _, _) in procs.items() if parent in tracked} - tracked
        if not more:
            break
        tracked.update(more)
    cpu = sum(procs[child][1] for child in tracked)
    rss = sum(procs[child][2] for child in tracked)
    process_at = time.monotonic()
    gpu, current, gpu_source, utilization = _gpu_usage(_read('ioreg', '-r', '-c', 'IOAccelerator', '-l'))
    swap = _read('sysctl', '-n', 'vm.swapusage').strip()
    shaders = sorted(workers & tracked)
    low_limit_streak = low_limit_streak + 1 if limit < 45 else 0
    # Only an explicitly opted-in Beta3 session uses the power-management
    # estimate as telemetry. Never change the OS thermal or power settings.
    advisory = (os.environ.get('OT_BETA3_HOST') == 'cpu-advisory'
                and Path(getattr(log, 'name', '')).parent.name.startswith('Beta3'))
    row = dict(cpu_speed_advisory=advisory, shader_worker_pids=shaders, swap=swap, system_process_cpu_pct_one_core=round(
               sum(x[1] for x in procs.values()), 1), time=time.time(), monotonic=time.monotonic(), pgid=pid, thermal=level,
               cpu_speed_limit=limit, memory_free_pct=free, pressure=pressure,
               group_cpu_pct_one_core=round(cpu, 1), group_rss_kib=rss,
               system_gpu_raw=gpu, system_gpu_pstate_raw=current,
               system_gpu_source=gpu_source, system_gpu_pct=utilization)
    if advisory:
        row['background_cpu'] = {k:round(v, 1) for k, v in group_load.items() if v>=1}
        row['probe_ms'] = [round(t*1000) for t in (resources_at-started, process_at-resources_at, time.monotonic()-process_at)]
    print(json.dumps(row), file=log, flush=True)
    # The HUD reads the latest host sample at 2 Hz; health.jsonl retains the full record.
    f = Path(log.name).parent / 'resources.txt'
    if Path(log.name).name == 'health.jsonl':
        cap = max(1, os.cpu_count() or 1)
        percent = f'{utilization}%' if utilization is not None else 'N/A'
        tmp = f.with_suffix('.tmp')
        tmp.write_text(f'CPU {cpu/cap:.1f}%    GPU {percent}    RSS {rss/1024:.0f} MiB')
        tmp.replace(f)
    delay = time.monotonic() - started
    if drive and advisory and delay >= 2:
        raise RuntimeError('Drive halted: delayed OS response %.3f s: %s' % (delay, row))
    if drive and ((not advisory and limit < 100) or delay >= 2):
        raise RuntimeError('Drive halted: CPU limit or delayed OS response: ' + str(row))
    if (len(shaders) > 1 or level not in (0, 1) or pressure != 1 or free < 12
            or (not advisory and (limit < 35 or low_limit_streak >= 10))):
        raise RuntimeError('Host load threshold reached: ' + str(row))
    return low_limit_streak


def guarded(cmd, env, directory, timeout, *, drive=False):
    root = Path(directory)
    thermal = _thermal_reader()
    low_limit_streak = 0
    with (root / 'health.jsonl').open('x') as log, (root / 'console.log').open('x') as console:
        low_limit_streak = _sample(-1, thermal, log, low_limit_streak, drive)
        end = time.monotonic() + timeout
        process = subprocess.Popen(cmd, env=env, start_new_session=True,
                                   stdout=console, stderr=subprocess.STDOUT)
        last_poll = time.monotonic()
        try:
            while process.poll() is None:
                if time.monotonic() >= end:
                    raise TimeoutError('Wall time limit reached')
                if drive and time.monotonic() - last_poll >= 3:
                    raise RuntimeError('Drive halted: guard polling delayed')
                started = last_poll = time.monotonic()
                low_limit_streak = _sample(process.pid, thermal, log, low_limit_streak, drive)
                # Include the duration of the sample itself in the 1 s period.
                remaining = min(started + 1, end) - time.monotonic()
                if remaining > 0:
                    time.sleep(remaining)
            (root/'exit.json').write_text(json.dumps(dict(code=process.returncode,time=time.time())))
            return process.returncode
        except BaseException as error:
            print(json.dumps({'stop': str(error)}), file=log, flush=True)
            if process.poll() is None:
                os.killpg(process.pid, signal.SIGTERM)
                try:
                    process.wait(5)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait(10)
            (root/'exit.json').write_text(json.dumps(dict(code=process.poll(),time=time.time(),stop=str(error))))
            raise
