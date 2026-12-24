"""T234: the height map a tiling normal map was made from (Frankot-Chellappa integration, plain Python, about a minute).

Run: python height_from_normals.py normals.png height.png [size]
The green axis points down (DirectX) or up (OpenGL) in the picture: the right one is told by the slopes, which only agree
with each other (no curl) one way round. Undulations wider than a third of the tile are left out: the mesh carries those."""
import cmath
import math
import sys

from PIL import Image


def fft(a, sign):
    n = len(a)
    if n == 1:
        return a
    even, odd = fft(a[0::2], sign), fft(a[1::2], sign)
    turn = TURNS[sign, n]
    half = [t * o for t, o in zip(turn, odd)]
    return [e + h for e, h in zip(even, half)] + [e - h for e, h in zip(even, half)]


def fft2(rows, sign):
    rows = [fft(r, sign) for r in rows]
    return [list(c) for c in zip(*[fft(list(c), sign) for c in zip(*rows)])]


TURNS = {}


def height(picture, size):
    k = 2
    while k <= size:
        for sign in (-1, 1):
            TURNS[sign, k] = [cmath.exp(sign * 2j * math.pi * i / k) for i in range(k // 2)]
        k *= 2
    pixels = list(picture.convert('RGB').resize((size, size), Image.BOX).getdata())
    # Both slopes in one complex transform: x in the real part, y in the imaginary one.
    slopes = []
    for r, g, b in pixels:
        z = max(b / 127.5 - 1.0, 0.15)
        slopes.append(complex(-(r / 127.5 - 1.0) / z, -(g / 127.5 - 1.0) / z))
    both = fft2([slopes[i * size:(i + 1) * size] for i in range(size)], -1)
    def split(u, v):
        here, there = both[v][u], both[-v % size][-u % size].conjugate()
        return (here + there) / 2.0, (here - there) / 2j

    def curl(sign):
        return sum(abs(v * split(u, v)[0] - sign * u * split(u, v)[1]) ** 2 / (u * u + v * v)
                   for v in range(1, size // 8) for u in range(1, size // 8))
    down = 1.0 if curl(1.0) <= curl(-1.0) else -1.0
    print('green points', 'down' if down > 0 else 'up', '- curl %.3g against %.3g' % (curl(down), curl(-down)))
    out = [[0j] * size for _ in range(size)]
    for v in range(size):
        fv = (v if v <= size // 2 else v - size) * 2.0 * math.pi / size
        for u in range(size):
            fu = (u if u <= size // 2 else u - size) * 2.0 * math.pi / size
            if u == 0 and v == 0:
                continue
            sx, sy = split(u, v)
            keep = min(1.0, math.hypot(fu, fv) * size / (2.0 * math.pi) / 3.0) ** 2
            out[v][u] = (-1j * fu * sx - 1j * fv * sy * down) / (fu * fu + fv * fv) * keep
    field = [[c.real / (size * size) for c in row] for row in fft2(out, 1)]
    flat = sorted(h for row in field for h in row)
    low, high = flat[len(flat) // 200], flat[-len(flat) // 200]
    print('relief %.1f pixels of %d between the 0.5 and 99.5 %% marks' % (high - low, size))
    result = Image.new('L', (size, size))
    result.putdata([round(255 * min(1.0, max(0.0, (h - low) / (high - low)))) for row in field for h in row])
    return result


if __name__ == '__main__':
    height(Image.open(sys.argv[1]), int(sys.argv[3]) if len(sys.argv) > 3 else 1024).save(sys.argv[2])
