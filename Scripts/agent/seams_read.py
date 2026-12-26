"""Reads the film of seams_film.sh. In each block of 16 by 16 pixels, the change from one picture to the next beyond what the block does while nothing
comes nearer. A jump is a block that changes by 3 levels or more of 255 in one frame. python Scripts/agent/seams_read.py [sheet.jpg]"""
import glob, json, statistics, sys
from PIL import Image, ImageChops

WIDE, HIGH, JUMP = 80, 45, 3.0
run = json.load(open('Saved/seams_10000000.json'))
files = sorted(glob.glob('Saved/Screenshots/WindowsEditor/MovieFrame*.png'))
print('pictures', len(files))
tiles = []
# The engine writes a few pictures less than asked: the films are parted where the whole picture changes, their first pictures dropped.
small = [Image.open(f).convert('L').resize((16, 9), Image.BOX) for f in files]
cuts = [0] + [n for n in range(1, len(small)) if statistics.mean(ImageChops.difference(small[n - 1], small[n]).get_flattened_data()) > 12] + [len(files)]
parts = [(a, b) for a, b in zip(cuts, cuts[1:]) if b - a > 100]
assert len(parts) == len(run['runs']), parts
# Under the horizon only: the high clouds drift.
SKY = {'sol': 23, 'avion': 18, 'descente': 12}
for r, (first, last) in zip(run['runs'], parts):
    mine = files[first + 2:last]
    if len(mine) < 60 or min(Image.open(mine[30]).convert('L').resize((1, 1), Image.BOX).get_flattened_data()) < 20:
        print(r['name'], 'no picture, or a black one')
        continue
    pictures = [Image.open(f).convert('RGB') for f in mine]
    change = []
    for a, b in zip(pictures, pictures[1:]):
        # Mean over the block of the signed change of each channel, the strongest of the three: grain cancels out, a change of tint or light stays.
        up = ImageChops.subtract(b, a, 1.0, 0).resize((WIDE, HIGH), Image.BOX).convert('RGB').get_flattened_data()
        down = ImageChops.subtract(a, b, 1.0, 0).resize((WIDE, HIGH), Image.BOX).convert('RGB').get_flattened_data()
        change.append([max(max(u, d) for u, d in zip(p, q)) for p, q in zip(up, down)])
    calm = [max(c[k] for c in change[3:r['still'] - 12]) for k in range(WIDE * HIGH)]
    beyond = [[max(0.0, v - calm[k]) if k >= SKY[r['name']] * WIDE else 0.0 for k, v in enumerate(c)] for c in change]
    moving = range(r['still'], len(beyond))
    jumps = {n: sum(v >= JUMP for v in beyond[n]) for n in moving}
    seconds = len(moving) / 30.0
    worst = sorted(moving, key=lambda n: -jumps[n])
    print('%-9s %4d frames, own noise %.1f; blocks that jump: %.1f a second, worst frame %d of %d blocks (%.0f m to go), strongest %.0f levels; frames with a jump %.0f %%' % (
        r['name'], len(mine), statistics.mean(calm), sum(jumps.values()) / seconds, jumps[worst[0]], WIDE * (HIGH - SKY[r['name']]), r['left_m'][min(worst[0], len(r['left_m']) - 1)][0],
        max(max(beyond[n]) for n in moving), 100.0 * sum(v > 0 for v in jumps.values()) / len(jumps)))
    for n in worst[:2]:
        grey = Image.new('L', (WIDE, HIGH)); grey.putdata([min(255, int(v * 12)) for v in beyond[n]])
        tiles += [pictures[n], pictures[n + 1], grey.resize(pictures[n].size, Image.NEAREST).convert('RGB')]
if len(sys.argv) > 1 and tiles:
    sheet = Image.new('RGB', (3 * 600, len(tiles) // 3 * 338))
    for i, t in enumerate(tiles):
        sheet.paste(t.resize((600, 338)), (i % 3 * 600, i // 3 * 338))
    sheet.save(sys.argv[1], quality=85)
