# The pictures of the better Utgard map: packed for the headset (ETC2 with all smaller copies) and as jpg for the PC.
#   python3 utgardpack.py <folder of utgardtex.py> <out for Quest> <folder of the PC mod's art>
import sys,struct,zlib,etcpak,numpy as np
from PIL import Image
Image.MAX_IMAGE_PIXELS=None; D,Q,P=sys.argv[1:4]; out=b''; pc=0; import os
#        name          PC, quality, headset
# The game's own material on the headset has no colour: what must be as dark as the old castle at night is made so here. One tint for the whole castle. The atlas gets its light from ut_light.
NIGHT={'atlas':(1,1,1),'ground':(.47,.54,.42)}; TINT=(.46,.46,.50)
LIST=[('atlas',2048,86,2048),('ground',2048,80,1024),('tower1',4096,77,2048),('tower2',4096,72,1024),('ruinsbottom',4096,77,2048),('ruinstop',4096,72,2048),('barn',2048,84,1024),('bridge',2048,82,1024),('stairs',1024,86,512),('staircase',2048,84,1024),('door',1024,86,512)]
def half(im,z):
    while im.width>z: im=im.resize((im.width//2,)*2,Image.BOX)
    return im
for n,a,q,b in LIST:
    s=f'{D}/{n}.png' if os.path.exists(f'{D}/{n}.png') else f'{D}/utgard_{n}.jpg'; im=Image.open(s).convert('RGB'); f=f'{P}/utgard_{n}.jpg'; s==f or half(im,a).save(f,quality=q,subsampling=2 if a>2048 else 0,optimize=True); pc+=os.path.getsize(f)
    m=Image.fromarray(np.uint8(np.asarray(half(im,b))*np.float32(NIGHT.get(n,TINT))+.5)).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); w=z=m.width; chain=b''
    while z: g=max(z,4); t=m.resize((g,g),Image.NEAREST) if z<4 else m; chain+=etcpak.compress_etc2_rgb(np.array(t).tobytes(),g,g); z//=2; m=m.resize((max(z,1),)*2,Image.BOX)
    c=zlib.compressobj(9,zlib.DEFLATED,-15); k=c.compress(chain)+c.flush(); out+=struct.pack('<5i',w,w,45,len(chain),len(k))+k+b'\0'*(-len(k)%4); print(n,a,os.path.getsize(f)//1024,'KB jpg;',w,len(chain)//1024,'KB, packed',len(k)//1024)
open(Q,'wb').write(out); print('PC',round(pc/2**20,1),'MB, headset',round(len(out)/2**20,1),'MB')
