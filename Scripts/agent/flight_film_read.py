"""Reads what flight_film.sh recorded: jumps of the camera and of the plane in the planet's frame, and pictures with squares that blink
(a block unlike both its neighbours in time, while these look alike). python Scripts/agent/flight_film_read.py"""
import glob, json, math, statistics
from PIL import Image

run = json.load(open('Saved/film_10000000.json'))
T = run['track']
moved = [i for i in range(1, len(T)) if T[i][1] != T[i - 1][1]]
print('land ahead, km of 30:', run.get('land'), ' squares shown', min(t[2] for t in T), 'to', max(t[2] for t in T))
print('frames', len(T), 'recentres', T[-1][1] - T[0][1], 'longest ms', run['longest_recenter_ms'], 'speed m/s', statistics.mean(t[12] for t in T) / 100)
print('recentred at', moved)
near = {m + k for m in moved for k in range(-1, 4)}


def report(name, places, unit, timed=True):
    """Change of speed from one frame to the next, as a distance."""
    jolt = {}
    for i in range(2, len(places)):
        a, b = (T[i - 1][0], T[i][0]) if timed else (1.0, 1.0)
        jolt[i] = b * math.dist([(q - p) / a for p, q in zip(places[i - 2], places[i - 1])], [(q - p) / b for p, q in zip(places[i - 1], places[i])])
    worst = max(jolt, key=jolt.get)
    print('%-5s %s: median %.3f, worst %.3f (frame %d), worst at a recentre %.3f' % (
        name, unit, statistics.median(jolt.values()), jolt[worst], worst, max([v for i, v in jolt.items() if i in near] or [0])))


report('eye', [t[3:6] for t in T], 'cm')
report('plane', [t[6:9] for t in T], 'cm')
report('arm', [[t[3 + k] - t[6 + k] for k in range(3)] for t in T], 'cm')
report('look', [[math.degrees(v) for v in t[9:12]] for t in T], 'deg', False)

files = sorted(glob.glob('Saved/Screenshots/WindowsEditor/MovieFrame*.png'))
G = [list(Image.open(f).convert('L').resize((40, 22), Image.BOX).getdata()) for f in files]
if G:
    blink = []
    for n in range(1, len(G) - 1):
        score, block = max((min(abs(b - a), abs(b - c)) - abs(c - a), k) for k, (a, b, c) in enumerate(zip(G[n - 1], G[n], G[n + 1])))
        blink.append((score, n, block % 40, block // 40))
    print('pictures', len(G), 'with a block blinking by 6 levels or more:', sum(b[0] >= 6 for b in blink))
    for b in sorted(blink, reverse=True)[:14]:
        print('  %d levels, frame %d, block %d,%d' % b)
    step = [(statistics.mean(abs(a - b) for a, b in zip(G[n - 1], G[n])), n) for n in range(1, len(G))]
    print('whole picture step: median %.2f, largest' % statistics.median(s for s, _ in step), [(n, round(s, 1)) for s, n in sorted(step, reverse=True)[:10]])

# What came and went on the ground (planet.Journal), and what of it blinked: the same square back or gone again within two seconds.
import csv, collections, os
if os.path.exists('Saved/journal.csv'):
    start = {int(t[13]): i for i, t in enumerate(T)}
    seen, again, count = {}, collections.Counter(), collections.Counter()
    events = []
    for row in csv.DictReader(open('Saved/journal.csv')):
        frame = start.get(int(row['frame']))
        if frame is None:
            continue
        key = tuple(int(row[k]) for k in ('face', 'level', 'x', 'y')) + (row['what'] in ('plants', 'bare'),)
        events.append((frame, row['what'], key, [float(row[k]) for k in ('px', 'py', 'pz')], float(row['size'])))
        count[row['what']] += 1
        if key in seen and frame - seen[key][0] < 80 and seen[key][1] != row['what']:
            again[(row['what'], key[1])] += 1
        seen[key] = (frame, row['what'])
    print('events', dict(count))
    print('blinked (came and went within 80 frames), by kind and level:', dict(again))

    def place(i, p):
        """Where a place of the planet is in picture i (0..1), and its distance, with the horizon level."""
        eye, ahead = T[i][3:6], T[i][9:12]
        up = [v / math.hypot(*eye) for v in eye]
        right = [up[1] * ahead[2] - up[2] * ahead[1], up[2] * ahead[0] - up[0] * ahead[2], up[0] * ahead[1] - up[1] * ahead[0]]
        n = math.hypot(*right); right = [v / n for v in right]
        top = [ahead[1] * right[2] - ahead[2] * right[1], ahead[2] * right[0] - ahead[0] * right[2], ahead[0] * right[1] - ahead[1] * right[0]]
        d = [a - b for a, b in zip(p, eye)]
        depth = sum(a * b for a, b in zip(d, ahead))
        if depth <= 0:
            return None
        return 0.5 + 0.5 * sum(a * b for a, b in zip(d, right)) / depth, 0.5 - 0.5 * 16 / 9 * sum(a * b for a, b in zip(d, top)) / depth, math.hypot(*d)

    if G:
        # The strongest blinks of the film beside what happened on the ground in that part of the picture at that moment.
        for score, n, bx, by in sorted(blink, reverse=True)[:14]:
            near_by = []
            for frame, what, key, p, size in events:
                if abs(frame - n) <= 1:
                    at = place(min(n, len(T) - 1), p)
                    if at and abs(at[0] * 40 - bx) < 3 + 20 * size / at[2] and abs(at[1] * 22 - by) < 3 + 20 * size / at[2]:
                        near_by.append('%s L%d %.0f m at %.1f km' % (what, key[1], size / 100, at[2] / 1e5))
            print('  frame %d block %d,%d (%d): %s' % (n, bx, by, score, '; '.join(near_by[:5]) or 'nothing on the ground'))
