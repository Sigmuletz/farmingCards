"""Shows pictures side by side, to pick the best ones.

  python contact.py out.png CELL_WIDTH COLUMNS FILE.png ...
"""
import sys
from PIL import Image, ImageDraw
out,W,c,fs=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4:]
r=-(-len(fs)//c); H=round(W*max(i.height/i.width for i in map(Image.open,fs))); s=Image.new("RGB",(W*c,(H+14)*r),"gray"); d=ImageDraw.Draw(s)
for i,f in enumerate(fs):
    im=Image.open(f).convert("RGB"); im.thumbnail((W-4,W-4)); x,y=i%c*W,i//c*(H+14)
    s.paste(im,(x,y+14)); d.text((x+2,y+1),f.replace("\\","/").split("/")[-1][:-11],fill="white")
s.save(out)
