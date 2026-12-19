from pathlib import Path
import struct
from PIL import Image
p = Path(__file__).resolve().parent.parent / "art" / "ma-watch.ico"
raw=p.read_bytes()
assert struct.unpack_from("<HHH",raw)==(0,1,10)
expected={16,20,24,32,40,48,64,96,128,256}
with Image.open(p) as img:
    assert img.ico.sizes()=={(s,s) for s in expected}
    for s in expected:
        im=img.ico.getimage((s,s)).convert("RGBA")
        assert im.size==(s,s)
        assert im.getpixel((0,0))[3]==0 and im.getpixel((s//2,s//2))[3]>200
for i in range(10):
    w,h,c,z,planes,bpp,n,at=struct.unpack_from("<BBBBHHII",raw,6+i*16)
    assert w==h and z==0 and planes==1 and bpp==32 and at+n<=len(raw)
    if w: assert struct.unpack_from("<IiiHH",raw,at)==(40,w,2*h,1,32)
    else: assert raw[at:at+8]==b"\x89PNG\r\n\x1a\n"
print("ICO: all 10 transparent 32-bit frames decoded")
