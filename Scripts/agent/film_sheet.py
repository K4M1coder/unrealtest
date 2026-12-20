"""Pictures of the last flight film: python Scripts/agent/film_sheet.py out.jpg 188 205 ... (before, at, and the difference x6) or out.jpg all"""
import glob, sys
from PIL import Image, ImageChops
files = sorted(glob.glob('Saved/Screenshots/WindowsEditor/MovieFrame*.png'))
open_ = lambda i: Image.open(files[i]).convert('RGB')
if sys.argv[2] == 'all':
    tiles = [open_(len(files) * k // 9) for k in range(9)]
else:
    tiles = []
    for i in map(int, sys.argv[2:]):
        a, b = open_(i - 1), open_(i)
        tiles += [a, b, ImageChops.difference(a, b).point(lambda v: min(255, v * 6))]
sheet = Image.new('RGB', (1920, 360 * ((len(tiles) + 2) // 3)))
for k, tile in enumerate(tiles):
    sheet.paste(tile.resize((640, 360)), (k % 3 * 640, k // 3 * 360))
sheet.save(sys.argv[1], quality=88)
