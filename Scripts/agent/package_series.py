"""T198: start the packaged game N times in a row and count the runs the graphics card did not survive.

Usage: python Scripts/agent/package_series.py [N] [arguments]    Report: Saved/Package/series-<start>.json
With arguments the runs alternate, without then with them, so that both share the same conditions.
A rate near 1 in 12 needs about 36 clean starts to be ruled out at 95 %: the series goes on after a failure."""
import json
import subprocess
import sys
import time

from package_scenarios import GAME, OUT, ROOT


def tally(runs):
    return {('changed' if arm else 'as_is'): '%d/%d' % (sum(r['ok'] for r in runs if r['changed'] == arm),
            sum(r['changed'] == arm for r in runs)) for arm in (False, True)}


def main(count, *extra):
    subprocess.run([sys.executable, str(ROOT / 'Scripts/agent/coord.py'), 'guard', 'editor'], check=True)
    start = time.strftime('%Y%m%d-%H%M%S')
    report = OUT / f'series-{start}.json'
    runs = []
    for index in range(count):
        arm = list(extra) if index % 2 else []
        log = OUT / f'series-{start}.log'
        with log.open('wb') as stream:
            process = subprocess.Popen([str(GAME / 'Binaries/Win64/UnrealMCPTest.exe'), '-AgentMode', '-benchmark',
                '-fps=60', '-windowed', '-ExitTimeout=120', '-NoProgressTimeout=60',
                '-DisablePlugins=ExternalGPUStatistics',
                '-PlanetScenario=' + (ROOT / 'Scripts/scenarios/gait.json').as_posix(), *arm],
                cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
            try:
                code = process.wait(timeout=150)
            except subprocess.TimeoutExpired:
                process.kill()
                code = process.wait()
        proof = GAME / 'Saved/Logs' / f'UnrealMCPTest-{process.pid}.result.json'
        result = json.loads(proof.read_bytes()) if proof.exists() else {}
        text = log.read_text(encoding='utf-8', errors='replace')
        hung = 'DEVICE_HUNG' in text or 'DEVICE_REMOVED' in text
        good = code == 0 and result.get('reason') == 'ok' and 'PlanetScenario: PASS' in text
        runs.append(dict(changed=bool(arm), pid=process.pid, exit=code, reason=result.get('reason'), seconds=result.get('duration_s'),
                         errors=(result.get('log') or {}).get('errors'), gpu_hung=hung, ok=good))
        if not good:
            log.replace(OUT / f'series-{start}-{process.pid}.log')   # kept for its breadcrumbs
        report.write_text(json.dumps(dict(extra=extra, tally=tally(runs), runs=runs),
                                     indent=1), encoding='utf-8')
        print(f'{index + 1}/{count}', runs[-1], flush=True)
    print(report, tally(runs))
    return 0 if all(r['ok'] for r in runs) else 1


if __name__ == '__main__':
    sys.exit(main(int(sys.argv[1]) if len(sys.argv) > 1 else 12, *sys.argv[2:]))
