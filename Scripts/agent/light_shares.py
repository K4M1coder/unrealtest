"""Shares of black and burnt pixels in the last pictures of light_look.py: python Scripts/agent/light_shares.py <since, s> [sheet.jpg]"""
import glob, json, os, sys
from PIL import Image

since = float(sys.argv[1])
shots = json.load(open(max(glob.glob('Saved/light_1*.json'), key=os.path.getmtime)))['shots']
files = [p for p in sorted(glob.glob('Saved/Screenshots/WindowsEditor/*.png'), key=os.path.getmtime) if os.path.getmtime(p) > since]
assert len(files) == len(shots), (len(files), len(shots))
out = []
sheet = Image.new('RGB', (4 * 480, (len(files) + 3) // 4 * 270))
for i, (path, shot) in enumerate(zip(files, shots)):
    picture = Image.open(path).convert('RGB')
    small = picture.resize((480, 270), Image.BOX)   # details of a few pixels do not count, areas do
    sheet.paste(small, (i % 4 * 480, i // 4 * 270))
    grey = sorted(small.convert('L').tobytes())
    n = len(grey)
    row = {'shot': shot, 'black': round(100 * sum(v < 8 for v in grey) / n, 1), 'dark': round(100 * sum(v < 20 for v in grey) / n, 1),
           'burnt': round(100 * sum(v > 250 for v in grey) / n, 1), 'middle': grey[n // 2]}
    out.append(row)
    print('%-15s %4.0f %-8s black %5.1f dark %5.1f burnt %5.1f middle %3d' % (*shot, row['black'], row['dark'], row['burnt'], row['middle']))
json.dump(out, open('Saved/light_shares.json', 'w'), indent=1)
if len(sys.argv) > 2:
    sheet.save(sys.argv[2], quality=90)
