# The three pictures of the better Titan Forest: packed for the headset (ETC2, with all smaller copies), and as jpg/png for the PC.
#   python3 forestpack.py <folder of foresttex.py> <out for Quest> <folder of the PC mod's art>
import sys,io,struct,zlib,etcpak,numpy as np
from PIL import Image
D,Q,P=sys.argv[1:4]; out=b''
for n in('bark','leaves','atlas','ground','sheet','path','meadow'):
    im=Image.open(f'{D}/{n}.png'); a=n in('leaves','sheet','path'); im=im.convert('RGBA'); chain=b''
    if n=='leaves':                                             # the colour of a leaf also under the clear parts, or smaller copies get dark rims
        px=np.array(im).astype(float); w=im
        for r in(2,4,8,16,32,64):
            pm=np.dstack([px[...,:3]*(px[...,3:]/255),px[...,3]]); s=Image.fromarray(np.clip(pm,0,255).astype('uint8'),'RGBA').resize((im.width//r,)*2,Image.BOX).resize(im.size,Image.BILINEAR); s=np.array(s).astype(float); c=s[...,:3]*255/np.maximum(s[...,3:],1); fill=(px[...,3]<8)&(s[...,3]>4)&(px[...,:3].sum(2)<6); px[fill,:3]=np.clip(c,0,255)[fill]
        im=Image.fromarray(px.astype('uint8'),'RGBA')
    im.save(f'{P}/forest_{n}.png') if a else im.convert('RGB').save(f'{P}/'+('camp_grass' if n=='meadow' else 'forest_'+n)+'.jpg',quality=90,subsampling=0)
    im=im.transpose(Image.FLIP_TOP_BOTTOM); z=im.width; first=im
    while z:
        m=first.resize((z,z),Image.BOX) if z<first.width else first
        if n=='leaves' and z<first.width: al=np.array(m); cover=(np.array(first)[...,3]>127).mean(); k=np.quantile(al[...,3],1-cover) if z>8 else 128; al[...,3]=np.clip(al[...,3]*(128/max(k,16)),0,255); m=Image.fromarray(al,'RGBA')
        if z<4: m=m.resize((4,4),Image.NEAREST)
        b=np.array(m).tobytes(); g=max(z,4); chain+=(etcpak.compress_etc2_rgba if a else etcpak.compress_etc2_rgb)(b,g,g); z//=2
    c=zlib.compressobj(9,zlib.DEFLATED,-15); q=c.compress(chain)+c.flush(); out+=struct.pack('<5i',first.width,first.height,47 if a else 45,len(chain),len(q))+q+b'\0'*(-len(q)%4); print(n,first.size,len(chain)//1024,'KB, packed',len(q)//1024)
open(Q,'wb').write(out)
