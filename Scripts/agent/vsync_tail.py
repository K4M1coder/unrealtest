"""Compare the final ten HUD-sized windows with PresentMon QPC events."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path


def peak_half_second(timestamps, freq, end):
    """Scan all half-second alignments, including those between fixed windows."""
    times = sorted(t for t in timestamps if end - 5 * freq <= t <= end)
    peak = None
    left = 0
    for right, t in enumerate(times):
        while left < right and 2 * (t - times[left + 1]) >= freq:
            left += 1
        span = t - times[left]
        if 2 * span >= freq:
            fps = (right - left) * freq / span
            if peak is None or fps > peak['fps']:
                peak = dict(fps=fps, end_s=round((t - end) / freq, 4))
    if peak:
        peak['fps'] = round(peak['fps'], 2)
    return peak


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
    result['peak_ticks'] = peak_half_second((t for t, _ in run['samples']), freq, end)
    result['peak_frame_starts'] = peak_half_second((t for t, _ in events), freq, end)
    result['swap_chains'] = Counter(r['SwapChainAddress'] for t, r in events if end - 5 * freq < t <= end)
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
