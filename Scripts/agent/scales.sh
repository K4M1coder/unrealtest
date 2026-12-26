#!/bin/sh
# D12: the maps of each scale, computed by two runs of the engine: the same prints, and how long each took.
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root"
for n in 1 2; do
  sh Scripts/agent/test.sh UnrealMCPTest.Scales | tail -1
  cp Saved/scales.json "Saved/scales_$n.json"
done
python - <<'PY'
import json
a, b = (json.load(open('Saved/scales_%d.json' % n)) for n in (1, 2))
names = 'galaxie systeme corps continent region terrain sol detail'.split()
bad = 0
for key in a:
    if key == 'side':
        continue
    seed, i = key.split()
    same = a[key]['hash'] == b[key]['hash']
    bad += not same
    print('%5s %-10s %s %s %6.2f ms %6.2f ms' % (seed, names[int(i)], a[key]['hash'], 'identique' if same else 'DIFFERENT', a[key]['ms'], b[key]['ms']))
raise SystemExit(1 if bad else 0)
PY
