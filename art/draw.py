"""Generate the original MA Watch mark and independent 32-bit ICO frames."""
from io import BytesIO
from pathlib import Path
import struct
from PIL import Image, ImageDraw
root = Path(__file__).parent
sizes = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)
def frame(size):
    z = size * 4
    im = Image.new("RGBA", (z,z))
    d = ImageDraw.Draw(im)
    def pts(points):
        return [(round(x*z/256),round(y*z/256)) for x,y in points]
    d.polygon(pts([(128,12),(227,49),(220,144),(205,180),(184,205),(128,244),(72,205),(51,180),(36,144),(29,49)]),fill='#4FE1CF')
    d.polygon(pts([(128,29),(209,60),(203,143),(191,173),(169,197),(128,226),(87,197),(65,173),(53,143),(47,60)]),fill='#142938')
    d.line(pts([(67,133),(95,133),(111,107),(131,155),(152,116),(166,133),(190,133)]),fill='#E1FFF8',width=max(3,round(17*z/256)),joint='curve')
    return im.resize((size,size),Image.Resampling.LANCZOS)
def dib(im):
    s=im.width
    rows=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    xor=rows.tobytes("raw","BGRA")
    stride=(s+31)//32*4
    masks=bytearray(stride*s)
    for y in range(s):
        for x in range(s):
            if rows.getpixel((x,y))[3]==0:
                masks[y*stride+x//8]|=0x80>>(x%8)
    return struct.pack("<IiiHHIIiiII",40,s,2*s,1,32,0,len(xor)+len(masks),0,0,0,0)+xor+masks
offset=6+16*len(sizes)
entries=[]; parts=[]
for s in sizes:
    im=frame(s)
    if s==256:
        out=BytesIO()
        im.save(root/"ma-watch-256.png")
        im.save(out,format="PNG")
        raw=out.getvalue()
    else:
        raw=dib(im)
    entries.append(struct.pack("<BBBBHHII",s%256,s%256,0,0,1,32,len(raw),offset))
    offset+=len(raw);parts.append(raw)
(root/"ma-watch.ico").write_bytes(struct.pack("<HHH",0,1,len(sizes))+b"".join(entries+parts))
