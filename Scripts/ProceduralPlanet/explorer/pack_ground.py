"""Ground pictures (T266): photographs of real matter, CC0, listed in docs/ASSETS.md. Run with the system Python (Pillow):

python pack_ground.py <folder of the downloads> <folder of the old pictures or ->  -> Intermediate/ground/T_Ground_*.png, .jpg
python pack_ground.py <folder of the downloads> worlds   the grounds without life (T267), after the first form

Colour and height go in one picture (height in alpha). The mean light of each picture is brought to that of the one it replaces
(old_<Layer>.png), so that wetness, snow and tints of the terrain material keep their settings; its hue is left as photographed."""
import os
import sys
import zipfile
from PIL import Image, ImageFilter

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'Intermediate', 'ground')
# Layer -> file name in the library.
SOURCES = {'Grass': 'forrest_ground_01', 'Forest': 'forest_leaves_02', 'Rock': 'marble_cliff_06', 'Sand': 'Ground055S', 'Snow': 'Snow010A'}

# The same for worlds without life: file, the layer it stands in for, how much of its contrast is kept, how grey it is. Only light
# and dark are taken from the photograph; the mean light is that of the layer replaced, which the tints of the worlds were set on.
WORLDS = {'Regolith': ('moon_03', 'Sand', 2.2, 0.85), 'Cinder': ('Gravel043', 'Sand', 0.75, 0.0), 'Bare': ('rock_face_03', 'Rock', 1.0, 0.0)}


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


def linear(picture):
    small = picture.convert('RGB').resize((256, 256), Image.BOX)
    sums = [0.0] * 3
    for pixel in small.getdata():
        for c in range(3):
            sums[c] += (pixel[c] / 255) ** 2.2
    return [s / 65536 for s in sums]


def worlds(folder):
    for layer, (name, stands_for, contrast, dull) in WORLDS.items():
        colour, normal, relief = pictures(folder, name)
        grey = colour.convert('L')
        mean = light(colour)
        wanted = linear(Image.open(os.path.join(HERE, 'T_Ground_%s_C.png' % stands_for)))
        bright = 0.3 * wanted[0] + 0.59 * wanted[1] + 0.11 * wanted[2]
        wanted = [w + (bright - w) * dull for w in wanted]
        # Contrast around the mean, in linear light, then the mean hue of the layer it stands for.
        level = [max(0.05, 1.0 + ((v / 255) ** 2.2 / mean - 1.0) * contrast) for v in range(256)]
        bands = [grey.point([min(255, round(255 * min(1.0, w * k) ** (1 / 2.2))) for k in level]) for w in wanted]
        packed = Image.merge('RGB', bands)
        packed.putalpha(height(relief).resize(packed.size, Image.LANCZOS))
        packed.save(os.path.join(HERE, 'T_Ground_%s_C.png' % layer), compress_level=6)
        normal.convert('RGB').save(os.path.join(HERE, 'T_Ground_%s_N.png' % layer), compress_level=6)
        print(layer, name, packed.size, 'mean %.3f %.3f %.3f' % tuple(linear(packed)), 'wanted %.3f %.3f %.3f' % tuple(wanted))


if sys.argv[2] == 'worlds':
    worlds(sys.argv[1])
else:
    main(*sys.argv[1:3])
