"""Contact sheet of the N latest pictures: python Scripts/agent/grid.py N columns out.jpg"""
import sys,glob,os
from PIL import Image
n,c,out=int(sys.argv[1]),int(sys.argv[2]),sys.argv[3]
f=sorted(glob.glob('Saved/Screenshots/*/HighresScreenshot*.png'),key=os.path.getmtime)[-n:]
W,H=(640,360) if c>2 else (960,540)
s=Image.new('RGB',(W*c,H*((n+c-1)//c)))
for i,p in enumerate(f): s.paste(Image.open(p).convert('RGB').resize((W,H)),((i%c)*W,(i//c)*H))
s.save(out,quality=88)
