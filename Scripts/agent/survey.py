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
        valid = (data['entered_by_key'] and data['exited_by_key'] and len(data['tests']) == 12
                 and data['passed'] and all(t['passed'] for t in data['tests']))
    elif name == 'terrain':
        valid = len(data['shots']) == 12 and all(abs(v['height_m'] - v['distance'] / 2) < 0.25
                                                for v in data['shots'])
    elif name == 'terrain_motion':
        motion = data.get('motion', [])
        valid = [(v['site'], v['offset_cm']) for v in motion] == [
            (s, o) for s in ('Grassland', 'Desert', 'Forest') for o in (-30, -20, -10, 0, 10, 20, 30)]
        valid &= all(0.5 <= v['height_m'] <= 1.5 and abs(v['measured_cm'] - v['offset_cm']) < 1.0 for v in motion)
    elif name == 'terrain_cost':
        valid = all(len(v['deltas']) == 6 and v['off_ms'] > 0 for v in data['cost'].values()) and 1.4 <= data['height_m'] <= 1.8
    elif name == 'edge':
        valid = len(data['shots']) == 8 and all(v['off_cm'] < 1.0 for v in data['shots'])
    elif name == 'rock':
        valid = len(data['shots']) == 4 and all(v['off_cm'] < 1.0 and v['upright'] < 0.9 for v in data['shots'])
    elif name == 'water':
        valid = (len(data['shots']) == 12 or 'WATER_ONLY' in os.environ or 'WATER_VIEWS' in os.environ) and all(v.get('off_cm', 0.0) < 1.0 for v in data['shots'])
    elif name == 'wood':
        runs = {r['name']: r for r in data['runs']}
        # What must hold whatever the wood: tops are survived, dense wood and big trunks are not, small trees fall, what fell stays down.
        valid = data.get('complete') and all(r.get('entered') for r in runs.values())
        for key, wrecked in (('plane_skim', 0), ('plane_wood', 1), ('car_small', 0), ('car_big', 1), ('motorbike', 1), ('plane_dive', 1)):
            valid &= key not in runs or runs[key]['wrecked'] == wrecked
        valid &= all(r.get('body_above_ground_m', 0.0) > -0.6 for r in runs.values())
        valid &= 'car_small' not in runs or runs['car_small']['felled'] >= 1
        valid &= 'again' not in data or data['again']['nearest_m'] > 0.3
    elif name == 'parting':
        # A trail while moving; once still, only what stands there keeps plants down.
        valid = data.get('complete') and all(r['most'] >= 3 and all(p == 1.0 or abs(p) < 0.1 for _, p in r['after']) for r in data['runs'])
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
                valid &= bool(run.get('aimed_tree') and (run.get('felled') or run.get('wrecked')))   # a big trunk holds (PlanetWood)
    else:
        raise ValueError(name)
    if not valid:
        raise ValueError(f'Incomplete or failed survey: {name}')


def camera_range(data, files, archive):
    """Keep the original frames. Measure 8-bit output levels, not scene radiance."""
    from PIL import Image, ImageDraw
    expected = [(s, v) for s in ('spawn', 'Forest', 'Glacier', 'Desert')
                for v in ('land', 'sky', 'return', 'settled')]
    if os.environ.get('CAMERA_RANGE') == 'cycle':
        expected = [(s, v) for s in ('day', 'sunset', 'night', 'dawn')
                    for v in ('land', 'backlight', 'return', 'settled')]
    views = data['views']
    if len(files) != len(expected) or [(v['site'], v['view']) for v in views] != expected:
        raise ValueError('Incomplete camera series or unrelated screenshots')
    sheet = Image.new('RGB', (1600, 1000))
    draw = ImageDraw.Draw(sheet)
    for i, (view, path) in enumerate(zip(views, files)):
        with Image.open(path) as frame:
            gray = frame.convert('L')
            hist = gray.histogram()
            pixels = gray.width * gray.height
            view.update(file=path.name, black_pct=round(sum(hist[:5]) * 100 / pixels, 3),
                        white_pct=round(sum(hist[251:]) * 100 / pixels, 3),
                        mean=round(sum(k * n for k, n in enumerate(hist)) / pixels, 2))
            x, y = 400 * (i % 4), 250 * (i // 4)
            sheet.paste(frame.convert('RGB').resize((400, 225)), (x, y))
            draw.text((x + 4, y + 230), '{site} / {view}   Y {mean}   dark {black_pct}%   bright {white_pct}%'.format(**view))
    sheet.save(archive.with_suffix('.jpg'), quality=94)
    archive.with_suffix('.levels.json').write_text(json.dumps(data, indent=2), encoding='utf-8')


def main(name, *extra):
    subprocess.run([sys.executable, str(Path(__file__).with_name('coord.py')), 'guard', 'editor'], check=True)
    env = dict(os.environ, PERF_NAME=name, MSYS_NO_PATHCONV='1')
    start = time.time_ns()
    run = subprocess.Popen([str(EDITOR), str(ROOT / 'UnrealMCPTest.uproject'),
        '/Game/ProceduralPlanet/PlanetExplorer', '-game', '-AgentMode', '-DisablePlugins=ExternalGPUStatistics', '-ModelContextProtocolPort=8010',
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
    data = json.loads(archive.read_bytes())
    check(name, data, env.get('AIM') or ('tree' if env.get('AIM_TREE') else ''))
    if name == 'camera' and env.get('CAMERA_RANGE'):
        files = sorted((p for p in (saved / 'Screenshots/WindowsEditor').glob('ScreenShot*.png')
                        if p.stat().st_mtime_ns >= start), key=lambda p: p.stat().st_mtime_ns)
        camera_range(data, files, archive)


if __name__ == '__main__':
    main(*sys.argv[1:])
