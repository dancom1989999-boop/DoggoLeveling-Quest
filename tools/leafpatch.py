# Real leaves instead of flat pictures need a picture of leaves among the building pictures: it takes the place of the paper (row 2, column 1) in both of them; the rest stays bit for bit.
#   python3 leafpatch.py <PC art folder> <quest src folder>
import sys,struct,zlib,etcpak,os
from PIL import Image
P,Q=sys.argv[1:3]; G=Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'leaves_tile.png')).convert('RGB'); COL,ROW=1,2
for f in('forest_atlas.jpg','utgard_atlas.jpg'): im=Image.open(f'{P}/{f}').convert('RGB'); im.paste(G,(COL*512,ROW*512)); im.save(f'{P}/{f}',quality=90,subsampling=0)
for f,nr in(('foresttex.bin',2),('utgardtex.bin',0)):
    b=open(f'{Q}/{f}','rb').read(); at=0
    for _ in range(nr): L=struct.unpack('<5i',b[at:at+20]); at+=20+L[4]+(-L[4]%4)
    w,h,fmt,n,k=struct.unpack('<5i',b[at:at+20]); c=bytearray(zlib.decompress(b[at+20:at+20+k],-15)); assert (w,h,len(c))==(2048,2048,n); o=0; z=w
    while z>=16:
        t=z//4; g=G.resize((t,t),Image.BOX).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); e=etcpak.compress_etc2_rgb(g.tobytes(),t,t); B=z//4; T=t//4
        for r in range(T): q=o+((B*(3-ROW)//4+r)*B+B*COL//4)*8; c[q:q+T*8]=e[r*T*8:(r+1)*T*8]      # stands on its head there
        o+=B*B*8; z//=2
    s=zlib.compressobj(9,zlib.DEFLATED,-15); m=s.compress(bytes(c))+s.flush(); open(f'{Q}/{f}','wb').write(b[:at]+struct.pack('<5i',w,h,fmt,n,len(m))+m+b'\0'*(-len(m)%4)+b[at+20+k+(-k%4):]); print(f,'done')
