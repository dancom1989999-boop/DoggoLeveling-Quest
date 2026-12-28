# The meadow picture of the PC (camp_grass.jpg) packed again for the headset: only the last picture of foresttex.bin is made new.   python3 meadowpatch.py <PC art folder> <quest src folder>
import sys,struct,zlib,etcpak,numpy as np
from PIL import Image
P,Q=sys.argv[1:3]; b=open(f'{Q}/foresttex.bin','rb').read(); at=0
for _ in range(6): L=struct.unpack('<5i',b[at:at+20]); at+=20+L[4]+(-L[4]%4)
w,h,fmt,n,k=struct.unpack('<5i',b[at:at+20]); assert (w,fmt)==(2048,45) and at+20+k+(-k%4)==len(b)
first=Image.open(f'{P}/camp_grass.jpg').convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM); z=first.width; chain=b''
while z:
    m=first.resize((z,z),Image.BOX) if z<first.width else first
    if z<4: m=m.resize((4,4),Image.NEAREST)
    g=max(z,4); chain+=etcpak.compress_etc2_rgb(np.array(m).tobytes(),g,g); z//=2
assert len(chain)==n; c=zlib.compressobj(9,zlib.DEFLATED,-15); q=c.compress(chain)+c.flush(); open(f'{Q}/foresttex.bin','wb').write(b[:at]+struct.pack('<5i',w,h,fmt,n,len(q))+q+b'\0'*(-len(q)%4)); print('meadow done')
