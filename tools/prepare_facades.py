#!/usr/bin/env python3
"""AeroVista-authored repeatable facade texture. Offline, no runtime dependency."""
from PIL import Image,ImageDraw,ImageFilter
import random,pathlib
random.seed(47);w=512
im=Image.new('RGB',(w,w));px=im.load()
for y in range(w):
 for x in range(w):
  n=random.randrange(-9,10);seam=-16 if y%128<3 else 0
  px[x,y]=(153+n+seam,147+n+seam,133+n+seam)
d=ImageDraw.Draw(im)
for y in range(0,w,128):
 for x in range(0,w,128):
  d.rectangle((x+23,y+22,x+107,y+109),fill=(89,87,79))
  for j in range(26,106):
   t=(j-26)/80;d.line((x+27,y+j,x+101,y+j),fill=(int(36+34*t),int(48+32*t),int(57+30*t)))
  d.line((x+32,y+28,x+95,y+101),fill=(79,91,97),width=2)
  d.line((x+64,y+24,x+64,y+106),fill=(137,137,126),width=3)
  d.line((x+26,y+69,x+103,y+69),fill=(121,121,113),width=3)
  d.rectangle((x+21,y+108,x+109,y+113),fill=(186,181,163))
p=pathlib.Path(__file__).resolve().parents[1]/'assets/textures/facade.png';im.save(p)
print(p)
