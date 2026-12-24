"""Which way the pictures of a still eye over the water move (T239): river_flow.py first last. The top of the picture is downstream.
Block matching in plain Python: the shift of the middle of each picture that fits the next one best, in hundredths of its height."""
import sys
from PIL import Image, ImageFilter

W, H, REACH = 240, 135, 14


def load(k):
    im = Image.open('Saved/Screenshots/WindowsEditor/HighresScreenshot%05d.png' % k).convert('L').resize((W, H), Image.BOX)
    # Only what is finer than the light and the bed: the ripples.
    soft = im.filter(ImageFilter.GaussianBlur(9))
    return [a - b for a, b in zip(im.tobytes(), soft.tobytes())]


def shift(a, b):
    best = None
    for dy in range(-REACH, REACH + 1):
        for dx in range(-REACH, REACH + 1):
            cost = 0
            for y in range(REACH, H - REACH, 3):
                row, to = y * W, (y + dy) * W + dx
                for x in range(REACH, W - REACH, 3):
                    cost += abs(a[row + x] - b[to + x])
            if best is None or cost < best[0]:
                best = (cost, dx, -dy)
    return best


first, last = int(sys.argv[1]), int(sys.argv[2])
pictures = [load(k) for k in range(first, last + 1)]
# What never moves (the bed, the banks) would win: take away what each point usually is.
still = [sorted(v)[len(v) // 2] for v in zip(*pictures)]
pictures = [[a - b for a, b in zip(p, still)] for p in pictures]
moves = [shift(a, b)[1:] for a, b in zip(pictures, pictures[1:])]
up = sorted(m[1] for m in moves)[len(moves) // 2]
right = sorted(m[0] for m in moves)[len(moves) // 2]
print('right, downstream:', moves)
print('median: %+.1f %% to the right, %+.1f %% downstream' % (right * 100.0 / H, up * 100.0 / H))
