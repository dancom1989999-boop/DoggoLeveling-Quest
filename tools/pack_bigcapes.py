# The capes in full size for the headset: quest/src/capes.bin, from wear.pak of the PC mod. Each: number of the picture, bytes, 256 colours, and 1024 x 1024 numbers, packed (raw deflate), the lowest row first.
# In pictures.bin their places keep a single dot, so that the numbers of the others stay.   python3 pack_bigcapes.py
import os,sys,io,re,struct,zlib,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); import pak
from PIL import Image
Q=H+'/../src/'; W=next(p for p in (H+'/../../DoggoMods-1.0.0/source/mods/DoggoLeveling/art/wear.pak',H+'/../art/wear.pak') if os.path.exists(p)); R=pak.read(W)
t=re.sub(r'/\*.*?\*/|//[^\n]*','',open(Q+'pictures.h').read(),flags=re.S); names=[x.strip() for x in re.search(r'enum\s*\{(.*?)\}',t,re.S).group(1).split(',')]
ids=dict(re.findall(r'\{ 1, "(\w+)",.*?(T_C_\w+) \}',open(Q+'wear.inc').read())); out=[]; small=set()
for i,n in ids.items():
    q=Image.open(io.BytesIO(R['c_'+i])).convert('RGB'); assert q.size==(1024,1024); q=q.quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG); p=(q.getpalette()+[0]*768)[:768]
    c=zlib.compressobj(9,zlib.DEFLATED,-15); z=c.compress(np.flipud(np.array(q)).astype('u1').tobytes())+c.flush(); z+=b'\0'*(-len(z)%4); out.append(struct.pack('<2i',names.index(n),len(z))+bytes(p)+z); small.add(names.index(n))
open(Q+'capes.bin','wb').write(struct.pack('<i',len(out))+b''.join(out))
d=open(Q+'pictures.bin','rb').read(); at=0; o=[]
for k in range(len(names)-1): w,h=struct.unpack_from('<2i',d,at); n=12+768+w*h; o.append(struct.pack('<3i',1,1,1)+d[at+12:at+780]+b'\0' if k in small else d[at:at+n]); at+=n
assert at==len(d); open(Q+'pictures.bin','wb').write(b''.join(o)); print(len(out),'capes',sum(map(len,out))//1024,'KB; pictures',sum(map(len,o))//1024,'KB')
