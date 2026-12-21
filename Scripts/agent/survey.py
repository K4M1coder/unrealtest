"""Run one non-FPS survey and require fresh evidence from the exact game process."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
EDITOR = Path('C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe')


def check(name, data, aim=''):
    if data.get('error'):
        raise ValueError(data['error'])
    if name == 'keyboard':
        valid = len(data['tests']) == 12 and data['passed'] and all(t['passed'] for t in data['tests'])
    elif name == 'camera':
        valid = data['complete'] and any(v['enabled'] and v['weight'] > 0 for v in data['volumes'])
    elif name == 'shore':
        valid = data['close_camera'] and len(data['probes']) == 5 and all(
            len(p['heights_cm']) == 80 and p['depth_cm'] > 0 for p in data['probes'])
    elif name == 'transitions':
        expected = {'wall': 'CLIMB', 'space': 'SPACE', 'landing': 'SPACE', 'swim': 'SWIM'}
        for key, state in expected.items():
            run = data['runs'][key]
            states = [s[1] for s in run['states']]
            if state not in states or 'NONE' not in states or run['peak_cm'] > 60:
                raise ValueError(f'{key}: {run}')
        valid = [s[2] for s in data['runs']['swim']['states']][-2:] == [True, False]
    elif name == 'damage':
        valid = bool(data['runs'])
        for run in data['runs']:
            valid &= bool(run.get('entered'))
            if aim in ('rock', 'cliff'):
                asset = 'GC_PlanetRock' if aim == 'rock' else 'GC_PlanetCliff'
                valid &= bool(run.get('aimed_tree') and run.get('broken') and any(
                    c['asset'] == asset and c['transforms'] > 1 and c['simulating']
                    # The calibrated impact starts 40 m from the car. Reject explosive separation.
                    and c['world_spread_cm'] < 4000 and c['pair_changes_over_25cm'] >= 2
                    and len(c['heights_m']) == c['transforms'] and min(c['heights_m']) >= -0.25
                    for c in run.get('collections', [])))
            elif aim == 'tree':
                valid &= bool(run.get('aimed_tree') and run.get('felled'))
    else:
        raise ValueError(name)
    if not valid:
        raise ValueError(f'Incomplete or failed survey: {name}')


def main(name, *extra):
    subprocess.run([sys.executable, str(Path(__file__).with_name('coord.py')), 'guard', 'editor'], check=True)
    env = dict(os.environ, PERF_NAME=name, MSYS_NO_PATHCONV='1')
    start = time.time_ns()
    run = subprocess.Popen([str(EDITOR), str(ROOT / 'CodexMCPTest.uproject'),
        '/Game/ProceduralPlanet/PlanetExplorer', '-game', '-AgentMode', '-ModelContextProtocolPort=8010',
        '-ExitTimeout=240', '-NoProgressTimeout=120', '-windowed', '-ResX=1920', '-ResY=1080',
        '-unattended', *extra, f'-ExecCmds=t.MaxFPS 0,r.VSync 0,py {ROOT.as_posix()}/Scripts/agent/{name}_look.py'],
        cwd=ROOT, env=env)
    try:
        code = run.wait(timeout=270)
    except subprocess.TimeoutExpired:
        run.kill()
        run.wait()
        raise
    print(f'{name} PID {run.pid}, exit {code}')
    if code:
        raise SystemExit(code)
    saved = ROOT / 'Saved'
    proof = saved / 'Logs' / f'UnrealEditor-{run.pid}.result.json'
    result = json.loads(proof.read_bytes())
    if (proof.stat().st_mtime_ns < start or result['pid'] != run.pid or result['exit_code'] or
            result['reason'] != 'ok' or result['log']['errors']):
        raise SystemExit(f'Inspect {proof} and compare the log against the baseline')
    path = saved / f"{name}_{int(float(env.get('PERF_RADIUS', '10000000')))}.json"
    if path.stat().st_mtime_ns < start:
        raise SystemExit(f'Stale evidence: {path}')
    archive = saved / 'Measurements' / f'{name}-{start}-{run.pid}.json'
    archive.parent.mkdir(exist_ok=True)
    shutil.copyfile(path, archive)
    print(archive)
    check(name, json.loads(archive.read_bytes()), env.get('AIM') or ('tree' if env.get('AIM_TREE') else ''))


if __name__ == '__main__':
    main(*sys.argv[1:])
