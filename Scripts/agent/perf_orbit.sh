#!/bin/sh
# Standalone-game measurement on a planet of the given radius in cm (default 100 km). Pictures: Saved/Screenshots
# No -AgentMode here: it adds -RenderOffScreen and the frame times triple (walk 21 ms to 75 ms, measured 2026-12-19).
set -eu
export MSYS_NO_PATHCONV=1
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=orbit
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
python "$root/Scripts/agent/coord.py" guard editor
stamp=$(python -c 'import time; print(time.time_ns())')
timeout 660 "/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -ModelContextProtocolPort=8010 -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=720 -NoProgressTimeout=180 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/perf_orbit.py"
python - "$root" "$stamp" "$PERF_RADIUS" <<'PY'
import json, sys
from pathlib import Path

root, stamp, radius = sys.argv[1:]
path = Path(root) / 'Saved' / ('orbit_%d.json' % float(radius))
if path.stat().st_mtime_ns <= int(stamp):
    raise SystemExit('Missing fresh orbit evidence')
d = json.loads(path.read_bytes())
if d.get('error'):
    raise SystemExit(d['error'])
levels = [entry['level'] for entry in d['detail_changes']]
if not (d['radius_cm'] == float(radius) and d['climb']['agl_m'] >= 20000 and
        d['space_entry_m'] > 0 and d['space_exit_m'] > 0 and d['descent']['agl_m'] <= 15 and
        0 < d['end_agl_m'] < 3 and d['end_plants'] > 0 and d['detail_samples'] > 0 and
        d['missing_samples'] == 0 and min(levels) < min(levels[0], levels[-1]) and
        all(abs(a - b) <= 1 for a, b in zip(levels, levels[1:])) and
        d['shots'][-3:] == ['foot 0', 'foot 1', 'foot 2']):
    raise SystemExit('Incomplete orbit or discontinuous sampled levels')
print('Flight and samples OK. Inspect the terrain and wind pictures separately.')
PY
