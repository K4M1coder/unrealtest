"""Ground pictures (T266): photographs of real matter, CC0, listed in docs/ASSETS.md. Run with the system Python (Pillow):

python pack_ground.py <folder of the downloads> <folder of the old pictures or ->  -> Intermediate/ground/T_Ground_*.png, .jpg

Colour and height go in one picture (height in alpha). The mean light of each picture is brought to that of the one it replaces
(old_<Layer>.png), so that wetness, snow and tints of the terrain material keep their settings; its hue is left as photographed."""
import os
import sys
import zipfile
from PIL import Image, ImageFilter

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'Intermediate', 'ground')
# Layer -> file name in the library.
SOURCES = {'Grass': 'forrest_ground_01', 'Forest': 'forest_leaves_02', 'Rock': 'marble_cliff_06', 'Sand': 'Ground055S', 'Snow': 'Snow010A'}


def pictures(folder, name):
    archive = os.path.join(folder, name + '.zip')
    if os.path.exists(archive):
        with zipfile.ZipFile(archive) as z:
            def one(kind):
                with z.open('%s_4K-JPG_%s.jpg' % (name, kind)) as f:
                    return Image.open(f).copy()
            return one('Color'), one('NormalDX'), one('Displacement')
    find = lambda kind: Image.open(next(os.path.join(folder, f) for f in sorted(os.listdir(folder)) if f.startswith(name + '_' + kind + '.')))
    return find('C'), find('N'), find('H')


def light(picture):
    """Mean light, linear."""
    small = picture.convert('RGB').resize((256, 256), Image.BOX)
    total = 0.0
    for r, g, b in small.getdata():
        total += 0.3 * (r / 255) ** 2.2 + 0.59 * (g / 255) ** 2.2 + 0.11 * (b / 255) ** 2.2
    return total / 65536


def height(picture):
    """Eight bits from the second to the ninety-eighth percentile, without the slow slope that a tilted camera leaves."""
    grey = picture.convert('F') if picture.mode in ('F', 'I', 'I;16') else picture.convert('L').convert('F')
    low, high = sorted(grey.resize((512, 512), Image.BOX).getdata())[5243], sorted(grey.resize((512, 512), Image.BOX).getdata())[256901]
    return grey.point(lambda v: v * (255.0 / max(1e-3, high - low)) - low * 255.0 / max(1e-3, high - low)).convert('L')


def main(folder, before):
    os.makedirs(HERE, exist_ok=True)
    for layer, name in SOURCES.items():
        colour, normal, relief = pictures(folder, name)
        colour = colour.convert('RGB')
        gain = 1.0
        old = os.path.join(before, 'old_%s.png' % layer)
        if os.path.exists(old):
            gain = min(2.5, max(0.4, light(Image.open(old)) / light(colour)))
        table = [min(255, round(255 * min(1.0, (v / 255) ** 2.2 * gain) ** (1 / 2.2))) for v in range(256)] * 3
        packed = colour.point(table)
        packed.putalpha(height(relief).resize(colour.size, Image.LANCZOS))
        packed.save(os.path.join(HERE, 'T_Ground_%s_C.png' % layer), compress_level=6)
        normal.convert('RGB').save(os.path.join(HERE, 'T_Ground_%s_N.png' % layer), compress_level=6)
        print(layer, name, colour.size, 'gain %.2f' % gain)


main(*sys.argv[1:3])
