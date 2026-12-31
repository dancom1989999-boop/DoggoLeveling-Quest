# The earth in the picture of the better Utgard becomes the grass of its moor: its hills look like the ground they stand on.   python3 turfpatch.py <utgard_atlas.jpg> <utgard_ground.jpg> <utgardtex.bin>
import sys,struct,zlib,etcpak,numpy as np
from PIL import Image
A,G,Q=sys.argv[1:4]; a=Image.open(A).convert('RGB'); g=np.asarray(Image.open(G).convert('RGB')).astype(np.float32); S=512
lum=g.mean(2); sat=g[...,1]-g[...,2]; best=None                 # the greenest and most even piece of it
for y in range(0,g.shape[0]-S-64,64):
    for x in range(0,g.shape[1]-S-64,64):
        w=slice(y,y+S+64),slice(x,x+S+64); s=sat[w].mean()-1.2*lum[w].reshape(16,36,16,36).mean((1,3)).std()-.25*lum[w].std()
        if best is None or s>best[0]: best=(s,y,x)
_,y,x=best; T=g[y:y+S+64,x:x+S+64].copy(); f=np.linspace(0,1,64)[:,None,None]      # its edges run into each other
T[:64]=T[:64]*f+T[S:S+64]*(1-f); T=T[:S]; f=f.transpose(1,0,2); T[:,:64]=T[:,:64]*f+T[:,S:S+64]*(1-f); T=T[:,:S]
T=np.clip(T*np.float32([.56,.64,.50])*1.12,0,255); a.paste(Image.fromarray(np.uint8(T+.5)),(0,1536)); a.save(A,quality=86,subsampling=0,optimize=True)
b=open(Q,'rb').read(); w,h,fmt,big,packed=struct.unpack_from('<5i',b,0); rest=20+packed+(-packed%4); m=a.resize((w,w),Image.BOX) if a.width!=w else a; m=m.convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); z=w; chain=b''
old=zlib.decompress(b[20:20+packed],-15)
while z: k=max(z,4); t=m.resize((k,k),Image.NEAREST) if z<4 else m; chain+=etcpak.compress_etc2_rgb(np.array(t).tobytes(),k,k); z//=2; m=m.resize((max(z,1),)*2,Image.BOX)
assert len(chain)==big
new=bytearray(old); at=0; z=w                                   # only this part of each of its sizes changes (the picture lies upside down there: its first quarter)
while z>=16:
    n=z//4
    for r in range(n//4): new[at+r*n*8:at+r*n*8+n//4*8]=chain[at+r*n*8:at+r*n*8+n//4*8]
    at+=n*n*8; z//=2
new[at:]=chain[at:]; c=zlib.compressobj(9,zlib.DEFLATED,-15); k=c.compress(bytes(new))+c.flush()
open(Q,'wb').write(struct.pack('<5i',w,h,fmt,big,len(k))+k+b'\0'*(-len(k)%4)+b[rest:]); print('taken from',x,y,'atlas',w,'packed',packed,'->',len(k))
