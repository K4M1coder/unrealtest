"""Run the packaged game directly so its result PID matches the launched process."""
import json
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Saved/Package'
GAME = OUT / 'Windows/UnrealMCPTest'


def run(name, summary):
    scenario = ROOT / 'Scripts/scenarios' / (name + '.json')
    log = OUT / (name + '.log')
    started = time.time_ns()
    with log.open('wb') as stream:
        process = subprocess.Popen([str(GAME / 'Binaries/Win64/UnrealMCPTest.exe'),
            '-AgentMode', '-benchmark', '-fps=60', '-windowed', '-ExitTimeout=600',
            '-NoProgressTimeout=180', '-DisablePlugins=ExternalGPUStatistics',
            '-PlanetScenario=' + scenario.as_posix()],
            cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
        try:
            code = process.wait(timeout=630)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            raise
    proof = GAME / 'Saved/Logs' / f'UnrealMCPTest-{process.pid}.result.json'
    print(f'== {name} exit {code} PID {process.pid}', file=summary, flush=True)
    if not proof.exists() or proof.stat().st_mtime_ns < started:
        print('Missing fresh result', file=summary)
        return False
    result = json.loads(proof.read_bytes())
    # Only the last lines are needed for the scenario verdict.
    with log.open('rb') as stream:
        stream.seek(max(0, log.stat().st_size - 65536))
        lines = [line for line in stream.read().decode('utf-8', 'replace').splitlines()
                 if 'PlanetScenario:' in line and ('PASS:' in line or 'FAIL:' in line)]
    print(*lines, sep='\n', file=summary)
    print(result['reason'], 'errors', result['log']['errors'], file=summary, flush=True)
    return (code == result['exit_code'] == 0 and result['pid'] == process.pid
            and result['reason'] == 'ok' and result['log']['errors'] == 0
            and len(lines) == 1 and f'PlanetScenario: PASS: {scenario.name} ' in lines[0])


def main():
    report = OUT / 'scenarios.txt'
    with report.open('w', encoding='utf-8') as summary:
        passed = [run(name, summary) for name in ('gait', 'transitions')]
    print(report.read_text(encoding='utf-8'))
    return 0 if all(passed) else 1


if __name__ == '__main__':
    sys.exit(main())
