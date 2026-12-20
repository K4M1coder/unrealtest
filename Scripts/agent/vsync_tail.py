"""Compare the final ten HUD-sized windows with PresentMon QPC events."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path


def summarize(run, trace):
    freq = run['frequency']
    end = run['quit_requested_after']
    rows = [r for r in trace if int(r['ProcessID']) == run['pid']]
    if not rows:
        raise ValueError('No matching process')
    key = next(k for k in rows[0] if 'QPC' in k.upper())
    events = [(int(r[key]), r) for r in rows]
    if not any(end - freq < t <= end for t, _ in events):
        raise ValueError('No trace coverage at the end of the run')
    result = dict(pid=run['pid'], states=run['states'], samples=len(run['samples']),
                  after_last_tick=sum(t > end for t, _ in events), windows=[])
    for i in range(-10, 0):
        lo, hi = end + i * freq // 2, end + (i + 1) * freq // 2
        ticks = [active for t, active in run['samples'] if lo < t <= hi]
        presents = [r for t, r in events if lo < t <= hi]
        result['windows'].append(dict(start_s=i / 2, game_ticks=len(ticks), foreground=sum(ticks),
                                      presents=len(presents), modes=Counter(r['PresentMode'] for r in presents),
                                      intervals=Counter(r['SyncInterval'] for r in presents),
                                      displayed=sum(r['DisplayedTime'] not in ('NA', '') and
                                                    float(r['DisplayedTime']) > 0 for r in presents)))
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run', type=Path)
    parser.add_argument('trace', type=Path)
    args = parser.parse_args()
    with args.trace.open(encoding='utf-8-sig', newline='') as stream:
        print(json.dumps(summarize(json.loads(args.run.read_bytes()), csv.DictReader(stream)), indent=2))
