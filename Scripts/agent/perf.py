import csv, glob, os, sys
csv.field_size_limit(10**8)
path = max(glob.glob(os.path.expanduser('~/AppData/Local/UnrealEngine/5.8/Saved/Profiling/CSV/*.csv')), key=os.path.getmtime)
rows = list(csv.reader(open(path, encoding='utf-8', errors='ignore')))
head = rows[0]
def mean(i):
    v = []
    for r in rows[1200:-3]:
        try: v.append(float(r[i]))
        except Exception: pass
    return sum(v) / len(v) if v else 0.0
for n in ('FrameTime', 'GameThreadTime', 'GPUTime'):
    print('%-16s %.1f ms' % (n, mean(head.index(n))))
top = sorted(((mean(i), n) for i, n in enumerate(head) if n.startswith('GPU/')), reverse=True)[:14]
for a, n in top: print('%6.2f  %s' % (a, n))
