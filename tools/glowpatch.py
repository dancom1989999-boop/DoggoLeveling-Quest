# A warmer light for lamps and flames: only that one place (row 2, column 3) of both building pictures is painted new, the rest stays bit for bit.
#   python3 glowpatch.py <PC art folder> <quest src folder>
import sys,struct,zlib,etcpak,numpy as np
from PIL import Image
P,Q=sys.argv[1:3]; y,x=(np.mgrid[0:512,0:512]+.5)/512; d=np.hypot(x-.5,y-.5)*2; C=np.array([[255,247,205],[255,214,104],[250,150,36],[216,78,14],[190,60,10]],float); G=np.stack([np.interp(d,[0,.28,.62,.98,1.42],C[:,k]) for k in range(3)],2).round().astype('uint8')
for f in('forest_atlas.jpg','utgard_atlas.jpg'): im=Image.open(f'{P}/{f}').convert('RGB'); im.paste(Image.fromarray(G),(1536,1024)); im.save(f'{P}/{f}',quality=90,subsampling=0)
for f,nr in(('foresttex.bin',2),('utgardtex.bin',0)):
    b=open(f'{Q}/{f}','rb').read(); at=0
    for _ in range(nr): L=struct.unpack('<5i',b[at:at+20]); at+=20+L[4]+(-L[4]%4)
    w,h,fmt,n,k=struct.unpack('<5i',b[at:at+20]); c=bytearray(zlib.decompress(b[at+20:at+20+k],-15)); assert (w,h,len(c))==(2048,2048,n); o=0; z=w
    while z>=16:
        t=z//4; g=np.array(Image.fromarray(G).resize((t,t),Image.BOX).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM)); e=etcpak.compress_etc2_rgb(g.tobytes(),t,t); B=z//4; T=t//4
        for r in range(T): q=o+((B-B*3//4+r)*B+B*3//4)*8 if 0 else o+((B//4+r)*B+B*3//4)*8; c[q:q+T*8]=e[r*T*8:(r+1)*T*8]   # stands on its head there: row 2 from above is row 1 from below
        o+=B*B*8; z//=2
    s=zlib.compressobj(9,zlib.DEFLATED,-15); m=s.compress(bytes(c))+s.flush(); open(f'{Q}/{f}','wb').write(b[:at]+struct.pack('<5i',w,h,fmt,n,len(m))+m+b'\0'*(-len(m)%4)+b[at+20+k+(-k%4):]); print(f,'done')
